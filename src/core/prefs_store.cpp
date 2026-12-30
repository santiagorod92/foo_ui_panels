#include "prefs_model.h"
#include "ui_font.h"
#include "prefs_store.h"
#include "skin_engine.h"
#include "skin_paths.h"
#include "ui_settings.h"
#include "diagnostics.h"
#include "log.h"
#include "mcp_server.h"
#include "fs_util.h"
#include <functional>

namespace pui {

std::string skin_preview_cache_path(const std::string& skinDir) {
    pfc::string8 native;
    try { filesystem::g_get_native_path(core_api::get_profile_path(), native); } catch (...) { return {}; }
    if (native.is_empty()) return {};
    std::string name = fs_utf8(fs_path(skinDir).filename());
    for (auto& c : name) if (!isalnum((unsigned char)c) && c != '-' && c != '_') c = '_';
    char hash[20];
    snprintf(hash, sizeof hash, "%08x", (unsigned)(std::hash<std::string>{}(skinDir) & 0xffffffffu));
    return std::string(native.get_ptr()) + kPathSep + "foo_ui_panels-previews" + kPathSep + name + "-" + hash + ".png";
}

namespace {

class StoreBackend : public PrefsBackend {
public:
    PrefsSettings load() override {
        PrefsSettings s;
        s.root = skins_root();
        s.active = active_skin();
        s.main = main_script_override();
        s.zoom = zoom_setting();
        s.onTop = always_on_top();
        s.verbose = verbose_logging();
        s.mcpEnabled = mcp_enabled();
        s.language = ui_language();
        s.pvars = load_all_pvars();
        refresh_ui_font(s.pvars);
        return s;
    }

    void store(const PrefsSettings& now, const PrefsSettings& before) override {
        set_skins_root(now.root);
        set_active_skin(now.active);
        set_main_script_override(now.main);
        const bool skinChanged = now.root != before.root || now.active != before.active || now.main != before.main;
        if (serialize_pvars(now.pvars) != serialize_pvars(before.pvars)) {
            const PvarMap stored = load_all_pvars();
            for (SkinEngine* e : SkinEngine::live()) {
                for (auto& [k, v] : now.pvars) if (e->get_pvar(k) != v) e->set_pvar(k, v);
                for (auto& [k, v] : stored) if (!now.pvars.count(k)) e->set_pvar(k, "");
            }
            save_all_pvars(now.pvars);
        }
        set_zoom_setting(now.zoom);
        set_always_on_top(now.onTop);
        set_verbose_logging(now.verbose);
        if (now.mcpEnabled != before.mcpEnabled) set_mcp_enabled(now.mcpEnabled);
        set_ui_language(now.language);
        if (skinChanged) log::info("prefs", "skin changed to " + (now.active.empty() ? now.root : now.root + "/" + now.active));
        if (skinChanged) SkinEngine::reload_all();
        apply_view_settings();
    }

    std::vector<std::string> list_skins(const std::string& root) override { return pui::list_skins(root); }
    std::string skin_dir(const std::string& root, const std::string& active) override {
        return resolve_skin_dir_for(root, active);
    }
    std::string diagnostics() override { return collect_diagnostics(); }
    std::string log_path() override { return log::Logger::get().path(); }
    std::string mcp_status() override {
        if (!mcp_enabled()) return tr("The MCP server is off.");
        if (!mcp_listening()) return tr("The MCP server couldn't start; see the log.");
        return trf("The MCP server is listening on {0}.", { mcp_url() });
    }
    std::string mcp_url() override { return pui::mcp_url(); }
    std::string mcp_token() override { return pui::mcp_token(); }
    void mcp_new_token() override { pui::mcp_new_token(); }
    std::string cached_preview(const std::string& skinDir) override {
        const std::string p = skin_preview_cache_path(skinDir);
        std::error_code ec;
        return !p.empty() && std::filesystem::is_regular_file(fs_path(p), ec) ? p : std::string();
    }
};

}

const GUID& prefs_page_guid() {
    static const GUID g = { 0x9c1d9f3a, 0x2b7e, 0x4a6c, { 0x9f, 0x0d, 0x7e, 0x3c, 0x5a, 0x8b, 0x1d, 0x40 } };
    return g;
}

void show_preferences_page() { ui_control::get()->show_preferences(prefs_page_guid()); }

bool open_layout_wizard() {
    if (SkinEngine::live().empty()) return false;
    SkinEngine::live().front()->show_layout_wizard();
    ui_control::get()->activate();
    return true;
}

PrefsBackend& prefs_backend() {
    static StoreBackend b;
    return b;
}

}
