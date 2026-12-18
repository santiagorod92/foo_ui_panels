#include <algorithm>
#include "skin_engine.h"
#include "diagnostics.h"
#include "script_util.h"
#include "navidrome_rating_api.h"
#include "js_panel_api.h"
#include "ui_settings.h"
#include "../panels/playlist_manager.h"
#include "../panels/popup.h"
#include "prefs_model.h"
#include "prefs_store.h"
#include "skin_paths.h"
#include "skin_templates.h"
#include "fcl_import.h"
#include "fooava_import.h"
#include "pui_import.h"
#include "fs_util.h"
#include "ui_logic.h"
#include "log.h"
#include <cstdio>
#include <cstring>

namespace pui {

class meta_set_filter : public file_info_filter {
public:
    meta_set_filter(const char* field, const char* value) : m_field(field), m_value(value) {}
    bool apply_filter(metadb_handle_ptr, t_filestats, file_info& info) override {
        if (m_value.is_empty() || m_value == "0") info.meta_remove_field(m_field);
        else info.meta_set(m_field, m_value);
        return true;
    }
private:
    pfc::string8 m_field, m_value;
};

t_size SkinEngine::selected_playlist() const {
    return m_selectedPlaylist ? playlist_manager_v5::get()->find_playlist_by_guid(*m_selectedPlaylist) : pfc_infinite;
}

t_size SkinEngine::shown_playlist() const {
    const t_size i = selected_playlist();
    return i != pfc_infinite ? i : playlist_manager::get()->get_active_playlist();
}

void SkinEngine::select_playlist(t_size index, const void* owner) {
    m_selectionOwner = owner;
    auto pm = playlist_manager_v5::get();
    std::optional<GUID> g;
    if (index < pm->get_playlist_count()) g = pm->playlist_get_guid(index);
    if (g == m_selectedPlaylist) return;
    m_selectedPlaylist = g;
    repaint_all();
}

void SkinEngine::activate_playlist(t_size index) {
    follow_active_playlist();
    playlist_manager::get()->set_active_playlist(index);
    for (auto& [name, slot] : m_panels)
        if (slot.kind == PanelKind::PlaylistManager) static_cast<PlaylistManager*>(slot.view.get())->show_activated(index);
    repaint_all();
}

void SkinEngine::activate_shown_playlist() {
    if (!m_selectedPlaylist) return;
    const t_size shown = shown_playlist();
    if (shown != pfc_infinite && shown != playlist_manager::get()->get_active_playlist()) activate_playlist(shown);
}

void SkinEngine::add_files(const std::vector<std::string>& paths, t_size at, const GUID& into) {
    if (paths.empty()) return;
    pfc::list_t<const char*> urls;
    for (auto& p : paths) urls.add_item(p.c_str());
    auto notify = process_locations_notify::create([at, into](metadb_handle_list_cref items) {
        auto pm = playlist_manager::get();
        t_size pl = into == pfc::guid_null ? pfc_infinite : playlist_manager_v5::get()->find_playlist_by_guid(into);
        if (pl == pfc_infinite) pl = pm->get_active_playlist();
        if (pl == pfc_infinite) { pl = pm->create_playlist_autoname(); pm->set_active_playlist(pl); }
        const t_size n = pm->playlist_get_item_count(pl);
        const t_size base = (at == pfc_infinite || at > n) ? n : at;
        pm->playlist_undo_backup(pl);
        pm->playlist_clear_selection(pl);
        pm->playlist_insert_items(pl, base, items, bit_array_true());
    });
    playlist_incoming_item_filter_v2::get()->process_locations_async(
        urls, playlist_incoming_item_filter_v2::op_flag_delay_ui, nullptr, nullptr,
        core_api::get_main_window(), notify);
}

void SkinEngine::show_tray_menu() {
    if (!m_main) return;
    enum { kPlayPause = 1, kStop, kPrev, kNext, kShow, kHide, kExit };
    auto pc = playback_control::get();
    auto item = [](const char* label, int id) { ui::MenuItem m; m.label = label; m.id = id; return m; };
    ui::Menu menu;
    menu.push_back(item(pc->is_playing() && !pc->is_paused() ? tr("Pause") : tr("Play"), kPlayPause));
    menu.push_back(item(tr("Stop"), kStop));
    menu.push_back(item(tr("Previous"), kPrev));
    menu.push_back(item(tr("Next"), kNext));
    menu.push_back(ui::MenuItem::sep());
    menu.push_back(item(tr("Show foobar2000"), kShow));
    menu.push_back(item(tr("Hide foobar2000"), kHide));
    menu.push_back(ui::MenuItem::sep());
    menu.push_back(item(tr("Exit"), kExit));
    switch (ui::popup_menu_at_cursor(*m_main, menu)) {
    case kPlayPause: pc->play_or_pause(); break;
    case kStop:      pc->stop(); break;
    case kPrev:      pc->previous(); break;
    case kNext:      pc->next(); break;
    case kShow:      standard_commands::main_activate(); break;
    case kHide:      standard_commands::main_hide(); break;
    case kExit:      standard_commands::main_exit(); break;
    default: break;
    }
}

struct MenuCommands { std::vector<std::string> paths; std::vector<GUID> guids; std::vector<bool> on_playlist; };
static const MenuCommands& menu_commands() {
    static MenuCommands mc;
    if (!mc.paths.empty()) return mc;
    struct Group { GUID parent; std::string name; };
    struct Less { bool operator()(const GUID& a, const GUID& b) const { return memcmp(&a, &b, sizeof a) < 0; } };
    std::map<GUID, Group, Less> groups;
    for (auto g : mainmenu_group::enumerate()) {
        Group gr{ g->get_parent(), {} };
        mainmenu_group_popup::ptr pop;
        if (g->service_query_t(pop)) { pfc::string8 n; pop->get_display_string(n); gr.name = menu_label(n); }
        groups[g->get_guid()] = gr;
    }
    auto group_path = [&](GUID id) {
        std::string path;
        for (int depth = 0; id != pfc::guid_null && depth < 16; ++depth) {
            auto it = groups.find(id);
            if (it == groups.end()) break;
            if (!it->second.name.empty()) path = it->second.name + (path.empty() ? "" : "/") + path;
            id = it->second.parent;
        }
        return path;
    };
    // File and Edit commands (paste, undo, sort, add files, save playlist...) act on the active playlist.
    auto acts_on_playlist = [&](GUID id) {
        for (int depth = 0; depth < 16; ++depth) {
            if (id == mainmenu_groups::file || id == mainmenu_groups::edit) return true;
            auto it = groups.find(id);
            if (it == groups.end()) break;
            id = it->second.parent;
        }
        return false;
    };
    for (auto p : mainmenu_commands::enumerate()) {
        const bool on_pl = acts_on_playlist(p->get_parent());
        const std::string prefix = group_path(p->get_parent());
        const t_uint32 n = p->get_command_count();
        for (t_uint32 i = 0; i < n; ++i) {
            pfc::string8 nm; p->get_name(i, nm);
            mc.paths.push_back(prefix.empty() ? menu_label(nm) : prefix + "/" + menu_label(nm));
            mc.guids.push_back(p->get_command(i));
            mc.on_playlist.push_back(on_pl);
        }
    }
    return mc;
}

static bool run_action(SkinEngine& engine, const std::string& action) {
    const MenuCommands& mc = menu_commands();
    const int i = best_menu_match(mc.paths, action);
    if (i >= 0 && mc.on_playlist[(size_t)i]) engine.activate_shown_playlist();
    if (i >= 0 && mainmenu_commands::g_execute(mc.guids[(size_t)i])) return true;
    log::console(log::Level::Warn, "action", "no command for action '" + action + "'");
    return false;
}

bool SkinEngine::run_button_action(const std::string& action) {
    const std::string a = m_st.cfg.str("action.remap." + action, action);
    auto pc = playback_control::get();
    if (a == "Previous")          { pc->previous(); return true; }
    if (a == "Next")              { pc->next(); return true; }
    if (a == "Stop")              { pc->stop(); return true; }
    if (a == "Play" || a == "Pause" || a == "play" || a == "pause") { pc->play_or_pause(); return true; }
    if (a == "Playback/Random")   { pc->start(playback_control::track_command_rand, false); return true; }
    if (a == "Playback/Now playing" || a == "View/Show now playing") {
        metadb_handle_ptr np;
        if (pc->get_now_playing(np) && np.is_valid()) {
            auto pm = playlist_manager::get();
            t_size pl = pfc_infinite, idx = pfc_infinite;
            if (!pm->get_playing_item_location(&pl, &idx)) {
                const t_size active = pm->get_active_playlist();
                auto find_in = [&](t_size p) -> bool {
                    if (p == pfc_infinite) return false;
                    const t_size cnt = pm->playlist_get_item_count(p);
                    for (t_size i = 0; i < cnt; ++i) {
                        metadb_handle_ptr h;
                        pm->playlist_get_item_handle(h, p, i);
                        if (h == np) { pl = p; idx = i; return true; }
                    }
                    return false;
                };
                if (!find_in(active)) {
                    const t_size pcnt = pm->get_playlist_count();
                    for (t_size p = 0; p < pcnt; ++p)
                        if (p != active && find_in(p)) break;
                }
            }
            if (pl != pfc_infinite && idx != pfc_infinite) {
                activate_playlist(pl);
                pm->playlist_clear_selection(pl);
                pm->playlist_set_selection_single(pl, idx, true);
                pm->playlist_set_focus_item(pl, idx);
            }
            request_scroll_to_track(np);
            repaint_all();
        }
        return true;
    }

    if (a.compare(0, 9, "PVAR:SET:") == 0) {
        std::string rest = a.substr(9);
        size_t c = rest.find(':');
        if (c != std::string::npos) {
            m_st.pvars[unquote(rest.substr(0, c))] = unquote(rest.substr(c + 1));
            save_pvars();
            repaint_all();
        }
        return true;
    }
    if (a.compare(0, 8, "JSPANEL:") == 0) {
        const std::string rest = a.substr(8);
        const size_t c = rest.find(':');
        const std::string name = unquote(rest.substr(0, c)), info = c == std::string::npos ? std::string() : unquote(rest.substr(c + 1));
        if (name.empty()) return false;
        service_enum_t<js_panel::js_panel_notify_api> e;
        service_ptr_t<js_panel::js_panel_notify_api> api;
        bool any = false;
        while (e.next(api)) {
            api->notify(name.c_str(), info.c_str());
            any = true;
        }
        return any;
    }
    if (a.compare(0, 6, "PANEL:") == 0) return panel_command(a.substr(6));
    if (a.compare(0, 12, "PVAR:TOGGLE:") == 0) {
        const std::string key = unquote(a.substr(12));
        if (!key.empty()) {
            const std::string cur = pvar_str(key);
            m_st.pvars[key] = (cur.empty() || cur == "0") ? "1" : "0";
            save_pvars();
            repaint_all();
        }
        return true;
    }
    if (a.compare(0, 11, "WINDOWSIZE:") == 0) {
        std::vector<std::string> tok; std::string rest = a.substr(11), cur;
        for (char ch : rest) { if (ch == ':') { tok.push_back(cur); cur.clear(); } else cur += ch; }
        tok.push_back(cur);
        if (tok.size() >= 2) {
            int w = atoi(unquote(tok[0]).c_str());
            int h = atoi(unquote(tok[1]).c_str());
            std::string halign = tok.size() >= 3 ? tok[2] : std::string();
            std::string valign = tok.size() >= 4 ? tok[3] : std::string();
            if (m_main && w > 0 && h > 0) m_main->resize_client(w, h, halign, valign);
        }
        return true;
    }
    if (a.compare(0, 6, "POPUP:") == 0) {
        const std::string file = unquote(a.substr(6));
        std::string sc = read_panel_script(file);
        if (sc.empty()) {
            ui::message_box(nullptr, "Panels UI",
                            trf("This skin button opens a window whose script is missing:\n{0}", { panels_dir() + "/" + file + ".txt" }));
            return true;
        }
        m_popupFile = file;
        if (!sc.empty() && m_main) {
            if (!m_popup) m_popup = std::make_unique<PopupView>(this);
            m_popup->set_script(sc.c_str());
            if (m_popupHost) {
                m_popupHost->invalidate();
                m_popupHost->focus();
            } else {
                std::vector<int> sz = m_st.cfg.nums("popup.size." + file);
                if (sz.size() != 2) sz = m_st.cfg.nums("popup.size");
                if (sz.size() != 2 || sz[0] <= 0 || sz[1] <= 0) sz = { 400, 500 };
                std::string title = file;
                if (title.size() > 4 && pfc::stricmp_ascii(title.c_str() + title.size() - 4, ".ava") == 0)
                    title.resize(title.size() - 4);
                for (auto& c : title) if (c == '_') c = ' ';
                m_popupHost = ui::create_popup_window(*m_main, m_popup.get(), sz[0], sz[1], title,
                                                      [this] { m_popupHost.reset(); });
            }
            complete_onboarding();
        }
        return true;
    }
    if (a.compare(0, 6, "ONTOP:") == 0) {
        const std::string v = a.substr(6);
        set_always_on_top(v == "ON" ? true : v == "OFF" ? false : !always_on_top());
        apply_view_settings();
        return true;
    }
    if (a.compare(0, 5, "ZOOM:") == 0) {
        const std::string v = a.substr(5);
        step_zoom(v == "IN" ? +1 : v == "OUT" ? -1 : 0);
        return true;
    }
    if (a.compare(0, 12, "WINDOWSTYLE:") == 0) {
        if (m_main && a.find("hidetitlebar", 12) != std::string::npos) m_main->set_titlebar_visible(false);
        else if (m_main && a.find("showtitlebar", 12) != std::string::npos) m_main->set_titlebar_visible(true);
        return true;
    }
    if (a == "MINIMODE:TOGGLE") { toggle_mini_mode(); return true; }
    if (a == "PREFERENCES") { show_preferences_page(); return true; }
    if (a.compare(0, 4, "URL:") == 0) { ui::open_url(unquote(a.substr(4))); return true; }
    if (a == "SKIN:CHOOSE_FOLDER") {
        if (!m_main) return true;
        PrefsModel prefs(prefs_backend());
        prefs.load();
        const std::string dir = ui::choose_folder(*m_main, tr(prefs_text::kChooseFolder),
                                                  folder_picker_start(prefs.pending().root, layout_skins_dir()));
        if (dir.empty()) return true;
        prefs.choose_skin_folder(dir);
        apply_skin_choice(prefs);
        const std::string problem = prefs.chosen_folder_problem(dir);
        if (!problem.empty()) {
            ui::message_box(nullptr, "Panels UI", problem);
            if (prefs.main_choices().size() > 1) show_preferences_page();
        }
        return true;
    }
    if (a == "WIZARD:OPEN") { show_layout_wizard(); return true; }
    if (a == "WIZARD:CLOSE") { close_layout_wizard(); return true; }
    if (a.compare(0, 14, "SKIN:TEMPLATE:") == 0) {
        const SkinTemplate* t = find_skin_template(a.substr(14));
        const std::string parent = layout_skins_dir();
        if (!t || parent.empty()) return true;
        if (t->needs_js_panel && !js_panel_installed()) {
            ui::message_box(nullptr, "Panels UI", tr("This layout needs JS Panel (foo_js_panel). Install it and try again."));
            return true;
        }
        std::string err;
        const std::string dir = install_skin_template(*t, parent, &err);
        if (dir.empty()) { ui::message_box(nullptr, "Panels UI", err); return true; }
        PrefsModel prefs(prefs_backend());
        prefs.load();
        prefs.choose_skin_folder(dir);
        apply_skin_choice(prefs);
        return true;
    }
    if (a == "SKIN:IMPORT_FCL" || a.compare(0, 16, "SKIN:IMPORT_FCL:") == 0) {
        if (!m_main) return true;
        const std::string file = a.size() > 16 ? unquote(a.substr(16)) : ui::choose_file(*m_main, tr("Choose a Columns UI layout (.fcl)"), "fcl");
        if (file.empty()) return true;
        std::string err;
        const auto presets = parse_fcl(read_file(file), &err);
        const ImportedSkin skin = presets.empty() ? ImportedSkin{} : convert_fcl(presets, "", false, &err);
        if (!err.empty()) {
            ui::message_box(nullptr, "Panels UI", trf("Couldn't read the layout: {0}", { err }));
            return true;
        }
        if (skin.js_panels && !js_panel_installed()) {
            ui::message_box(nullptr, "Panels UI", tr("This layout needs JS Panel (foo_js_panel). Install it and try again."));
            return true;
        }
        pfc::string8 profile;
        try { filesystem::g_get_native_path(core_api::get_profile_path(), profile); } catch (...) {}
        const std::string root = fcl_theme_root(file, profile.get_ptr());
        if (!root.empty() && !copy_theme_folders(root, profile.get_ptr(), &err)) {
            ui::message_box(nullptr, "Panels UI", trf("Couldn't copy the theme's files into the profile folder: {0}", { err }));
            return true;
        }
        const std::string dir = install_skin_files(fcl_skin_name(file), skin.main, skin.ini, skin.files, layout_skins_dir(), &err);
        if (dir.empty()) { ui::message_box(nullptr, "Panels UI", err); return true; }
        log::info("skin", "imported " + file + " (preset \"" + skin.preset + "\", " + std::to_string(skin.js_panels) + " JS panels" +
                              (root.empty() ? std::string() : ", theme files copied from " + root) + ") into " + dir);
        PrefsModel prefs(prefs_backend());
        prefs.load();
        prefs.choose_skin_folder(dir);
        apply_skin_choice(prefs);
        if (!skin.hosted_by_name.empty()) {
            std::string names;
            for (const auto& n : skin.hosted_by_name) names += (names.empty() ? "" : ", ") + n;
            ui::message_box(nullptr, "Panels UI", trf("These panels have no Panels UI equivalent and are hosted by name: {0}", { names }));
        }
        return true;
    }
    if (a == "SKIN:IMPORT_FOOAVA" || a.compare(0, 19, "SKIN:IMPORT_FOOAVA:") == 0) {
        if (!m_main) return true;
        const std::string src = a.size() > 19 ? unquote(a.substr(19)) : ui::choose_file(*m_main, tr("Choose the fooAvA 1.05 installer (.exe)"), "exe");
        if (src.empty()) return true;
        std::string err;
        FooavaFiles files;
        std::error_code ec;
        if (std::filesystem::is_directory(fs_path(src), ec)) files = read_fooava_folder(src);
        else unpack_fooava_installer(read_file(src), files, &err);
        const FooavaSkin skin = err.empty() ? convert_fooava(files, &err) : FooavaSkin{};
        if (!err.empty()) {
            ui::message_box(nullptr, "Panels UI", trf("Couldn't import fooAvA: {0}", { err }));
            return true;
        }
        const std::string dir = install_skin_files("fooAvA", skin.main, skin.ini, skin.files, layout_skins_dir(), &err);
        if (dir.empty()) { ui::message_box(nullptr, "Panels UI", err); return true; }
        log::info("skin", "imported fooAvA from " + src + " (" + std::to_string(skin.images) + " images, " + std::to_string(skin.panels) +
                              " panel scripts, " + std::to_string(skin.popups) + " popups) into " + dir);
        PrefsModel prefs(prefs_backend());
        prefs.load();
        prefs.choose_skin_folder(dir);
        apply_skin_choice(prefs);
        return true;
    }
    if (a == "SKIN:IMPORT_PUI" || a.compare(0, 16, "SKIN:IMPORT_PUI:") == 0) {
        if (!m_main) return true;
        const std::string src = a.size() > 16 ? unquote(a.substr(16)) : ui::choose_file(*m_main, tr("Choose a Panels UI configuration (.pui)"), "pui");
        if (src.empty()) return true;
        const std::filesystem::path p = fs_path(src);
        std::string err;
        const PuiSkin skin = convert_pui(read_fooava_folder(fs_utf8(p.parent_path())), fs_utf8(p.filename()), &err);
        if (!err.empty()) {
            ui::message_box(nullptr, "Panels UI", trf("Couldn't import the configuration: {0}", { err }));
            return true;
        }
        const std::string dir = install_skin_files(fs_utf8(p.stem()), skin.main, skin.ini, skin.files, layout_skins_dir(), &err);
        if (dir.empty()) { ui::message_box(nullptr, "Panels UI", err); return true; }
        log::info("skin", "imported " + src + " (" + std::to_string(skin.assets) + " files, " + std::to_string(skin.panels) +
                              " panel scripts, " + std::to_string(skin.popups) + " popups) into " + dir);
        PrefsModel prefs(prefs_backend());
        prefs.load();
        prefs.choose_skin_folder(dir);
        apply_skin_choice(prefs);
        return true;
    }
    if (a == "MENU") {
        if (m_main) m_main->show_main_menu();
        return true;
    }
    if (a == "Previous playlist" || a == "Next playlist") {
        auto pm = playlist_manager::get();
        const t_size n = pm->get_playlist_count();
        if (n) {
            t_size cur = pm->get_active_playlist();
            if (cur == pfc_infinite) cur = 0;
            else cur = (a == "Next playlist") ? (cur + 1) % n : (cur + n - 1) % n;
            activate_playlist(cur);
        }
        repaint_all();
        return true;
    }
    if (a == "PLAYLISTS-MENU") {
        auto pm = playlist_manager::get();
        const t_size n = pm->get_playlist_count(), active = pm->get_active_playlist();
        ui::Menu m;
        for (t_size i = 0; i < n; ++i) {
            pfc::string8 nm; pm->playlist_get_name(i, nm);
            ui::MenuItem it; it.label = nm.get_ptr(); it.id = (int)(i + 1); it.checked = (i == active);
            m.push_back(it);
        }
        int cmd = m_main ? ui::popup_menu_at_cursor(*m_main, m) : 0;
        if (cmd > 0 && (t_size)cmd <= n) activate_playlist((t_size)cmd - 1);
        repaint_all();
        return true;
    }
    if (a == "MENUBAR:toggle") {
        int cur = m_st.pvars.count("menubar") ? atoi(m_st.pvars["menubar"].c_str()) : 1;
        int nv = cur ? 0 : 1; m_st.pvars["menubar"] = std::to_string(nv); save_pvars();
        if (m_main) m_main->set_menubar_visible(nv != 0);
        repaint_all();
        return true;
    }
    {
        auto pm = playlist_manager::get();
        const t_size n = pm->playback_order_get_count();
        for (t_size i = 0; i < n; ++i)
            if (stricmp_utf8(pm->playback_order_get_name(i), a.c_str()) == 0) {
                pm->playback_order_set_active(i); repaint_all(); return true;
            }
    }
    if (a.compare(0, 8, "TAG:SET:") == 0) {
        std::string rest = a.substr(8); size_t c = rest.find(':');
        if (c != std::string::npos) {
            std::string field = rest.substr(0, c), value = rest.substr(c + 1);
            metadb_handle_ptr track; playback_control::get()->get_now_playing(track);
            if (track.is_valid()) {
                if (field == "rating") {
                    set_rating(track, atoi(value.c_str()));
                } else {
                    metadb_handle_list list; list.add_item(track);
                    service_ptr_t<file_info_filter> f =
                        new service_impl_t<meta_set_filter>(field.c_str(), value.c_str());
                    metadb_io_v2::get()->update_info_async(
                        list, f, core_api::get_main_window(), 0, nullptr);
                }
            }
        }
        repaint_all();
        return true;
    }
    return run_action(*this, a);
}

bool SkinEngine::handle_click(int x, int y) {
    if (m_problemMarker.contains(x, y)) { open_main_script_editor(); return true; }
    std::vector<std::string> actions;
    for (const auto& b : m_st.buttons) if (button_hit(b, x, y)) actions.push_back(b.action);
    for (const auto& a : actions) run_actions(a);
    return !actions.empty();
}

bool SkinEngine::update_hover(int x, int y) {
    int before = -1, after = -1;
    for (size_t i = 0; i < m_st.buttons.size(); ++i) {
        if (button_hit(m_st.buttons[i], m_hoverX, m_hoverY)) before = (int)i;
        if (button_hit(m_st.buttons[i], x, y)) after = (int)i;
    }
    m_hoverX = x; m_hoverY = y;
    if (m_main) m_main->set_tooltip(m_problemMarker.contains(x, y) ? problem_tooltip(main_script_label())
                                                                 : tooltip_at(m_st.buttons, x, y));
    return before != after;
}

bool SkinEngine::over_button(int x, int y) const {
    return m_problemMarker.contains(x, y) || button_at(m_st.buttons, x, y) != nullptr;
}

bool SkinEngine::press(int x, int y) {
    if (!button_at(m_st.buttons, x, y)) return false;
    m_pressX = m_hoverX = x; m_pressY = m_hoverY = y;
    return true;
}

bool SkinEngine::release_press() {
    if (m_pressX < 0) return false;
    m_pressX = m_pressY = -1;
    return true;
}

void SkinEngine::draw_button_feedback(gfx::Canvas& cv) const {
    if (!m_st.cfg.num("button.feedback", 1)) return;
    const bool pressed = m_pressX >= 0;
    const Button* b = button_at(m_st.buttons, pressed ? m_pressX : m_hoverX, pressed ? m_pressY : m_hoverY);
    if (!b || !b->feedback) return;
    if (pressed && !button_hit(*b, m_hoverX, m_hoverY)) return;
    cv.fill_rect_alpha(gfx::Rect{ b->x, b->y, b->w, b->h },
                       pressed ? gfx::Color(0, 0, 0) : gfx::Color(255, 255, 255), pressed ? 70 : 36);
}

void SkinEngine::set_rating(const metadb_handle_ptr& track, int stars) {
    if (track.is_empty()) return;
    if (stars < 0) stars = 0; if (stars > 5) stars = 5;

    service_enum_t<navidrome::navidrome_rating_api> e;
    service_ptr_t<navidrome::navidrome_rating_api> api;
    while (e.next(api)) {
        if (api->is_navidrome_track(track)) {
            log::info("rating", "navidrome track rated " + std::to_string(stars));
            api->set_rating_async(track, stars);
            return;
        }
    }

    log::info("rating", std::string("RATING tag set to ") + std::to_string(stars) + " on " + track->get_path());
    char v[8] = ""; if (stars > 0) sprintf(v, "%d", stars);
    metadb_handle_list list; list.add_item(track);
    service_ptr_t<file_info_filter> f = new service_impl_t<meta_set_filter>("RATING", v);
    metadb_io_v2::get()->update_info_async(list, f, core_api::get_main_window(), 0, nullptr);
}

void SkinEngine::apply_skin_choice(PrefsModel& prefs) {
    const bool wasWizard = m_wizard;
    const std::string before = m_st.base;
    m_wizard = false;
    prefs.apply();
    if (wasWizard && m_st.base == before) reload_skin();
}

}
