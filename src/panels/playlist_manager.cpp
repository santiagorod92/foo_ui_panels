#include "playlist_manager.h"
#include "../core/ui_logic.h"
#include "../core/skin_engine.h"
#include "../core/list_logic.h"
#include "../core/log.h"
#include <algorithm>
#include <cstring>

namespace pui {

static const int kPad = 8;
enum { kTimerRefresh = 1, kTimerEnd = 2 };
enum {
    kCmdRename = 1, kCmdRemove, kCmdNewPlaylist, kCmdNewAutoplaylist, kCmdSaveAll, kCmdSave, kCmdLoad,
    kCmdEditAutoplaylist, kCmdRestoreBase = 1000
};
static const int kNoTarget = -2;

#ifdef __APPLE__
static const bool kIsMac = true;
#else
static const bool kIsMac = false;
#endif

static bool guid_of(size_t idx, GUID& out) {
    try { out = playlist_manager_v5::get()->playlist_get_guid(idx); return true; }
    catch (...) { return false; }
}
static size_t find_by_guid(const GUID& g) {
    try { return playlist_manager_v5::get()->find_playlist_by_guid(g); }
    catch (...) { return pfc_infinite; }
}
static std::string key_of(const GUID& g) { return std::string((const char*)&g, sizeof(GUID)); }

struct PlaylistManager::Events final : playlist_callback_impl_base {
    explicit Events(PlaylistManager* v)
        : playlist_callback_impl_base(flag_on_items_added | flag_on_items_removed | flag_on_items_modified |
                                      flag_on_items_replaced | flag_on_playlist_activate | flag_on_playlist_created |
                                      flag_on_playlists_reorder | flag_on_playlists_removed | flag_on_playlist_renamed |
                                      flag_on_playlist_locked),
          m_v(v) {}
    void on_items_added(t_size p, t_size, metadb_handle_list_cref, const bit_array&) override { m_v->mark_dirty(p); }
    void on_items_removed(t_size p, const bit_array&, t_size, t_size) override { m_v->mark_dirty(p); }
    void on_items_modified(t_size p, const bit_array&) override { m_v->mark_dirty(p); }
    void on_items_replaced(t_size p, const bit_array&, const pfc::list_base_const_t<t_on_items_replaced_entry>&) override { m_v->mark_dirty(p); }
    void on_playlist_activate(t_size, t_size now) override {
        if (m_v->m_engine) m_v->m_engine->follow_active_playlist();
        m_v->show_activated(now);
    }
    void on_playlist_created(t_size, const char*, t_size) override { m_v->schedule_refresh(); }
    void on_playlists_reorder(const t_size*, t_size) override { m_v->schedule_refresh(); }
    void on_playlists_removed(const bit_array&, t_size, t_size) override { m_v->schedule_refresh(); }
    void on_playlist_renamed(t_size, const char*, t_size) override { m_v->schedule_refresh(); }
    void on_playlist_locked(t_size, bool) override { m_v->schedule_refresh(); }
    PlaylistManager* m_v;
};

PlaylistManager::PlaylistManager(SkinEngine* engine, std::string name) : m_engine(engine), m_name(std::move(name)) {}

PlaylistManager::~PlaylistManager() = default;

gfx::FontSpec PlaylistManager::font(bool bold) const {
    gfx::FontSpec f = ui_font(13);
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

gfx::Color PlaylistManager::col(const char* role, gfx::Color def) const {
    return m_engine ? m_engine->color("playlist_manager", role, def) : def;
}

void PlaylistManager::on_attached() {
    m_events = std::make_unique<Events>(this);
    if (m_engine) {
        m_widths = parse_manager_widths(m_engine->view_state(widths_key()));
        m_shown = parse_manager_columns(m_engine->view_state(columns_key()));
    }
    const t_size active = playlist_manager::get()->get_active_playlist();
    m_sel = active == pfc_infinite ? -1 : (int)active;
    m_followActive = true;
    m_dirtyAll = true;
    refresh();
}

void PlaylistManager::on_destroy() {
    m_events.reset();
    if (m_engine && m_engine->owns_selection(this)) m_engine->follow_active_playlist();
    m_edit.reset();
    m_editIndex = -1;
    if (host()) { host()->kill_timer(kTimerRefresh); host()->kill_timer(kTimerEnd); }
}

void PlaylistManager::on_visibility(bool shown) {
    if (shown) refresh();
}

void PlaylistManager::on_resize(int, int) {
    clamp_scroll();
    if (m_edit && m_editIndex >= 0) m_edit->set_bounds(edit_rect(m_editIndex));
    invalidate();
}

void PlaylistManager::schedule_refresh() {
    if (m_refreshQueued || !host()) return;
    m_refreshQueued = true;
    host()->set_timer(kTimerRefresh, 120);
}

void PlaylistManager::show_activated(size_t playlist) {
    m_sel = playlist == pfc_infinite ? -1 : (int)playlist;
    m_followActive = true;
    invalidate();
    schedule_refresh();
}

void PlaylistManager::mark_dirty(size_t playlist) {
    GUID g;
    if (guid_of(playlist, g)) m_dirty.insert(key_of(g));
    else m_dirtyAll = true;
    schedule_refresh();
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
    std::unordered_set<std::string> live;
    m_rows.clear();
    m_rows.reserve(n);
    for (t_size i = 0; i < n; ++i) {
        Row r;
        pfc::string8 nm; pm->playlist_get_name(i, nm);
        r.name = nm.c_str();
        r.items = pm->playlist_get_item_count(i);
        r.autoplaylist = ap->is_client_present(i);
        if (pm->playlist_lock_is_present(i)) {
            const t_uint32 mask = pm->playlist_lock_get_filter_mask(i);
            r.rename_locked = (mask & playlist_lock::filter_rename) != 0;
            r.remove_locked = (mask & playlist_lock::filter_remove_playlist) != 0;
        }
        GUID g;
        const bool keyed = guid_of(i, g);
        const std::string key = keyed ? key_of(g) : std::string();
        Stats st;
        auto cached = keyed ? m_cache.find(key) : m_cache.end();
        if (keyed) live.insert(key);
        if (cached != m_cache.end() && !m_dirtyAll && !m_dirty.count(key)) {
            st = cached->second;
        } else {
            metadb_handle_list all; pm->playlist_get_all_items(i, all);
            st.seconds = all.calc_total_duration();
            for (t_size k = 0; k < all.get_count(); ++k) {
                const t_filesize sz = all[k]->get_filesize();
                if (sz != filesize_invalid) st.bytes += sz;
            }
            if (keyed) m_cache[key] = st;
        }
        r.seconds = st.seconds;
        r.bytes = st.bytes;
        m_rows.push_back(std::move(r));
    }
    for (auto it = m_cache.begin(); it != m_cache.end();) it = live.count(it->first) ? std::next(it) : m_cache.erase(it);
    m_dirty.clear();
    m_dirtyAll = false;

    if (m_engine && m_engine->owns_selection(this)) {
        t_size i = m_engine->selected_playlist();
        if (i == pfc_infinite) {
            m_engine->follow_active_playlist();
            i = pm->get_active_playlist();
        }
        m_sel = i == pfc_infinite ? -1 : (int)i;
    }
    if (m_sel >= (int)m_rows.size()) m_sel = (int)m_rows.size() - 1;
    if (m_editIndex >= 0) {
        const int idx = edit_target();
        if (idx < 0) { m_edit.reset(); m_editIndex = -1; }
        else if (idx != m_editIndex) { m_editIndex = idx; if (m_edit) m_edit->set_bounds(edit_rect(idx)); }
    }
    clamp_scroll();
    if (m_followActive) {
        m_followActive = false;
        const t_size active = pm->get_active_playlist();
        if (active != pfc_infinite && host()) {
            const ManagerLayout l = layout_for(0);
            m_scroll = scroll_into_view(m_scroll, (int)active * l.row_h, ((int)active + 1) * l.row_h, l.list_h(host()->bounds().h));
            clamp_scroll();
        }
    }
    invalidate();
}

gfx::Rect PlaylistManager::row_rect(int index) const {
    const ManagerLayout l = layout_for(host() ? host()->bounds().w : 0);
    return gfx::Rect{ 0, l.list_top() + index * l.row_h - m_scroll, host() ? host()->bounds().w : 0, l.row_h };
}

gfx::Rect PlaylistManager::edit_rect(int index) const {
    const ManagerLayout l = layout_for(host() ? host()->bounds().w : 0);
    const gfx::Rect r = row_rect(index);
    return gfx::Rect{ l.name_x + 2, r.y + 1, std::max(10, l.name_w - 4), std::max(10, r.h - 2) };
}

int PlaylistManager::row_at(int y) const {
    const ManagerLayout l = layout_for(0);
    const int h = host() ? host()->bounds().h : 0;
    if (y < l.list_top() || y >= l.list_top() + l.list_h(h)) return -1;
    return fixed_row_at(y - l.list_top(), m_scroll, l.row_h, (int)m_rows.size());
}

void PlaylistManager::clamp_scroll() {
    const ManagerLayout l = layout_for(0);
    const int h = host() ? host()->bounds().h : 0;
    m_scroll = pui::clamp_scroll(m_scroll, (int)m_rows.size() * l.row_h, l.list_h(h));
}

void PlaylistManager::paint(gfx::Canvas& cv) {
    const int W = cv.width(), H = cv.height();
    const ManagerLayout l = layout_for(W);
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
    const t_size active = playlist_manager::get()->get_active_playlist();
    const int first = std::max(0, m_scroll / l.row_h);
    const int flags = gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis;
    for (int i = first; i < (int)m_rows.size(); ++i) {
        const gfx::Rect rr = row_rect(i);
        if (rr.y > H) break;
        const Row& row = m_rows[(size_t)i];
        if (i == m_sel) cv.fill_rect_alpha(rr, accent, 150);
        if (i == m_menuRow && i != m_sel) cv.frame_rect(gfx::Rect{ rr.x + 1, rr.y, rr.w - 2, rr.h }, accent);
        cv.set_font(font((t_size)i == active));
        cv.draw_text(row.name, gfx::Rect{ l.name_x + kPad, rr.y, l.name_w - kPad - 4, rr.h }, flags, text);
        if (m_shown.items) cv.draw_text(std::to_string(row.items), gfx::Rect{ l.items_x + 4, rr.y, l.items_w - 4, rr.h }, flags, text);
        if (m_shown.duration) cv.draw_text(format_playlist_duration(row.seconds), gfx::Rect{ l.dur_x + 4, rr.y, l.dur_w - 4, rr.h }, flags, text);
        if (m_shown.size) cv.draw_text(format_file_size(row.bytes), gfx::Rect{ l.size_x + 4, rr.y, l.size_w - 8, rr.h }, flags, text);
    }
    cv.pop_clip();

    cv.fill_rect(gfx::Rect{ 0, 0, W, l.header_h }, headerBg);
    cv.set_font(font(false));
    const int hflags = gfx::kSingleLine | gfx::kVCenter;
    cv.draw_text(tr("Name"), gfx::Rect{ l.name_x + kPad, 0, l.name_w - kPad, l.header_h }, hflags, text);
    if (m_shown.items) cv.draw_text(tr("Items"), gfx::Rect{ l.items_x + 4, 0, l.items_w - 4, l.header_h }, hflags, text);
    if (m_shown.duration) cv.draw_text(tr("Duration"), gfx::Rect{ l.dur_x + 4, 0, l.dur_w - 4, l.header_h }, hflags, text);
    if (m_shown.size) cv.draw_text(tr("Total Size"), gfx::Rect{ l.size_x + 4, 0, l.size_w - 4, l.header_h }, hflags, text);
    cv.line(0, l.header_h - 1, W, l.header_h - 1, lines);
    if (m_shown.items) cv.line(l.items_x, 3, l.items_x, l.header_h - 4, lines);
    if (m_shown.duration) cv.line(l.dur_x, 3, l.dur_x, l.header_h - 4, lines);
    if (m_shown.size) cv.line(l.size_x, 3, l.size_x, l.header_h - 4, lines);

    const ScrollThumb th = scroll_thumb(m_scroll, (int)m_rows.size() * l.row_h, l.list_h(H));
    if (th.visible) cv.fill_rect_alpha(gfx::Rect{ W - 5, l.list_top() + th.y, 4, th.h }, lines, 220);

    const int top = l.toolbar_top(H);
    cv.fill_rect(gfx::Rect{ 0, top, W, l.toolbar_h }, headerBg);
    cv.line(0, top, W, top, lines);
    const ToolbarButtons t = manager_toolbar(W, H, l);
    const gfx::Color groupBg = col("button", gfx::Color(52, 55, 66));
    const gfx::Color hoverBg = col("button_hover", gfx::Color(74, 78, 92));
    cv.fill_round_rect(gfx::Rect{ t.group_x, t.y, t.group_w, t.h }, 8, 8, groupBg);
    const ManagerMenuEnabled en = manager_menu_enabled(menu_state(m_sel));
    auto cell = [&](int x, ToolbarHit which) {
        if (m_hover == which) cv.fill_rect(gfx::Rect{ x, t.y + 1, t.w, t.h - 2 }, hoverBg);
    };
    cell(t.plus_x, ToolbarHit::Plus); cell(t.minus_x, ToolbarHit::Minus); cell(t.more_x, ToolbarHit::More);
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
        cv.line(cx - 6, cy, cx + 6, cy, en.remove ? text : dim);
    }
    {
        const int cx = t.more_x + t.w / 2;
        cv.frame_rect(gfx::Rect{ cx - 8, cy - 8, 17, 17 }, text);
        for (int k = -1; k <= 1; ++k) cv.fill_rect(gfx::Rect{ cx + k * 5 - 1, cy - 1, 3, 3 }, text);
    }
}

void PlaylistManager::on_wheel(int, int, float notches) {
    const ManagerLayout l = layout_for(0);
    m_scroll -= (int)(notches * l.row_h * 3);
    clamp_scroll();
    invalidate();
}

void PlaylistManager::on_mouse_move(int x, int y, unsigned, bool left) {
    const int W = host()->bounds().w;
    const ManagerLayout l = layout_for(W);
    if (m_rsCol != ManagerColumn::None && left) {
        m_widths = resize_manager_column(clamp_manager_widths(m_widths, W, m_shown), m_rsCol, m_rsW, x - m_rsX, W, m_shown);
        if (m_edit && m_editIndex >= 0) m_edit->set_bounds(edit_rect(m_editIndex));
        invalidate();
        return;
    }
    const bool overSep = y >= 0 && y < l.header_h && separator_at(l, x) != ManagerColumn::None;
    if (overSep != m_resizeCursor) {
        m_resizeCursor = overSep;
        host()->set_cursor(overSep ? ui::Cursor::ResizeH : ui::Cursor::Arrow);
    }
    const ToolbarButtons t = manager_toolbar(host()->bounds().w, host()->bounds().h, l);
    const ToolbarHit hit = toolbar_hit(t, x, y);
    if (hit != m_hover) { m_hover = hit; invalidate(); }
}

void PlaylistManager::header_menu(int x, int y) {
    struct Entry { ManagerColumn col; const char* label; };
    const Entry entries[] = { { ManagerColumn::Items, "Items" }, { ManagerColumn::Duration, "Duration" }, { ManagerColumn::Size, "Total Size" } };
    ui::Menu menu;
    for (int i = 0; i < 3; ++i) {
        ui::MenuItem m;
        m.label = tr(entries[i].label);
        m.id = i + 1;
        m.checked = manager_column_shown(m_shown, entries[i].col);
        menu.push_back(m);
    }
    const int id = ui::popup_menu(host(), x, y, menu);
    if (id < 1 || id > 3) return;
    m_shown = toggle_manager_column(m_shown, entries[id - 1].col);
    if (m_engine) m_engine->set_view_state(columns_key(), format_manager_columns(m_shown));
    if (m_edit && m_editIndex >= 0) m_edit->set_bounds(edit_rect(m_editIndex));
    invalidate();
}

void PlaylistManager::on_mouse_up(const ui::MouseEvent& e) {
    if (e.button != ui::MouseButton::Left || m_rsCol == ManagerColumn::None) return;
    m_rsCol = ManagerColumn::None;
    host()->capture_mouse(false);
    if (m_engine) m_engine->set_view_state(widths_key(), format_manager_widths(clamp_manager_widths(m_widths, host()->bounds().w, m_shown)));
}

void PlaylistManager::on_mouse_leave() {
    if (m_resizeCursor && m_rsCol == ManagerColumn::None) { m_resizeCursor = false; host()->set_cursor(ui::Cursor::Arrow); }
    if (m_hover != ToolbarHit::None) { m_hover = ToolbarHit::None; invalidate(); }
}

void PlaylistManager::select(int index) {
    if (m_rows.empty()) return;
    index = std::max(0, std::min((int)m_rows.size() - 1, index));
    m_sel = index;
    if (m_engine) m_engine->select_playlist((t_size)index, this);
    const ManagerLayout l = layout_for(0);
    const int h = host()->bounds().h;
    m_scroll = scroll_into_view(m_scroll, index * l.row_h, (index + 1) * l.row_h, l.list_h(h));
    clamp_scroll();
    invalidate();
}

void PlaylistManager::activate_selected() {
    if (m_sel >= 0 && m_sel < (int)m_rows.size()) playlist_manager::get()->set_active_playlist((t_size)m_sel);
}

void PlaylistManager::on_mouse_down(const ui::MouseEvent& e) {
    host()->focus();
    if (m_editIndex >= 0) finish_edit(EditEnd::Commit);
    const ManagerLayout l = layout_for(host()->bounds().w);
    const ToolbarButtons t = manager_toolbar(host()->bounds().w, host()->bounds().h, l);
    if (e.button == ui::MouseButton::Left && e.y < l.header_h) {
        const ManagerColumn col = separator_at(l, e.x);
        if (col != ManagerColumn::None) {
            m_rsCol = col;
            m_rsX = e.x;
            m_rsW = manager_column_width(clamp_manager_widths(m_widths, host()->bounds().w, m_shown), col);
            host()->capture_mouse(true);
            return;
        }
    }
    if (e.button == ui::MouseButton::Left) {
        switch (toolbar_hit(t, e.x, e.y)) {
        case ToolbarHit::Plus: plus_menu(t); return;
        case ToolbarHit::Minus: remove_row(m_sel); return;
        case ToolbarHit::More: more_menu(t.more_x, t.y, -1, true); return;
        case ToolbarHit::None: break;
        }
    }
    if (e.button == ui::MouseButton::Right && e.y < l.header_h) { header_menu(e.x, e.y); return; }
    const int row = row_at(e.y);
    if (e.button == ui::MouseButton::Right) {
        more_menu(e.x, e.y, row >= 0 ? row : kNoTarget, false);
        return;
    }
    if (e.button != ui::MouseButton::Left || row < 0) return;
    select(row);
    if (e.double_click) activate_selected();
}

bool PlaylistManager::on_key_down(int key, unsigned) {
    if (m_editIndex >= 0) return false;
    if (key == ui::kKeyF5) { refresh(); return true; }
    const ManagerLayout l = layout_for(0);
    const int page = std::max(1, l.list_h(host()->bounds().h) / l.row_h - 1);
    const int to = list_nav(key, m_sel, (int)m_rows.size(), page);
    if (to >= 0) { select(to); return true; }
    switch (key) {
    case ' ': activate_selected(); return true;
    case ui::kKeyEnter:
        if (kIsMac) begin_rename(m_sel); else activate_selected();
        return true;
    case ui::kKeyF2: begin_rename(m_sel); return true;
    case ui::kKeyDelete: remove_row(m_sel); return true;
    case ui::kKeyBackspace:
        if (!kIsMac) return false;
        remove_row(m_sel);
        return true;
    }
    return false;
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
    select((int)idx);
    begin_rename((int)idx);
}

void PlaylistManager::new_autoplaylist() {
    auto pm = playlist_manager::get();
    const std::string name = unique_name(tr("New Autoplaylist"));
    const t_size idx = pm->create_playlist(name.c_str(), name.size(), pfc_infinite);
    if (idx == pfc_infinite) return;
    try {
        autoplaylist_manager::get()->add_client_simple("", "", idx, 0);
    } catch (const std::exception& ex) {
        log::warn("playlist_manager", std::string("autoplaylist setup failed: ") + ex.what());
        pm->remove_playlist(idx);
        ui::message_box(host(), tr("Playlists"), tr("Could not create the autoplaylist."));
        return;
    }
    pm->set_active_playlist(idx);
    refresh();
    select((int)idx);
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

void PlaylistManager::remove_row(int index) {
    if (index < 0 || index >= (int)m_rows.size() || m_rows[(size_t)index].remove_locked) return;
    playlist_manager::get()->remove_playlist_user((size_t)index);
    refresh();
}

void PlaylistManager::begin_rename(int index) {
    if (index < 0 || index >= (int)m_rows.size() || m_rows[(size_t)index].rename_locked) return;
    if (m_editIndex >= 0) finish_edit(EditEnd::Commit);
    select(index);
    ui::TextFieldStyle st;
    st.text = col("text", gfx::Color(228, 231, 240));
    st.background = col("edit_background", gfx::Color(36, 38, 46));
    st.font = font(false);
    m_edit = ui::create_text_field(*host(), this, st);
    if (!m_edit) return;
    m_editIndex = index;
    m_editOrigName = m_rows[(size_t)index].name;
    m_editHasGuid = guid_of((size_t)index, m_editGuid);
    m_edit->set_bounds(edit_rect(index));
    m_edit->set_text(m_editOrigName);
    m_edit->select_all();
}

int PlaylistManager::edit_target() const {
    if (m_editIndex < 0) return -1;
    if (m_editHasGuid) {
        const size_t idx = find_by_guid(m_editGuid);
        return idx == pfc_infinite || idx >= m_rows.size() ? -1 : (int)idx;
    }
    return m_editIndex < (int)m_rows.size() && m_rows[(size_t)m_editIndex].name == m_editOrigName ? m_editIndex : -1;
}

void PlaylistManager::end_edit_later(EditEnd how) {
    m_pendingEnd = how;
    host()->set_timer(kTimerEnd, 1);
}

void PlaylistManager::finish_edit(EditEnd how) {
    if (m_editIndex < 0) return;
    const int idx = edit_target();
    std::string name = m_edit ? m_edit->text() : std::string();
    m_edit.reset();
    m_editIndex = -1;
    if (how == EditEnd::Commit && idx >= 0) {
        const size_t b = name.find_first_not_of(" \t"), e = name.find_last_not_of(" \t");
        name = b == std::string::npos ? std::string() : name.substr(b, e - b + 1);
        if (!name.empty() && name != m_rows[(size_t)idx].name)
            playlist_manager::get()->playlist_rename((t_size)idx, name.c_str(), name.size());
    }
    refresh();
    host()->focus();
}

ManagerMenuState PlaylistManager::menu_state(int index) const {
    ManagerMenuState s;
    s.has_selection = index >= 0 && index < (int)m_rows.size();
    if (s.has_selection) {
        const Row& r = m_rows[(size_t)index];
        s.rename_locked = r.rename_locked;
        s.remove_locked = r.remove_locked;
        s.selection_is_autoplaylist = r.autoplaylist;
    }
    s.recycler_count = (int)playlist_manager_v3::get()->recycler_get_count();
    return s;
}

ui::Menu PlaylistManager::build_menu(int target) const {
    const ManagerMenuState st = menu_state(target);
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

void PlaylistManager::plus_menu(const ToolbarButtons& t) {
    ui::Menu menu;
    ui::MenuItem a; a.label = tr("New Playlist"); a.id = kCmdNewPlaylist;
    ui::MenuItem b; b.label = tr("New Autoplaylist..."); b.id = kCmdNewAutoplaylist;
    menu.push_back(a);
    menu.push_back(b);
    run_command(ui::popup_menu_above(*host(), t.plus_x, t.y, menu), -1);
}

void PlaylistManager::more_menu(int x, int y, int target, bool above) {
    const int row = target == kNoTarget ? -1 : target >= 0 ? target : m_sel;
    const ui::Menu menu = build_menu(row);
    if (!above) { m_menuRow = row; invalidate(); }
    const int id = above ? ui::popup_menu_above(*host(), x, y, menu) : ui::popup_menu(host(), x, y, menu);
    if (m_menuRow >= 0) { m_menuRow = -1; invalidate(); }
    run_command(id, row);
}

void PlaylistManager::save_row(int index) {
    if (index < 0 || index >= (int)m_rows.size()) return;
    playlist_manager::get()->set_active_playlist((t_size)index);
    if (!standard_commands::main_save_playlist()) log::warn("playlist_manager", "Save command unavailable");
}

void PlaylistManager::run_command(int id, int target) {
    if (id <= 0) return;
    if (id >= kCmdRestoreBase) {
        playlist_manager_v3::get()->recycler_restore((t_size)(id - kCmdRestoreBase));
        refresh();
        return;
    }
    switch (id) {
    case kCmdRename: begin_rename(target); break;
    case kCmdRemove: remove_row(target); break;
    case kCmdEditAutoplaylist: edit_autoplaylist(target); break;
    case kCmdNewPlaylist: new_playlist(); break;
    case kCmdNewAutoplaylist: new_autoplaylist(); break;
    case kCmdSaveAll:
        if (!standard_commands::main_save_all_playlists()) log::warn("playlist_manager", "Save All command unavailable");
        break;
    case kCmdSave: save_row(target); break;
    case kCmdLoad:
        if (!standard_commands::main_load_playlist()) log::warn("playlist_manager", "Load command unavailable");
        break;
    }
}

}
