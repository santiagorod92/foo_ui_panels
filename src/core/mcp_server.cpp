#include "../fb2k.h"
#include "mcp_server.h"
#include "../mcp/mcp.h"
#include "../mcp/mcp_files.h"
#include "diagnostics.h"
#include "fs_util.h"
#include "log.h"
#include "readme_text.h"
#include "script_runtime.h"
#include "skin_config.h"
#include "skin_engine.h"
#include "skin_lint.h"
#include "skin_paths.h"
#include <algorithm>
#include <atomic>

#if __has_include("version_generated.h")
#include "version_generated.h"
#endif
#ifndef PUI_VERSION
#define PUI_VERSION "0.0.0-dev"
#endif

namespace pui {

namespace {

using mcp::Json;

constexpr GUID kMcpEnabledGuid = { 0x5A1E93C7, 0x2F64, 0x4B08, { 0x8D, 0x3A, 0x6E, 0xC1, 0x47, 0x09, 0xB2, 0x5F } };
constexpr GUID kMcpTokenGuid = { 0xC83B2D15, 0x7E49, 0x4A6C, { 0x91, 0x0F, 0x2B, 0x84, 0xD6, 0x53, 0xE7, 0x1A } };
constexpr int kFirstPort = 41760;
constexpr int kPortTries = 10;

cfg_var_modern::cfg_bool g_mcp_cfg(kMcpEnabledGuid, false);
cfg_var_modern::cfg_string g_mcp_token_cfg(kMcpTokenGuid, "");

mcp::Listener& listener() {
    static mcp::Listener l;
    return l;
}

std::atomic<bool> g_quitting{ false };
std::atomic<int> g_rejected{ 0 };

const char* const kInstructions =
    "Panels UI draws foobar2000's whole window from a skin: a folder with a main script (usually main.txt), optional "
    "per-panel scripts in panels/, images, and foo_ui_panels.ini (colours, fonts, per-panel settings). Scripts are "
    "foobar2000 titleformat plus Panels UI's $functions: $panel(name,type,x,y,w,h) places a panel (a native one, any "
    "UI element, or a JS Panel whose script is panel.<name>.script in the ini), $drawrect/$imageabs/$font/$drawstring "
    "draw, $button makes clickable areas whose actions run commands, $puts/$get are per-paint values and "
    "$getpvar/$setpvar persistent skin variables.\n"
    "Workflow: get_skin (active skin, folder, panels with their rects, script problems), list_files and read_file on the "
    "skin, get_script_reference ('functions' for every $function, 'skin' for the ini keys and what the engine supports). "
    "Change files with edit_file (a unique old_text replaced, best for big scripts) or write_file: the skin reloads and "
    "the result lists its script problems. screenshot_window shows the window, click presses at a point (skin buttons), "
    "lint_skin checks a whole skin folder offline. run_action runs a button action (PANEL:, SKIN:, playback commands), "
    "set_variable changes a pvar and repaints, eval_titleformat evaluates an expression with the skin's functions. "
    "For a new skin write <skins root>/<name>/main.txt (and foo_ui_panels.ini), then set_active_skin. JS Panels in the "
    "skin are scripted through JS Panel's own MCP server (foo_js_panel). The first time a file is overwritten its "
    "original is kept in <profile>/foo_ui_panels-backups.";

SkinEngine* engine() {
    const auto& live = SkinEngine::live();
    if (live.empty()) throw mcp::ToolError("Panels UI isn't the active user interface (Preferences > Display > User interface module)");
    return live.front();
}

mcp::Result text(std::string s) { return { { mcp::Content::of_text(std::move(s)) }, false }; }

std::string profile_dir() {
    std::string p = filesystem::g_get_native_path(core_api::get_profile_path()).c_str();
    if (!p.empty() && p.back() != '/' && p.back() != '\\') p += kPathSep;
    return p;
}

std::string problems_text(const DiagnosticsInfo& d) {
    if (d.problems.empty()) return "script problems: none\n";
    std::string out = "script problems:\n";
    for (const auto& [label, msgs] : d.problems)
        for (const auto& m : msgs) out += "  " + label + ": " + m + "\n";
    return out;
}

DiagnosticsInfo described(SkinEngine* e) {
    DiagnosticsInfo d;
    e->describe(d);
    return d;
}

std::string readme_section(const char* heading) {
    const std::string_view readme = readme_text();
    const std::size_t start = readme.find(heading);
    if (start == std::string_view::npos) return {};
    const std::size_t level = std::string_view(heading).find(' ');
    const std::size_t end = readme.find("\n" + std::string(heading, level + 1), start + 4);
    return std::string(readme.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
}

bool ends_with(const std::string& s, const char* suffix) {
    const std::size_t n = std::char_traits<char>::length(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

mcp::FilePolicy file_policy() {
    mcp::FilePolicy p;
    p.roots = [] {
        std::vector<std::string> roots;
        const auto& live = SkinEngine::live();
        if (!live.empty() && !live.front()->base_dir().empty()) roots.push_back(live.front()->base_dir());
        roots.push_back(skins_root());
        roots.push_back(profile_dir() + "themes");
        return roots;
    };
    p.after_write = [](const std::string& path) -> std::string {
        std::string lowerPath = path;
        std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        if (ends_with(lowerPath, ".js")) return "a .js file: the JS Panels running it reload by themselves (JS Panel's MCP server has the console and errors)\n";
        const auto& live = SkinEngine::live();
        if (live.empty()) return {};
        SkinEngine::reload_all();
        return "skin reloaded\n" + problems_text(described(live.front()));
    };
    p.backupDir = profile_dir() + "foo_ui_panels-backups";
    p.where = "the active skin's folder";
    return p;
}

std::vector<mcp::Tool> tools() {
    using mcp::prop;
    using mcp::schema;
    std::vector<mcp::Tool> t;
    t.push_back({ "get_skin",
                  "The active skin: its folder and main script, the skins root and the other skins, the window size, every panel (type, rect, shown) and the script problems.",
                  schema({}), [](const Json&) {
                      SkinEngine* e = engine();
                      const DiagnosticsInfo d = described(e);
                      Json panels = Json::array();
                      for (const auto& [name, kind] : d.panels) {
                          Json p = Json::object().set("name", name).set("kind", kind);
                          gfx::Rect r;
                          if (e->panel_rect(name, r)) p.set("rect", Json::array().push(r.x).push(r.y).push(r.w).push(r.h));
                          panels.push(std::move(p));
                      }
                      Json skins = Json::array();
                      for (const auto& s : list_skins(skins_root())) skins.push(s);
                      Json problems = Json::object();
                      for (const auto& [label, msgs] : d.problems) {
                          Json list = Json::array();
                          for (const auto& m : msgs) list.push(m);
                          problems.set(label, std::move(list));
                      }
                      Json out = Json::object()
                                     .set("skin", active_skin())
                                     .set("folder", e->base_dir())
                                     .set("main_script", d.mainScript)
                                     .set("has_ini", d.skinConfig)
                                     .set("skins_root", skins_root())
                                     .set("skins", std::move(skins))
                                     .set("layout_wizard", d.wizard)
                                     .set("mini_mode", d.miniMode)
                                     .set("panels", std::move(panels))
                                     .set("problems", std::move(problems));
                      if (gfx::ImagePtr img = e->main_window() ? e->main_window()->capture() : nullptr)
                          out.set("window", Json::array().push(img->width()).push(img->height()));
                      return text(out.dump());
                  } });
    t.push_back({ "screenshot_window", "A PNG of the player window as it is now (the skin and every panel in it).", schema({}), [](const Json&) {
                      SkinEngine* e = engine();
                      gfx::ImagePtr img = e->main_window() ? e->main_window()->capture() : nullptr;
                      gfx::Pixels px;
                      if (!img || !gfx::image_pixels(*img, px)) throw mcp::ToolError("Couldn't capture the window (is it minimized?)");
                      const std::string png = mcp::png(px.pargb.data(), px.w, px.h);
                      if (png.empty()) throw mcp::ToolError("Couldn't encode the image");
                      return mcp::Result{ { mcp::Content::of_image(png), mcp::Content::of_text(std::to_string(px.w) + "x" + std::to_string(px.h)) }, false };
                  } });
    t.push_back({ "click", "Presses and releases the left button at x, y in skin pixels, as a user would: runs the skin button there, if any.",
                  schema({ { "x", prop("integer", "X in skin pixels") }, { "y", prop("integer", "Y in skin pixels") } }, { "x", "y" }),
                  [](const Json& args) {
                      SkinEngine* e = engine();
                      const int x = (int)args["x"].as_number(), y = (int)args["y"].as_number();
                      e->press(x, y);
                      const bool hit = e->handle_click(x, y);
                      e->release_press();
                      e->repaint_all();
                      return text(hit ? "ran the button at " + std::to_string(x) + "," + std::to_string(y) : "no skin button at " + std::to_string(x) + "," + std::to_string(y));
                  } });
    t.push_back({ "get_script_reference",
                  "Panels UI's documentation. topic 'functions': every $function with its arguments; 'skin': foo_ui_panels.ini keys and what the engine supports; 'js': hosting JS Panels. Without a topic, functions and skin.",
                  schema({ { "topic", Json::object().set("type", "string").set("enum", Json::array().push("functions").push("skin").push("js")) } }),
                  [](const Json& args) {
                      const std::string& topic = args["topic"].as_string();
                      if (topic == "functions") return text(script_functions_markdown());
                      if (topic == "skin") return text(readme_section("### Skin configuration") + "\n" + readme_section("## What's implemented"));
                      if (topic == "js") return text(readme_section("## Works with JS Panel"));
                      return text(script_functions_markdown() + "\n" + readme_section("### Skin configuration") + "\n" + readme_section("## What's implemented"));
                  } });
    t.push_back({ "lint_skin", "Checks a skin folder offline (scripts, ini, images, panels) and lists errors and warnings.",
                  schema({ { "dir", prop("string", "Skin folder; the active skin when left out") } }), [](const Json& args) {
                      std::string dir = args["dir"].as_string();
                      if (dir.empty()) dir = engine()->base_dir();
                      dir = mcp::resolve_path(dir, file_policy().roots());
                      const auto findings = lint_skin(dir);
                      return text(findings.empty() ? "no findings in " + dir : format_findings(findings));
                  } });
    t.push_back({ "reload_skin", "Reloads the active skin from disk and returns its script problems.", schema({}), [](const Json&) {
                      engine();
                      SkinEngine::reload_all();
                      return text("skin reloaded\n" + problems_text(described(engine())));
                  } });
    t.push_back({ "set_active_skin", "Switches to another skin folder under the skins root (see get_skin's skins).",
                  schema({ { "name", prop("string", "Skin folder name") } }, { "name" }), [](const Json& args) {
                      engine();
                      const std::string& name = mcp::arg_string(args, "name");
                      const auto skins = list_skins(skins_root());
                      if (std::find(skins.begin(), skins.end(), name) == skins.end()) throw mcp::ToolError("No skin named \"" + name + "\" under " + skins_root());
                      if (name != active_skin()) {
                          set_active_skin(name);
                          set_main_script_override("");
                      }
                      SkinEngine::reload_all();
                      return text("active skin: " + name + "\n" + problems_text(described(engine())));
                  } });
    t.push_back({ "run_action", "Runs a skin button action, as a $button would (PANEL:SHOW:<name>, SKIN:..., playback and menu commands; several separated as in a skin).",
                  schema({ { "action", prop("string", "The action string") } }, { "action" }), [](const Json& args) {
                      engine();
                      const std::string action = mcp::arg_string(args, "action");
                      fb2k::inMainThread([action] {
                          if (!SkinEngine::live().empty()) SkinEngine::live().front()->run_actions(action);
                      });
                      return text("queued: " + action);
                  } });
    t.push_back({ "get_variables", "The skin's persistent variables (pvars), optionally only those whose name starts with a prefix.",
                  schema({ { "prefix", prop("string", "Name prefix") } }), [](const Json& args) {
                      const std::string& prefix = args["prefix"].as_string();
                      Json out = Json::object();
                      for (const auto& [k, v] : engine()->pvars())
                          if (k.compare(0, prefix.size(), prefix) == 0) out.set(k, v);
                      return text(out.dump());
                  } });
    t.push_back({ "set_variable", "Sets a skin variable (pvar), saves it and repaints.",
                  schema({ { "name", prop("string", "Variable name") }, { "value", prop("string", "New value") } }, { "name", "value" }),
                  [](const Json& args) {
                      SkinEngine* e = engine();
                      const std::string& name = mcp::arg_string(args, "name");
                      e->set_pvar(name, mcp::arg_string(args, "value"));
                      e->save_pvars();
                      e->repaint_all();
                      return text(name + " = " + e->get_pvar(name));
                  } });
    t.push_back({ "eval_titleformat", "Evaluates a titleformat expression with the skin's $functions and variables (the playing or focused track's fields).",
                  schema({ { "expression", prop("string", "Titleformat") } }, { "expression" }),
                  [](const Json& args) { return text(engine()->eval_text(mcp::arg_string(args, "expression"))); } });
    t.push_back({ "read_log", "The last lines of foo_ui_panels.log (warnings and errors; info lines too with verbose logging).",
                  schema({ { "lines", prop("integer", "How many lines, 100 by default") } }), [](const Json& args) {
                      const auto all = log::Logger::get().recent();
                      const std::size_t n = (std::size_t)std::max(1.0, args["lines"].as_number(100));
                      std::string out = "log: " + log::Logger::get().path() + "\n";
                      for (std::size_t i = all.size() > n ? all.size() - n : 0; i < all.size(); ++i) out += all[i] + "\n";
                      return text(out);
                  } });
    t.push_back({ "get_diagnostics", "The Copy Diagnostics report: versions, OS, components, the skin, its panels and problems, and the recent log.",
                  schema({}), [](const Json&) { return text(collect_diagnostics()); } });
    for (mcp::Tool& tool : mcp::file_tools(file_policy())) t.push_back(std::move(tool));
    return mcp::on_thread(std::move(t), [](std::function<void()> fn) { fb2k::inMainThread(std::move(fn)); }, g_quitting,
                          [](const std::string& line) { log::info("mcp", line); });
}

std::string token() {
    if (g_mcp_token_cfg.get().is_empty()) g_mcp_token_cfg = mcp::random_token().c_str();
    return g_mcp_token_cfg.get().c_str();
}

void stop() {
    if (!listener().running()) return;
    listener().stop();
    log::note("mcp", "server stopped");
}

void start() {
    stop();
    auto server = std::make_shared<const mcp::Server>(mcp::ServerInfo{ "foo_ui_panels", PUI_VERSION, kInstructions, token() }, tools());
    std::string error;
    const bool ok = listener().start(kFirstPort, kPortTries,
                                     [server](const mcp::HttpRequest& req) {
                                         mcp::HttpResponse r = server->handle(req);
                                         if ((r.status == 401 || r.status == 403) && ++g_rejected <= 20)
                                             log::warn("mcp", "refused a request (" + std::to_string(r.status) + ": " + r.body.substr(0, r.body.find('\n')) + "; Host " +
                                                                  (req.headers.count("host") ? req.headers.at("host") : std::string("none")) + ")");
                                         return r;
                                     },
                                     error);
    if (ok) log::note("mcp", "server listening on http://127.0.0.1:" + std::to_string(listener().port()) + "/mcp");
    else log::warn("mcp", "server didn't start: " + error);
}

class McpInit : public initquit {
public:
    void on_init() override {
        if (g_mcp_cfg.get()) start();
    }
    void on_quit() override {
        g_quitting = true;
        stop();
    }
};
FB2K_SERVICE_FACTORY(McpInit);

}

bool mcp_enabled() { return g_mcp_cfg.get(); }

void set_mcp_enabled(bool on) {
    g_mcp_cfg = on;
    if (on) start();
    else stop();
}

void mcp_new_token() {
    g_mcp_token_cfg = mcp::random_token().c_str();
    if (g_mcp_cfg.get()) start();
}

bool mcp_listening() { return listener().running(); }

std::string mcp_status() {
    if (!g_mcp_cfg.get()) return "off";
    if (!listener().running()) return "on, not listening (see the log)";
    return "listening on http://127.0.0.1:" + std::to_string(listener().port()) + "/mcp";
}

std::string mcp_url() { return "http://127.0.0.1:" + std::to_string(listener().running() ? listener().port() : kFirstPort) + "/mcp"; }

std::string mcp_token() { return token(); }

std::string mcp_setup_text() { return mcp::setup_text("foo_ui_panels", mcp_url(), token()); }

}
