#include <cmath>
#include "skin_engine.h"
#include "image_cache.h"
#include "diagnostics.h"
#include "log.h"
#include "js_panel_api.h"
#include <cstring>

namespace pui {

static bool eq(const char* name, size_t len, const char* lit) {
    return strlen(lit) == len && memcmp(name, lit, len) == 0;
}
static std::string param_str(titleformat_hook_function_params* p, size_t i) {
    const char* s = nullptr; size_t n = 0;
    p->get_param(i, s, n);
    return std::string(s ? s : "", s ? n : 0);
}

static bool core_knows_function(const std::string& name) {
    struct NoHook : titleformat_hook {
        bool process_field(titleformat_text_out*, const char*, t_size, bool& found) override { found = false; return false; }
        bool process_function(titleformat_text_out*, const char*, t_size, titleformat_hook_function_params*, bool& found) override { found = false; return false; }
    };
    static std::map<std::string, bool> known;
    static std::string marker;
    static metadb_handle_ptr track;
    if (track.is_empty()) metadb::get()->handle_create(track, make_playable_location("pui-probe://", 0));
    auto render = [](const std::string& code) {
        titleformat_object::ptr obj; pfc::string8 out; NoHook hook;
        if (titleformat_compiler::get()->compile(obj, code.c_str())) track->format_title(&hook, out, obj, nullptr);
        return std::string(out.get_ptr());
    };
    if (marker.empty()) marker = render("$pui_no_such_function_qz()");
    auto it = known.find(name);
    if (it != known.end()) return it->second;
    std::string args;
    for (int n = 0; n <= 4; ++n) {
        if (render("$" + name + "(" + args + ")") != marker) return known[name] = true;
        args += args.empty() ? "a" : ",a";
    }
    return known[name] = false;
}

class DrawString : public pfc::string_base {
public:
    const std::string& buf() const { return m_buf; }
    const char* get_ptr() const override { return m_buf.c_str(); }
    void add_string(const char* s, t_size n = SIZE_MAX) override { m_buf.append(s, n == SIZE_MAX ? strlen(s) : n); }
    void truncate(t_size len) override { if (len < m_buf.size()) m_buf.resize(len); }
    t_size get_length() const override { return m_buf.size(); }
    char* lock_buffer(t_size req) override { m_buf.resize(req); return m_buf.empty() ? nullptr : &m_buf[0]; }
    void unlock_buffer() override { m_buf.resize(strlen(m_buf.c_str())); }
private:
    std::string m_buf;
};

struct TfOut : ScriptOut {
    titleformat_text_out* tf;
    explicit TfOut(titleformat_text_out* o) : tf(o) {}
    void write(std::string_view s) override { tf->write(titleformat_inputtypes::unknown, s.data(), s.size()); }
};

class SkinHook : public titleformat_hook, public ScriptEnv {
public:
    SkinHook(SkinEngine* e, gfx::Canvas& cv, int w, int h, const metadb_handle_ptr& track = metadb_handle_ptr(),
             int hoverX = -1, int hoverY = -1)
        : m_e(e), m_track(track), m_rt(e->m_st, *this, cv, w, h, hoverX, hoverY) {}

    ScriptRuntime& runtime() { return m_rt; }

    void panel_placed(gfx::Canvas& cv, const Placement& p) override { m_e->paint_windowless(cv, p); }

    bool process_field(titleformat_text_out* out, const char* name, t_size len, bool& found) override {
        found = true;
        TfOut o(out);
        if (eq(name, len, "_width")  || eq(name, len, "el_width"))  { o.write_int(m_rt.width()); return true; }
        if (eq(name, len, "_height") || eq(name, len, "el_height")) { o.write_int(m_rt.height()); return true; }
        if (eq(name, len, "_isplaying")) {
            if (playback_control::get()->is_playing()) o.write("1");
            return true;
        }
        if (eq(name, len, "_ispaused")) {
            if (playback_control::get()->is_paused()) o.write("1");
            return true;
        }
        if (eq(name, len, "cwb_volume")) {
            o.write_int(std::lround(playback_control::get()->get_volume())); return true;
        }
        if (eq(name, len, "panel_volume")) {
            o.write_int(std::lround((playback_control::get()->get_volume() + 100.0f) * 10.0f)); return true;
        }
        if (eq(name, len, "rating")) {
            metadb_handle_ptr t = m_track;
            if (t.is_empty()) playback_control::get()->get_now_playing(t);
            metadb_info_container::ptr info;
            if (t.is_valid() && t->get_info_ref(info) && info->info().meta_get_count_by_name("NAVIDROME_RATING") > 0) {
                o.write(info->info().meta_get("NAVIDROME_RATING", 0));
                return true;
            }
            found = false; return false;
        }
        if (eq(name, len, "cwb_playback_order")) {
            auto pm = playlist_manager::get();
            const char* nm = pm->playback_order_get_name(pm->playback_order_get_active());
            if (nm) o.write(nm);
            return true;
        }
        if (eq(name, len, "cwb_activelist") || eq(name, len, "cwb_playinglist")) {
            auto pm = playlist_manager::get();
            t_size idx = eq(name, len, "cwb_activelist") ? pm->get_active_playlist() : pm->get_playing_playlist();
            pfc::string8 nm;
            if (idx != pfc_infinite && pm->playlist_get_name(idx, nm)) o.write(nm.get_ptr());
            return true;
        }
        if (eq(name, len, "glass")) { found = false; return true; }
        if (eq(name, len, "_trackinfo_notrack")) {
            metadb_handle_ptr t = m_track;
            if (t.is_empty()) playback_control::get()->get_now_playing(t);
            found = t.is_empty();
            if (found) o.write("1");
            return true;
        }
        if (eq(name, len, "pui_skin_folder")) { o.write(m_e->m_st.base); return true; }
        if (eq(name, len, "pui_mini_mode")) {
            found = m_e->in_mini_mode();
            if (found) o.write("1");
            return true;
        }
        if (eq(name, len, "pui_dark")) {
            found = m_e->m_dark;
            if (found) o.write("1");
            return true;
        }
        if (eq(name, len, "pui_zoom")) {
            o.write(std::to_string(m_e->m_main ? (int)std::lround(m_e->m_main->zoom() * 100) : 100));
            return true;
        }
        if (eq(name, len, "pui_profile_folder")) {
            pfc::string8 native;
            try { filesystem::g_get_native_path(core_api::get_profile_path(), native); } catch (...) {}
            std::string p = native.get_ptr();
            while (!p.empty() && (p.back() == '/' || p.back() == '\\')) p.pop_back();
            o.write(p);
            return true;
        }
        if (eq(name, len, "foobar_path")) {
            pfc::string8 p; filesystem::g_get_display_path(core_api::get_profile_path(), p);
            o.write(p.get_ptr()); return true;
        }
        found = false; return false;
    }

    bool process_function(titleformat_text_out* out, const char* name, t_size len,
                          titleformat_hook_function_params* p, bool& found) override {
        const ScriptFunction* f = find_script_function(std::string_view(name, len));
        const t_size argc = p->get_param_count();
        if (!f || argc < f->minArgs) { found = false; return false; }
        ScriptArgs a;
        a.v.reserve(argc);
        for (t_size i = 0; i < argc; ++i) a.v.push_back(param_str(p, i));
        TfOut o(out);
        const bool known = m_rt.call(std::string_view(name, len), a, o);
        found = known && o.truth != 0;
        return known;
    }

    titleformat_object::ptr compile_cached(std::map<std::string, titleformat_object::ptr>& cache, const std::string& text) {
        auto it = cache.find(text);
        if (it == cache.end()) {
            it = cache.emplace(text, titleformat_object::ptr()).first;
            titleformat_compiler::get()->compile_safe(it->second, defer_button_images(text).c_str());
        }
        return it->second;
    }

    std::string eval(const std::string& in) override {
        if (m_depth >= 8 || in.empty()) return in;
        auto obj = compile_cached(m_e->m_evalcache, in);
        if (obj.is_empty()) return in;
        pfc::string8 out;
        m_depth++;
        obj->run(this, out, nullptr);
        m_depth--;
        return std::string(out.get_ptr(), out.length());
    }

    struct PassThrough : public pfc::string_base {
        titleformat_text_out* out;
        explicit PassThrough(titleformat_text_out* o) : out(o) {}
        const char* get_ptr() const override { return ""; }
        void add_string(const char* s, t_size n) override { out->write(titleformat_inputtypes::unknown, s, n); }
        void truncate(t_size) override {}
        t_size get_length() const override { return 0; }
        char* lock_buffer(t_size) override { return nullptr; }
        void unlock_buffer() override {}
    };
    void replay(ScriptOut& out, const std::string& text) override {
        if (m_depth >= 8 || text.empty()) return;
        auto obj = compile_cached(m_e->m_evalcache, text);
        if (obj.is_empty()) return;
        PassThrough sink(static_cast<TfOut&>(out).tf);
        m_depth++;
        obj->run(this, sink, nullptr);
        m_depth--;
    }

    void run_subscript(ScriptRuntime& rt, const std::string& text) override {
        auto obj = compile_cached(m_e->m_subcache, text);
        if (obj.is_empty()) return;
        DrawString out;
        rt.set_text_buffer(&out.buf());
        obj->run(this, out, nullptr);
        rt.set_text_buffer(nullptr);
    }

    bool draw_image(gfx::Canvas& cv, const std::string& path, int x, int y, int w, int h, int alpha, int flip) override {
        return pui::draw_image(cv, path, x, y, w, h, alpha, flip);
    }
    bool draw_cover(gfx::Canvas& cv, const std::string& path, int x, int y, int w, int h, int alpha, int flip) override {
        return draw_cover_art(cv, path, m_track, x, y, w, h, alpha, flip);
    }
    bool draw_image_part(gfx::Canvas& cv, const std::string& path, int dx, int dy, int dw, int dh,
                         float sx, float sy, float sw, float sh, int alpha) override {
        return pui::draw_image_part(cv, path, dx, dy, dw, dh, sx, sy, sw, sh, alpha);
    }
    bool image_size(const std::string& path, int& w, int& h) override { return image_natural_size(path, w, h); }
    bool file_exists(const std::string& path) override { return pui::file_exists(path); }
    std::string find_file(const std::string& pattern) override { return pui::find_file(pattern); }
    void report(const std::string& msg) override { m_e->report_once(msg); }
    void set_titlebar_visible(bool v) override { if (m_e->m_main) m_e->m_main->set_titlebar_visible(v); }
    void set_tray(const std::string& tip) override { if (m_e->m_main) m_e->m_main->set_tray(tip); }
    bool font_exists(const std::string& face) override {
        gfx::Pixels px;
        px.w = px.h = 1;
        px.pargb.assign(1, 0);
        auto cv = gfx::pixels_canvas(px);
        gfx::FontSpec spec;
        spec.face = face;
        return cv && cv->set_font(spec);
    }
    bool has_albumart() override { return now_playing_art() != nullptr; }
    void set_title(const std::string& t) override { if (m_e->m_main) m_e->m_main->set_title(t); }

private:
    SkinEngine* m_e;
    metadb_handle_ptr m_track;
    int m_depth = 0;
    ScriptRuntime m_rt;
};

void SkinEngine::report_once(const std::string& msg) {
    if (m_reported.insert(msg).second) log::console(log::Level::Warn, "script", msg);
}

void SkinEngine::describe(DiagnosticsInfo& d) const {
    ++d.playerWindows;
    if (!d.skinDir.empty()) return;
    d.skinDir = m_st.base;
    d.mainScript = main_script_label();
    d.skinConfig = !m_st.cfg.empty();
    d.wizard = m_wizard;
    d.miniMode = in_mini_mode();
    for (const auto& [name, slot] : m_panels) {
        std::string kind = panel_kind_name(slot.kind);
        const std::string script = m_st.cfg.str("panel." + name + ".script");
        if (!script.empty()) kind += ", script " + script;
        if (panel_transparent(name)) kind += ", transparent";
        if (auto o = m_panelOverrides.find(name); o != m_panelOverrides.end()) {
            if (o->second.hidden) kind += ", hidden by PANEL:";
            if (o->second.moved)
                kind += ", moved to " + std::to_string(o->second.x) + "," + std::to_string(o->second.y) + "," +
                        std::to_string(o->second.w) + "x" + std::to_string(o->second.h);
        }
        if (!slot.shown) kind += ", not shown";
        d.panels.emplace_back(name, kind);
    }
    for (const auto& [label, list] : m_problems) {
        std::vector<std::string> msgs;
        for (const auto& p : list) msgs.push_back(std::string(p.serious ? "" : "(minor) ") + p.text());
        if (!msgs.empty()) d.problems.emplace_back(label, std::move(msgs));
    }
}

void SkinEngine::diagnose_script(const std::string& where, const std::string& text) {
    m_problems.erase(where);
    std::set<std::string> unknown, stubbed;
    for (const std::string& name : script_calls(text)) {
        const ScriptFunction* f = find_script_function(name);
        if (f && f->status == ScriptFunction::Status::Stub) stubbed.insert("$" + name);
        else if (!f && !core_knows_function(name)) unknown.insert("$" + name);
    }
    auto join = [](const std::set<std::string>& names) {
        std::string out;
        for (auto& n : names) { if (!out.empty()) out += ", "; out += n; }
        return out;
    };
    if (!unknown.empty()) {
        report_once("" + where + ": unsupported function(s), rendered as errors: " + join(unknown));
        m_problems[where].push_back({ N_("Uses functions nothing installed knows (drawn as errors if reached)"), false, join(unknown) });
    }
    if (!stubbed.empty())
        report_once("" + where + ": not implemented yet, ignored: " + join(stubbed));
}

void SkinEngine::render(gfx::Canvas& cv, int width, int height) {
    if (m_script.is_empty() || !m_main) return;
    if (!m_pvars_loaded) { load_pvars(); m_pvars_loaded = true; }

    m_st.placements.clear();
    m_st.buttons.clear();
    m_wlOrder.clear();
    m_rendering = true;
    { SkinHook hook(this, cv, width, height, metadb_handle_ptr(), m_hoverX, m_hoverY);
      DrawString out; hook.runtime().set_text_buffer(&out.buf());
      bool ran = false;
      if (playback_control::get()->is_playing())
          ran = playback_control::get()->playback_format_title(&hook, out, m_script, nullptr, playback_control::display_level_all);
      if (!ran) m_script->run(&hook, out, nullptr);
      hook.runtime().finish();
      gfx::Color accent;
      const bool haveAccent = theme_color(accent);
      hook.runtime().apply_selected_buttons(m_st.buttons, haveAccent, accent); }
    m_rendering = false;
    draw_button_feedback(cv);

    m_problemMarker = draw_problem_marker(cv, width, height, main_script_label(), true);

    for (auto& p : m_st.placements) p = remap_panel(p);
    hide_unrequested_panels();
    for (const auto& p : m_st.placements) dispatch_placement(p, 0, 0);
    notify_state();
}

void SkinEngine::notify_state() {
    if (!m_main) return;
    PvarMap now;
    now["mini_mode"] = in_mini_mode() ? "1" : "0";
    now["zoom"] = std::to_string((int)std::lround(m_main->zoom() * 100));
    for (const auto& [name, slot] : m_panels) {
        const gfx::Rect& r = slot.rect;
        now["panel." + name] = slot.shown ? std::to_string(r.x) + "," + std::to_string(r.y) + "," +
                                                std::to_string(r.w) + "," + std::to_string(r.h)
                                          : std::string();
    }
    const bool first = m_stateNotified.empty();
    const auto changes = changed_pvars(m_stateNotified, now);
    m_stateNotified = now;
    if (first || changes.empty()) return;
    service_enum_t<js_panel::js_panel_notify_api> e;
    service_ptr_t<js_panel::js_panel_notify_api> api;
    while (e.next(api)) {
        service_ptr_t<js_panel::js_panel_notify_api_v2> v2;
        if (!api->service_query_t(v2)) continue;
        for (const auto& [name, value] : changes) v2->state_changed(name.c_str(), value.c_str());
    }
}

std::string SkinEngine::eval_text(const std::string& expr) {
    if (expr.empty() || !m_main) return {};
    if (!m_pvars_loaded) { load_pvars(); m_pvars_loaded = true; }
    titleformat_object::ptr obj;
    if (!titleformat_compiler::get()->compile(obj, expr.c_str()) || obj.is_empty()) return {};
    gfx::Pixels px;
    px.w = px.h = 1;
    px.pargb.assign(1, 0);
    auto cv = gfx::pixels_canvas(px);
    if (!cv) return {};
    const gfx::Rect r = m_main->client_rect();
    std::vector<Button> buttons;
    std::vector<Placement> placements;
    m_st.capture = &buttons;
    m_st.capturePlacements = &placements;
    std::string text;
    {
        SkinHook hook(this, *cv, r.w, r.h, metadb_handle_ptr(), -1, -1);
        DrawString out;
        hook.runtime().set_text_buffer(&out.buf());
        bool ran = false;
        if (playback_control::get()->is_playing())
            ran = playback_control::get()->playback_format_title(&hook, out, obj, nullptr, playback_control::display_level_all);
        if (!ran) obj->run(&hook, out, nullptr);
        text = out.buf();
        hook.runtime().finish();
    }
    m_st.capture = nullptr;
    m_st.capturePlacements = nullptr;
    return text;
}

void SkinEngine::draw_script(gfx::Canvas& cv, int w, int h,
                             const service_ptr_t<titleformat_object>& script,
                             const metadb_handle_ptr& track,
                             std::vector<Button>* capture,
                             int hoverX, int hoverY,
                             std::vector<Placement>* placementsOut) {
    if (script.is_empty()) return;
    if (capture) { capture->clear(); m_st.capture = capture; }
    if (placementsOut) { placementsOut->clear(); m_st.capturePlacements = placementsOut; }
    m_st.tfvars["width"] = std::to_string(w);
    m_st.tfvars["height"] = std::to_string(h);
    SkinHook hook(this, cv, w, h, track, hoverX, hoverY);
    DrawString out; hook.runtime().set_text_buffer(&out.buf());
    metadb_handle_ptr np;
    bool ran = false;
    if (track.is_valid() && playback_control::get()->get_now_playing(np) && np == track)
        ran = playback_control::get()->playback_format_title(
            &hook, out, script, nullptr, playback_control::display_level_all);
    if (!ran && track.is_valid()) { track->format_title(&hook, out, script, nullptr); ran = true; }
    if (!ran) script->run(&hook, out, nullptr);
    hook.runtime().finish();
    m_st.capture = nullptr;
    m_st.capturePlacements = nullptr;
    gfx::Color accent;
    const bool haveAccent = theme_color(accent);
    if (capture) hook.runtime().apply_selected_buttons(*capture, haveAccent, accent);
    else if (!m_st.buttons.empty()) hook.runtime().apply_selected_buttons(m_st.buttons, haveAccent, accent);
}

}
