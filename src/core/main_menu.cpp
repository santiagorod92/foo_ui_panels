#include "mcp_server.h"
#include "skin_engine.h"
#include "skin_paths.h"
#include "ui_logic.h"
#include "ui_settings.h"
#include "log.h"
#include "../update/updater.h"

namespace pui {

namespace {

const GUID g_group_panels = { 0xb2d74e19, 0x5c3a, 0x4f86, { 0x9e, 0x17, 0x0a, 0x6c, 0x8d, 0x2f, 0x4b, 0x53 } };
const GUID g_group_skins = { 0xc7a15f3e, 0x2d84, 0x4b69, { 0x8f, 0x01, 0x5e, 0x3b, 0x9a, 0x7c, 0x6d, 0x24 } };
const GUID g_group_skin_cmds = { 0xd4e82a61, 0x7b9f, 0x4c35, { 0xa6, 0xd0, 0x1f, 0x8e, 0x3c, 0x5b, 0x9a, 0x72 } };
const GUID g_group_mcp = { 0x8f3c61a2, 0x4d07, 0x4e95, { 0xb1, 0x6a, 0x2c, 0x90, 0x5e, 0xd4, 0x37, 0x8b } };

class translated_group : public mainmenu_group_popup {
public:
    translated_group(const GUID& id, const GUID& parent, t_uint32 priority, const char* name)
        : m_id(id), m_parent(parent), m_priority(priority), m_name(name) {}
    GUID get_guid() override { return m_id; }
    GUID get_parent() override { return m_parent; }
    t_uint32 get_sort_priority() override { return m_priority; }
    void get_display_string(pfc::string_base& out) override { out = tr(m_name); }
private:
    GUID m_id, m_parent;
    t_uint32 m_priority;
    const char* m_name;
};
FB2K_SERVICE_FACTORY_PARAMS(translated_group, g_group_panels, mainmenu_groups::view, mainmenu_commands::sort_priority_dontcare, "Panels UI");
FB2K_SERVICE_FACTORY_PARAMS(translated_group, g_group_skins, g_group_panels, mainmenu_commands::sort_priority_base + 1, N_("Skin"));
FB2K_SERVICE_FACTORY_PARAMS(translated_group, g_group_skin_cmds, g_group_panels, mainmenu_commands::sort_priority_base + 2, N_("Skin commands"));
FB2K_SERVICE_FACTORY_PARAMS(translated_group, g_group_mcp, g_group_panels, mainmenu_commands::sort_priority_base + 3, N_("MCP server"));

SkinEngine* engine() { return SkinEngine::live().empty() ? nullptr : SkinEngine::live().front(); }

GUID guid_for(const std::string& kind, const std::string& name) {
    uint8_t h[16];
    name_hash128("foo_ui_panels/" + kind + "/" + name, h);
    GUID g;
    g.Data1 = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
    g.Data2 = (uint16_t)(h[4] | h[5] << 8);
    g.Data3 = (uint16_t)(h[6] | h[7] << 8);
    for (int i = 0; i < 8; ++i) g.Data4[i] = h[8 + i];
    return g;
}

class panels_commands : public mainmenu_commands {
    enum Cmd { kMini, kZoomIn, kZoomOut, kZoomReset, kReload, kProblems, kWizard, kImport, kImportFooava, kImportPui, kOnTop };
    struct Entry { Cmd cmd; GUID id; const char* name; const char* desc; };
    static const std::vector<Entry>& entries() {
        static const std::vector<Entry> e = {
            { kMini, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x02 } }, N_("Mini mode"),
              N_("Switches between the skin's compact layout and the full window (skins that declare one).") },
            { kZoomIn, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x03 } }, N_("Zoom in"),
              N_("Makes the whole skin bigger.") },
            { kZoomOut, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x04 } }, N_("Zoom out"),
              N_("Makes the whole skin smaller.") },
            { kZoomReset, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x05 } }, N_("Reset zoom"),
              N_("Back to automatic zoom (the system's display scaling).") },
            { kReload, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x06 } }, N_("Reload skin"),
              N_("Reloads the active skin from disk.") },
            { kProblems, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x07 } }, N_("Show script problems"),
              N_("Marks panels whose script doesn't compile, is missing or uses unknown functions.") },
            { kWizard, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x08 } }, N_("Layout wizard..."),
              N_("Start from a ready-made layout, or pick a skin folder.") },
            { kImport, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x09 } }, N_("Import Columns UI layout..."),
              N_("Turns a Columns UI layout export (.fcl), such as a theme's, into a skin and switches to it.") },
            { kImportFooava, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x0a } }, N_("Import fooAvA installer..."),
              N_("Turns the fooAvA 1.05 installer (.exe, not run) into a skin and switches to it.") },
            { kImportPui, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x0b } }, N_("Import Panels UI configuration (.pui)..."),
              N_("Turns a skin made for the original Panels UI (a .pui file and the folder it's in) into a skin and switches to it.") },
#ifdef __APPLE__
            { kOnTop, { 0xe1a4c2b0, 0x3f51, 0x4d7a, { 0x9b, 0x26, 0x4c, 0x8e, 0x1d, 0x6f, 0x3a, 0x01 } }, N_("Always on top"),
              N_("Keeps the player window above other windows.") },
#endif
        };
        return e;
    }
public:
    t_uint32 get_command_count() override { return (t_uint32)entries().size(); }
    GUID get_command(t_uint32 i) override { return i < entries().size() ? entries()[i].id : pfc::guid_null; }
    void get_name(t_uint32 i, pfc::string_base& out) override { out = i < entries().size() ? tr(entries()[i].name) : ""; }
    bool get_description(t_uint32 i, pfc::string_base& out) override {
        if (i >= entries().size()) return false;
        out = tr(entries()[i].desc);
        return true;
    }
    GUID get_parent() override { return g_group_panels; }
    t_uint32 get_sort_priority() override { return mainmenu_commands::sort_priority_base; }
    bool get_display(t_uint32 i, pfc::string_base& text, t_uint32& flags) override {
        flags = 0;
        get_name(i, text);
        if (i >= entries().size()) return true;
        SkinEngine* e = engine();
        switch (entries()[i].cmd) {
        case kMini:
            if (!e || !e->mini_mode_available()) flags |= flag_disabled;
            else if (e->in_mini_mode()) flags |= flag_checked;
            break;
        case kZoomReset: {
            const int pct = effective_zoom_percent();
            const std::string now = std::to_string(pct);
            text = (zoom_setting() == 0 ? trf("Reset zoom (now {0}%, automatic)", { now }) : trf("Reset zoom (now {0}%)", { now })).c_str();
            if (zoom_setting() == 0) flags |= flag_disabled;
            break;
        }
        case kReload: case kWizard: case kImport: case kImportFooava: case kImportPui: if (!e) flags |= flag_disabled; break;
        case kOnTop: if (always_on_top()) flags |= flag_checked; break;
        case kProblems: if (show_script_problems()) flags |= flag_checked; break;
        default: break;
        }
        return true;
    }
    void execute(t_uint32 i, service_ptr_t<service_base>) override {
        if (i >= entries().size()) return;
        SkinEngine* e = engine();
        switch (entries()[i].cmd) {
        case kMini: if (e) e->toggle_mini_mode(); break;
        case kZoomIn: step_zoom(+1); break;
        case kZoomOut: step_zoom(-1); break;
        case kZoomReset: step_zoom(0); break;
        case kReload: SkinEngine::reload_all(); break;
        case kWizard: if (e) e->show_layout_wizard(); break;
        case kImport: if (e) e->run_actions("SKIN:IMPORT_FCL"); break;
        case kImportFooava: if (e) e->run_actions("SKIN:IMPORT_FOOAVA"); break;
        case kImportPui: if (e) e->run_actions("SKIN:IMPORT_PUI"); break;
        case kOnTop: set_always_on_top(!always_on_top()); break;
        case kProblems: set_show_script_problems(!show_script_problems()); break;
        }
    }
};
FB2K_SERVICE_FACTORY(panels_commands);

class mcp_commands : public mainmenu_commands {
    enum Cmd { kEnabled, kCopySetup, kNewToken, kCount };
public:
    t_uint32 get_command_count() override { return kCount; }
    GUID get_command(t_uint32 i) override {
        GUID g = { 0x3b7e0d59, 0xa2c4, 0x4f18, { 0x86, 0x5d, 0x1e, 0xb3, 0x7a, 0x40, 0xc9, 0x20 } };
        g.Data4[7] = (unsigned char)(g.Data4[7] + i);
        return g;
    }
    void get_name(t_uint32 i, pfc::string_base& out) override {
        out = i == kEnabled ? tr(N_("Enabled")) : i == kCopySetup ? tr(N_("Copy client setup")) : tr(N_("New token"));
    }
    bool get_description(t_uint32 i, pfc::string_base& out) override {
        out = i == kEnabled ? tr(N_("Serves the Model Context Protocol on this computer (127.0.0.1) so AI assistants can read and edit the skin, see the window and run its actions. Every request needs the token."))
            : i == kCopySetup ? tr(N_("Copies the server's URL, its token and the configuration for Claude Code, Claude Desktop, Cursor and VS Code."))
                              : tr(N_("Replaces the token; clients using the old one are refused."));
        return true;
    }
    GUID get_parent() override { return g_group_mcp; }
    bool get_display(t_uint32 i, pfc::string_base& text, t_uint32& flags) override {
        get_name(i, text);
        flags = i == kEnabled && mcp_enabled() ? flag_checked : 0;
        return true;
    }
    void execute(t_uint32 i, service_ptr_t<service_base>) override {
        if (i == kEnabled) {
            set_mcp_enabled(!mcp_enabled());
            std::string msg;
            if (!mcp_enabled()) msg = tr("The MCP server is off.");
            else if (!mcp_listening()) msg = tr("The MCP server couldn't start; see the log.");
            else msg = trf("The MCP server is listening on {0}.", { mcp_status().substr(std::string("listening on ").size()) }) + "\n\n" +
                       tr("Use View > Panels UI > MCP server > Copy client setup to connect an AI assistant.");
            ui::message_box(nullptr, "Panels UI", msg);
            return;
        }
        if (i == kNewToken) mcp_new_token();
        if (!mcp_listening()) {
            ui::message_box(nullptr, "Panels UI", tr("Turn the MCP server on first: View > Panels UI > MCP server > Enabled."));
            return;
        }
        const std::string setup = mcp_setup_text();
        const bool ok = ui::copy_to_clipboard(setup);
        ui::message_box(nullptr, "Panels UI", std::string(ok ? tr("Copied to the clipboard:") : tr("Couldn't copy to the clipboard:")) + "\n\n" + setup);
    }
};
FB2K_SERVICE_FACTORY(mcp_commands);

class skin_list_commands : public mainmenu_commands {
public:
    t_uint32 get_command_count() override { refresh(); return (t_uint32)m_skins.size(); }
    GUID get_command(t_uint32 i) override { return i < m_skins.size() ? guid_for("skin", m_skins[i]) : pfc::guid_null; }
    void get_name(t_uint32 i, pfc::string_base& out) override { out = i < m_skins.size() ? m_skins[i].c_str() : ""; }
    bool get_description(t_uint32 i, pfc::string_base& out) override {
        if (i >= m_skins.size()) return false;
        out = tr("Switches Panels UI to this skin.");
        return true;
    }
    GUID get_parent() override { return g_group_skins; }
    bool get_display(t_uint32 i, pfc::string_base& text, t_uint32& flags) override {
        get_name(i, text);
        flags = (i < m_skins.size() && m_skins[i] == active_skin()) ? flag_radiochecked : 0;
        return true;
    }
    void execute(t_uint32 i, service_ptr_t<service_base>) override {
        if (i >= m_skins.size()) return;
        if (m_skins[i] != active_skin()) {
            set_active_skin(m_skins[i]);
            set_main_script_override("");
        }
        SkinEngine::reload_all();
    }
private:
    void refresh() { m_skins = list_skins(skins_root()); }
    std::vector<std::string> m_skins;
};
FB2K_SERVICE_FACTORY(skin_list_commands);

class skin_commands : public mainmenu_commands {
public:
    t_uint32 get_command_count() override {
        SkinEngine* e = engine();
        m_cmds = e ? e->skin_commands() : decltype(m_cmds)();
        return (t_uint32)m_cmds.size();
    }
    GUID get_command(t_uint32 i) override { return i < m_cmds.size() ? guid_for("command", m_cmds[i].first) : pfc::guid_null; }
    void get_name(t_uint32 i, pfc::string_base& out) override { out = i < m_cmds.size() ? m_cmds[i].first.c_str() : ""; }
    bool get_description(t_uint32 i, pfc::string_base& out) override {
        if (i >= m_cmds.size()) return false;
        out = trf("Skin command: {0}", { m_cmds[i].second }).c_str();
        return true;
    }
    GUID get_parent() override { return g_group_skin_cmds; }
    void execute(t_uint32 i, service_ptr_t<service_base>) override {
        SkinEngine* e = engine();
        if (e && i < m_cmds.size()) e->run_actions(m_cmds[i].second);
    }
private:
    std::vector<std::pair<std::string, std::string>> m_cmds;
};
FB2K_SERVICE_FACTORY(skin_commands);

}

const update::Host& update::host() {
    static const Host h{
        "foo_ui_panels",
        g_group_panels,
        { 0xf71b883b, 0x0358, 0x453f, { 0x9c, 0x13, 0x81, 0xa2, 0x91, 0xfb, 0x70, 0x06 } },
        { 0xc5eb6dc8, 0xc96f, 0x4aa1, { 0x98, 0x98, 0xc1, 0x70, 0x9d, 0xa1, 0x32, 0x25 } },
        [](const char* english) { return tr(english); },
        [](bool warning, const std::string& m) { warning ? log::warn("update", m) : log::info("update", m); },
    };
    return h;
}

}
