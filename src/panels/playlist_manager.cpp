#include "playlist_manager.h"
#include "../core/skin_engine.h"
#include "../core/list_logic.h"
#include "../core/log.h"
#include <algorithm>

namespace pui {

static const int kPad = 8;
enum { kTimerRefresh = 1, kTimerEnd = 2 };
enum {
    kCmdRename = 1, kCmdRemove, kCmdNewPlaylist, kCmdNewAutoplaylist, kCmdSaveAll, kCmdSave, kCmdLoad,
    kCmdEditAutoplaylist, kCmdRestoreBase = 1000
};

struct PlaylistManager::Events : playlist_callback_impl_base {
    explicit Events(PlaylistManager* v)
        : playlist_callback_impl_base(flag_on_items_added | flag_on_items_removed | flag_on_items_modified |
                                      flag_on_items_replaced | flag_on_playlist_activate | flag_on_playlist_created |
                                      flag_on_playlists_reorder | flag_on_playlists_removed | flag_on_playlist_renamed |
                                      flag_on_playlist_locked),
          m_v(v) {}
    void on_items_added(t_size, t_size, metadb_handle_list_cref, const bit_array&) override { m_v->schedule_refresh(); }
    void on_items_removed(t_size, const bit_array&, t_size, t_size) override { m_v->schedule_refresh(); }
    void on_items_modified(t_size, const bit_array&) override { m_v->schedule_refresh(); }
    void on_items_replaced(t_size, const bit_array&, const pfc::list_base_const_t<t_on_items_replaced_entry>&) override { m_v->schedule_refresh(); }
    void on_playlist_activate(t_size, t_size p_new) override {
        if (p_new != pfc_infinite) m_v->m_sel = (int)p_new;
        m_v->schedule_refresh();
    }
    void on_playlist_created(t_size, const char*, t_size) override { m_v->schedule_refresh(); }
    void on_playlists_reorder(const t_size*, t_size) override { m_v->schedule_refresh(); }
    void on_playlists_removed(const bit_array&, t_size, t_size) override { m_v->schedule_refresh(); }
    void on_playlist_renamed(t_size, const char*, t_size) override { m_v->schedule_refresh(); }
    void on_playlist_locked(t_size, bool) override { m_v->schedule_refresh(); }
    PlaylistManager* m_v;
};

PlaylistManager::PlaylistManager(SkinEngine* engine, std::string name) : m_engine(engine), m_name(std::move(name)) {}

gfx::FontSpec PlaylistManager::font(bool bold) const {
    gfx::FontSpec f{ "Segoe UI", 13, false };
    ConfigFont cf;
    if (m_engine && m_engine->panel_ui_font(m_name, 2, cf)) {
        f.face = cf.face;
        if (cf.px > 0) { f.size = (float)cf.px; f.points = false; }
        f.italic = (cf.style & 2) != 0;
        f.underline = (cf.style & 4) != 0;
    }
    f.bold = bold;
    return f;
}

PlaylistManager::~PlaylistManager() = default;

gfx::Color PlaylistManager::col(const char* role, gfx::Color def) const {
    return m_engine ? m_engine->color("playlist_manager", role, def) : def;
}

void PlaylistManager::on_attached() {
    m_events = std::make_unique<Events>(this);
    const t_size active = playlist_manager::get()->get_active_playlist();
    m_sel = active == pfc_infinite ? -1 : (int)active;
    refresh();
}

void PlaylistManager::on_destroy() {
    m_events.reset();
    m_edit.reset();
    m_editIndex = -1;
    if (host()) { host()->kill_timer(kTimerRefresh); host()->kill_timer(kTimerEnd); }
}

void PlaylistManager::on_visibility(bool shown) {
    if (shown) refresh();
}

void PlaylistManager::on_resize(int, int) {
    clamp_scroll();
    if (m_edit && m_editIndex >= 0) {
        gfx::Rect r = row_rect(m_editIndex);
        m_edit->set_bounds(gfx::Rect{ r.x + 2, r.y + 1, std::max(10, r.w - 4), std::max(10, r.h - 2) });
    }
    invalidate();
}

void PlaylistManager::schedule_refresh() {
    if (m_refreshQueued || !host()) return;
    m_refreshQueued = true;
    host()->set_timer(kTimerRefresh, 120);
}

void PlaylistManager::on_timer(int id) {
    if (id == kTimerRefresh) {
        host()->kill_timer(kTimerRefresh);
        m_refreshQueued = false;
        refresh();
    } else if (id == kTimerEnd) {
        host()->kill_timer(kTimerEnd);
        const EditEnd how = m_pendingEnd;
        m_pendingEnd = EditEnd::None;
        finish_edit(how);
    }
}

void PlaylistManager::refresh() {
    auto pm = playlist_manager::get();
    auto ap = autoplaylist_manager::get();
    const t_size n = pm->get_playlist_count();
    m_rows.clear();
    m_rows.reserve(n);
    for (t_size i = 0; i < n; ++i) {
        Row r;
        pfc::string8 nm; pm->playlist_get_name(i, nm);
        r.name = nm.c_str();
        r.items = pm->playlist_get_item_count(i);
        metadb_handle_list all; pm->playlist_get_all_items(i, all);
        r.seconds = all.calc_total_duration();
        r.autoplaylist = ap->is_client_present(i);
        if (pm->playlist_lock_is_present(i)) {
            const t_uint32 mask = pm->playlist_lock_get_filter_mask(i);
            r.rename_locked = (mask & playlist_lock::filter_rename) != 0;
            r.remove_locked = (mask & playlist_lock::filter_remove_playlist) != 0;
        }
        m_rows.push_back(std::move(r));
    }
    if (m_sel >= (int)m_rows.size()) m_sel = (int)m_rows.size() - 1;
    if (m_editIndex >= (int)m_rows.size()) { m_edit.reset(); m_editIndex = -1; }
    clamp_scroll();
    invalidate();
}

gfx::Rect PlaylistManager::row_rect(int index) const {
    const ManagerLayout l = manager_layout(host() ? host()->bounds().w : 0);
    return gfx::Rect{ 0, l.list_top() + index * l.row_h - m_scroll, host() ? host()->bounds().w : 0, l.row_h };
}

int PlaylistManager::row_at(int y) const {
    const ManagerLayout l = manager_layout(0);
    const int h = host() ? host()->bounds().h : 0;
    if (y < l.list_top() || y >= l.list_top() + l.list_h(h)) return -1;
    return fixed_row_at(y - l.list_top(), m_scroll, l.row_h, (int)m_rows.size());
}

void PlaylistManager::clamp_scroll() {
    const ManagerLayout l = manager_layout(0);
    const int h = host() ? host()->bounds().h : 0;
    m_scroll = pui::clamp_scroll(m_scroll, (int)m_rows.size() * l.row_h, l.list_h(h));
}

void PlaylistManager::paint(gfx::Canvas& cv) {
    const int W = cv.width(), H = cv.height();
    const ManagerLayout l = manager_layout(W);
    const gfx::Color bg = col("background", gfx::Color(20, 21, 26));
    const gfx::Color text = col("text", gfx::Color(228, 231, 240));
    const gfx::Color dim = col("text_secondary", gfx::Color(140, 146, 160));
    const gfx::Color lines = col("lines", gfx::Color(60, 64, 78));
    const gfx::Color headerBg = col("header", gfx::Color(28, 30, 37));
    gfx::Color accent(0, 120, 215);
    if (m_engine) m_engine->theme_color(accent);
    accent = col("selection", accent);

    cv.fill_rect(gfx::Rect{ 0, 0, W, H }, bg);

    cv.push_clip(gfx::Rect{ 0, l.list_top(), W, l.list_h(H) });
    cv.set_font(font(false));
    const t_size active = playlist_manager::get()->get_active_playlist();
    const int first = std::max(0, m_scroll / l.row_h);
    for (int i = first; i < (int)m_rows.size(); ++i) {
        const gfx::Rect rr = row_rect(i);
        if (rr.y > H) break;
        const Row& row = m_rows[(size_t)i];
        if (i == m_sel) cv.fill_rect_alpha(rr, accent, 150);
        const bool isActive = (t_size)i == active;
        cv.set_font(font(isActive));
        cv.draw_text(row.name, gfx::Rect{ l.name_x + kPad, rr.y, l.name_w - kPad - 4, rr.h },
                     gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis, text);
        cv.draw_text(std::to_string(row.items), gfx::Rect{ l.items_x + 4, rr.y, l.items_w - 4, rr.h },
                     gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis, text);
        cv.draw_text(format_playlist_duration(row.seconds), gfx::Rect{ l.dur_x + 4, rr.y, l.dur_w - 4, rr.h },
                     gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis, text);
    }
    cv.pop_clip();

    cv.fill_rect(gfx::Rect{ 0, 0, W, l.header_h }, headerBg);
    cv.set_font(font(false));
    cv.draw_text(tr("Name"), gfx::Rect{ l.name_x + kPad, 0, l.name_w - kPad, l.header_h }, gfx::kSingleLine | gfx::kVCenter, text);
    cv.draw_text(tr("Items"), gfx::Rect{ l.items_x + 4, 0, l.items_w - 4, l.header_h }, gfx::kSingleLine | gfx::kVCenter, text);
    cv.draw_text(tr("Duration"), gfx::Rect{ l.dur_x + 4, 0, l.dur_w - 4, l.header_h }, gfx::kSingleLine | gfx::kVCenter, text);
    cv.line(0, l.header_h - 1, W, l.header_h - 1, lines);
    cv.line(l.items_x, 3, l.items_x, l.header_h - 4, lines);
    cv.line(l.dur_x, 3, l.dur_x, l.header_h - 4, lines);

    const ScrollThumb th = scroll_thumb(m_scroll, (int)m_rows.size() * l.row_h, l.list_h(H));
    if (th.visible) cv.fill_rect_alpha(gfx::Rect{ W - 5, l.list_top() + th.y, 4, th.h }, lines, 220);

    const int top = l.toolbar_top(H);
    cv.fill_rect(gfx::Rect{ 0, top, W, l.toolbar_h }, headerBg);
    cv.line(0, top, W, top, lines);
    const ToolbarButtons t = manager_toolbar(W, H, l);
    const gfx::Color groupBg = col("button", gfx::Color(52, 55, 66));
    const gfx::Color hoverBg = col("button_hover", gfx::Color(74, 78, 92));
    cv.fill_round_rect(gfx::Rect{ t.group_x, t.y, t.group_w, t.h }, 8, 8, groupBg);
    const ManagerMenuEnabled en = manager_menu_enabled(menu_state());
    auto cell = [&](int x, int which) {
        if (m_hover == which) cv.fill_rect(gfx::Rect{ x, t.y + 1, t.w, t.h - 2 }, hoverBg);
    };
    cell(t.plus_x, 1); cell(t.minus_x, 2); cell(t.more_x, 3);
    cv.line(t.minus_x - 1, t.y + 4, t.minus_x - 1, t.y + t.h - 5, lines);
    cv.line(t.more_x - 1, t.y + 4, t.more_x - 1, t.y + t.h - 5, lines);
    const int cy = t.y + t.h / 2;
    {
        const int cx = t.plus_x + t.w / 2;
        cv.line(cx - 6, cy, cx + 6, cy, text);
        cv.line(cx, cy - 6, cx, cy + 6, text);
    }
    {
        const int cx = t.minus_x + t.w / 2;
        const gfx::Color c = en.remove ? text : dim;
        cv.line(cx - 6, cy, cx + 6, cy, c);
    }
    {
        const int cx = t.more_x + t.w / 2;
        cv.frame_rect(gfx::Rect{ cx - 8, cy - 8, 17, 17 }, text);
        for (int k = -1; k <= 1; ++k) cv.fill_rect(gfx::Rect{ cx + k * 5 - 1, cy - 1, 3, 3 }, text);
    }
}

void PlaylistManager::on_wheel(int, int, float notches) {
    const ManagerLayout l = manager_layout(0);
    m_scroll -= (int)(notches * l.row_h * 3);
    clamp_scroll();
    invalidate();
}

void PlaylistManager::on_mouse_move(int x, int y, unsigned, bool) {
    const ManagerLayout l = manager_layout(host()->bounds().w);
    const ToolbarButtons t = manager_toolbar(host()->bounds().w, host()->bounds().h, l);
    const ToolbarHit hit = toolbar_hit(t, x, y);
    const int h = hit == ToolbarHit::Plus ? 1 : hit == ToolbarHit::Minus ? 2 : hit == ToolbarHit::More ? 3 : 0;
    if (h != m_hover) { m_hover = h; invalidate(); }
}

void PlaylistManager::on_mouse_leave() {
    if (m_hover) { m_hover = 0; invalidate(); }
}

void PlaylistManager::select(int index, bool activate) {
    if (m_rows.empty()) return;
    index = std::max(0, std::min((int)m_rows.size() - 1, index));
    m_sel = index;
    const ManagerLayout l = manager_layout(0);
    const int h = host()->bounds().h;
    m_scroll = scroll_into_view(m_scroll, index * l.row_h, (index + 1) * l.row_h, l.list_h(h));
    clamp_scroll();
    if (activate) playlist_manager::get()->set_active_playlist((t_size)index);
    invalidate();
}

void PlaylistManager::on_mouse_down(const ui::MouseEvent& e) {
    host()->focus();
    if (m_editIndex >= 0) finish_edit(EditEnd::Commit);
    const ManagerLayout l = manager_layout(host()->bounds().w);
    const ToolbarButtons t = manager_toolbar(host()->bounds().w, host()->bounds().h, l);
    if (e.button == ui::MouseButton::Left) {
        switch (toolbar_hit(t, e.x, e.y)) {
        case ToolbarHit::Plus: plus_menu(t.plus_x, t.y); return;
        case ToolbarHit::Minus: remove_selected(); return;
        case ToolbarHit::More: more_menu(t.more_x, t.y); return;
        case ToolbarHit::None: break;
        }
    }
    const int row = row_at(e.y);
    if (e.button == ui::MouseButton::Right) {
        if (row >= 0) select(row, true);
        more_menu(e.x, e.y);
        return;
    }
    if (e.button != ui::MouseButton::Left) return;
    if (row < 0) return;
    select(row, true);
    if (e.double_click) play_selected();
}

bool PlaylistManager::on_key_down(int key, unsigned) {
    if (m_editIndex >= 0) return false;
    if (key == ui::kKeyF5) { refresh(); return true; }
    const ManagerLayout l = manager_layout(0);
    const int page = std::max(1, l.list_h(host()->bounds().h) / l.row_h - 1);
    const int to = list_nav(key, m_sel, (int)m_rows.size(), page);
    if (to >= 0) { select(to, true); return true; }
    switch (key) {
    case ui::kKeyEnter: play_selected(); return true;
    case ui::kKeyF2: begin_rename(m_sel); return true;
    case ui::kKeyDelete:
    case ui::kKeyBackspace: remove_selected(); return true;
    }
    return false;
}

void PlaylistManager::play_selected() {
    if (m_sel < 0 || m_sel >= (int)m_rows.size()) return;
    auto pm = playlist_manager::get();
    pm->set_active_playlist((t_size)m_sel);
    if (pm->playlist_get_item_count((t_size)m_sel) > 0) pm->playlist_execute_default_action((t_size)m_sel, 0);
}

static std::string unique_name(const std::string& base) {
    auto pm = playlist_manager::get();
    if (pm->find_playlist(base.c_str(), pfc_infinite) == pfc_infinite) return base;
    for (int n = 2;; ++n) {
        const std::string cand = base + " (" + std::to_string(n) + ")";
        if (pm->find_playlist(cand.c_str(), pfc_infinite) == pfc_infinite) return cand;
    }
}

void PlaylistManager::new_playlist() {
    auto pm = playlist_manager::get();
    const t_size idx = pm->create_playlist_autoname(pfc_infinite);
    if (idx == pfc_infinite) return;
    pm->set_active_playlist(idx);
    refresh();
    select((int)idx, false);
    begin_rename((int)idx);
}

void PlaylistManager::new_autoplaylist() {
    auto pm = playlist_manager::get();
    const std::string name = unique_name(tr("New Autoplaylist"));
    const t_size idx = pm->create_playlist(name.c_str(), name.size(), pfc_infinite);
    if (idx == pfc_infinite) return;
    try {
        autoplaylist_manager::get()->add_client_simple("ALL", "", idx, 0);
    } catch (const std::exception& ex) {
        log::warn("playlist_manager", std::string("autoplaylist setup failed: ") + ex.what());
        pm->remove_playlist(idx);
        ui::message_box(host(), tr("Playlists"), tr("Could not create the autoplaylist."));
        return;
    }
    pm->set_active_playlist(idx);
    refresh();
    select((int)idx, false);
    edit_autoplaylist((int)idx);
}

void PlaylistManager::edit_autoplaylist(int index) {
    if (index < 0 || index >= (int)m_rows.size() || !m_rows[(size_t)index].autoplaylist) return;
    try {
        autoplaylist_client_ptr c = autoplaylist_manager::get()->query_client((t_size)index);
        autoplaylist_client_v2::ptr v2;
        if (c->service_query_t(v2) && !v2->show_ui_available()) return;
        c->show_ui((t_size)index);
    } catch (const std::exception& ex) {
        log::warn("playlist_manager", std::string("autoplaylist editor failed: ") + ex.what());
    }
}

void PlaylistManager::remove_selected() {
    if (m_sel < 0 || m_sel >= (int)m_rows.size() || m_rows[(size_t)m_sel].remove_locked) return;
    playlist_manager::get()->remove_playlist_user((size_t)m_sel);
    refresh();
}

void PlaylistManager::begin_rename(int index) {
    if (index < 0 || index >= (int)m_rows.size() || m_rows[(size_t)index].rename_locked) return;
    if (m_editIndex >= 0) finish_edit(EditEnd::Commit);
    select(index, false);
    ui::TextFieldStyle st;
    st.text = col("text", gfx::Color(228, 231, 240));
    st.background = col("edit_background", gfx::Color(36, 38, 46));
    st.font = font(false);
    m_edit = ui::create_text_field(*host(), this, st);
    if (!m_edit) return;
    m_editIndex = index;
    const gfx::Rect r = row_rect(index);
    m_edit->set_bounds(gfx::Rect{ r.x + 2, r.y + 1, std::max(10, r.w - 4), std::max(10, r.h - 2) });
    m_edit->set_text(m_rows[(size_t)index].name);
    m_edit->focus();
}

void PlaylistManager::end_edit_later(EditEnd how) {
    m_pendingEnd = how;
    host()->set_timer(kTimerEnd, 1);
}

void PlaylistManager::finish_edit(EditEnd how) {
    if (m_editIndex < 0) return;
    const int idx = m_editIndex;
    std::string name = m_edit ? m_edit->text() : std::string();
    m_edit.reset();
    m_editIndex = -1;
    if (how == EditEnd::Commit && idx < (int)m_rows.size()) {
        const size_t b = name.find_first_not_of(" \t"), e = name.find_last_not_of(" \t");
        name = b == std::string::npos ? std::string() : name.substr(b, e - b + 1);
        if (!name.empty() && name != m_rows[(size_t)idx].name)
            playlist_manager::get()->playlist_rename((t_size)idx, name.c_str(), name.size());
    }
    refresh();
    host()->focus();
}

ManagerMenuState PlaylistManager::menu_state() const {
    ManagerMenuState s;
    s.has_selection = m_sel >= 0 && m_sel < (int)m_rows.size();
    if (s.has_selection) {
        const Row& r = m_rows[(size_t)m_sel];
        s.rename_locked = r.rename_locked;
        s.remove_locked = r.remove_locked;
        s.selection_is_autoplaylist = r.autoplaylist;
    }
    auto v3 = playlist_manager_v3::get();
    s.recycler_count = (int)v3->recycler_get_count();
    return s;
}

ui::Menu PlaylistManager::build_menu() const {
    const ManagerMenuState st = menu_state();
    const ManagerMenuEnabled en = manager_menu_enabled(st);
    auto mi = [](const std::string& label, int id, bool enabled = true) {
        ui::MenuItem m; m.label = label; m.id = id; m.enabled = enabled; return m;
    };
    ui::Menu menu;
    menu.push_back(mi(tr("Rename"), kCmdRename, en.rename));
    menu.push_back(mi(tr("Remove"), kCmdRemove, en.remove));
    if (st.selection_is_autoplaylist) menu.push_back(mi(tr("Edit Autoplaylist..."), kCmdEditAutoplaylist, en.edit_autoplaylist));
    menu.push_back(ui::MenuItem::sep());
    menu.push_back(mi(tr("New Playlist"), kCmdNewPlaylist));
    menu.push_back(mi(tr("New Autoplaylist..."), kCmdNewAutoplaylist));
    menu.push_back(ui::MenuItem::sep());
    ui::MenuItem restore = mi(tr("Restore"), 0, en.restore);
    auto v3 = playlist_manager_v3::get();
    for (t_size i = 0, n = v3->recycler_get_count(); i < n; ++i) {
        pfc::string8 nm; v3->recycler_get_name(i, nm);
        restore.children.push_back(mi(nm.c_str(), kCmdRestoreBase + (int)i));
    }
    menu.push_back(restore);
    menu.push_back(ui::MenuItem::sep());
    menu.push_back(mi(tr("Save All..."), kCmdSaveAll));
    menu.push_back(mi(tr("Save..."), kCmdSave, en.save));
    menu.push_back(mi(tr("Load..."), kCmdLoad));
    return menu;
}

void PlaylistManager::plus_menu(int x, int y) {
    ui::Menu menu;
    ui::MenuItem a; a.label = tr("New Playlist"); a.id = kCmdNewPlaylist;
    ui::MenuItem b; b.label = tr("New Autoplaylist..."); b.id = kCmdNewAutoplaylist;
    menu.push_back(a);
    menu.push_back(b);
    run_command(ui::popup_menu(host(), x, y, menu));
}

void PlaylistManager::more_menu(int x, int y) {
    run_command(ui::popup_menu(host(), x, y, build_menu()));
}

void PlaylistManager::save_selected() {
    if (m_sel < 0 || m_sel >= (int)m_rows.size()) return;
    playlist_manager::get()->set_active_playlist((t_size)m_sel);
    if (!standard_commands::main_save_playlist()) log::warn("playlist_manager", "Save command unavailable");
}

void PlaylistManager::run_command(int id) {
    if (id <= 0) return;
    if (id >= kCmdRestoreBase) {
        playlist_manager_v3::get()->recycler_restore((t_size)(id - kCmdRestoreBase));
        refresh();
        return;
    }
    switch (id) {
    case kCmdRename: begin_rename(m_sel); break;
    case kCmdRemove: remove_selected(); break;
    case kCmdEditAutoplaylist: edit_autoplaylist(m_sel); break;
    case kCmdNewPlaylist: new_playlist(); break;
    case kCmdNewAutoplaylist: new_autoplaylist(); break;
    case kCmdSaveAll:
        if (!standard_commands::main_save_all_playlists()) log::warn("playlist_manager", "Save All command unavailable");
        break;
    case kCmdSave: save_selected(); break;
    case kCmdLoad:
        if (!standard_commands::main_load_playlist()) log::warn("playlist_manager", "Load command unavailable");
        break;
    }
}

}
