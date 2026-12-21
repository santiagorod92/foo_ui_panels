#pragma once
#include "../ui/view.h"
#include "../fb2k.h"
#include "../core/list_logic.h"
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace pui {

class SkinEngine;

class PlaylistView : public ui::View {
public:
    explicit PlaylistView(SkinEngine* engine, bool table = false, std::string name = {})
        : m_engine(engine), m_table(table), m_name(std::move(name)) {}

    void on_attached() override;
    void paint(gfx::Canvas& cv) override;
    void on_resize(int, int) override { clamp_scroll(); invalidate(); }
    void on_wheel(int x, int y, float notches) override;
    void on_mouse_move(int x, int y, unsigned mods, bool left_down) override;
    void on_mouse_leave() override;
    void on_mouse_down(const ui::MouseEvent& e) override;
    void on_mouse_up(const ui::MouseEvent& e) override;
    bool on_key_down(int key, unsigned mods) override;
    void before_shortcut(int key, unsigned mods) override;
    void refresh_follow();
    bool follows_selection() const { return m_follow; }
    void on_timer(int id) override;
    void on_drop_files(const std::vector<std::string>& paths, int x, int y) override;

private:
    void on_click(int x, int y, bool dbl, bool shift, bool ctrl);
    void on_rclick(int x, int y);
    int  item_at(int y);
    int  group_first_at(int y);
    int  drop_index_at(int y);
    bool has_stars() const;
    int  star_under(int x) const;
    void clamp_scroll();
    void ensure_visible(int idx);
    void move_focus(int idx, unsigned mods);
    bool find_as_you_type(int key);
    void finish_drag(int y);
    void cancel_drag();
    int  header_h() const;
    int  view_h() const;
    void paint_header(gfx::Canvas& cv, gfx::Color hl);
    void sort_by(ColumnRef c);
    void header_menu(int x, int y);
    std::vector<CustomColumn> custom_columns() const;
    std::vector<HeaderColumn> columns(int w) const {
        return m_table ? table_columns(w, custom_columns()) : playlist_header_columns(w, has_stars(), custom_columns(), m_rows.sc);
    }
    void paint_table(gfx::Canvas& cv, int W, int H, int top, gfx::Color hl, gfx::Color selc, gfx::Color playc);
    const std::vector<CustomColumn>& catalog_columns() const;
    void set_column_order(const std::string& order);
    void table_header_menu(int x, int y);
    const service_ptr_t<titleformat_object>& script(const std::string& spec);
    std::map<std::string, service_ptr_t<titleformat_object>> m_scripts;

    const GroupedRows& layout();
    void update_fonts();
    struct ListFont {
        std::string face = "Segoe UI";
        int style = 0;
        ListScale sc;
    };
    gfx::FontSpec font(float px, bool bold = false) const { return font(m_rows, px, bold); }
    static gfx::FontSpec font(const ListFont& f, float px, bool bold = false);
    bool flat() const;
    t_size shown_playlist() const;
    t_size sync_playlist();
    struct Events : playlist_callback_impl_base {
        explicit Events(PlaylistView* v);
        PlaylistView* m_v;
        bool mine(t_size p) const { return p == m_v->shown_playlist(); }
        void changed() { m_v->m_dirty = true; m_v->invalidate(); }
        void unsorted() { if (!m_v->m_sorting) m_v->m_sort = SortState{}; }
        void on_items_added(t_size p, t_size, metadb_handle_list_cref, const bit_array&) override { if (mine(p)) { unsorted(); changed(); } }
        void on_items_reordered(t_size p, const t_size*, t_size) override { if (mine(p)) { unsorted(); changed(); } }
        void on_items_removed(t_size p, const bit_array&, t_size, t_size) override { if (mine(p)) { m_v->m_anchor = -1; changed(); } }
        void on_items_modified(t_size p, const bit_array&) override { if (mine(p)) changed(); }
        void on_items_replaced(t_size p, const bit_array&, const pfc::list_base_const_t<t_on_items_replaced_entry>&) override { if (mine(p)) changed(); }
        void on_playlist_activate(t_size, t_size) override { changed(); }
        void on_playlists_reorder(const t_size*, t_size) override { changed(); }
        void on_playlists_removed(const bit_array&, t_size, t_size) override { changed(); }
        void on_items_selection_change(t_size p, const bit_array&, const bit_array&) override { if (mine(p)) m_v->invalidate(); }
        void on_item_focus_change(t_size p, t_size, t_size) override { if (mine(p)) m_v->invalidate(); }
        void on_item_ensure_visible(t_size p, t_size idx) override { if (mine(p)) m_v->ensure_visible((int)idx); }
    };

    SkinEngine* m_engine = nullptr;
    bool m_table = false;
    std::string m_name;
    bool m_follow = true;
    mutable std::optional<std::vector<CustomColumn>> m_catalog;
    std::unique_ptr<Events> m_events;
    GroupedRows m_layout{ 46, 19 };
    static constexpr int kTableRowH = 22, kTableHeaderH = 24, kBaseFontPx = 12;
    ListFont m_rows, m_groups, m_columns;
    bool m_dirty = true;
    GUID m_shownGuid = {};
    int m_scroll = 0;
    bool m_restoreScroll = true;
    int m_savedScroll = -1;
    std::string scroll_state_key() const;
    int m_anchor = -1;
    int m_hover_row = -1;
    int m_hover_stars = 0;
    std::string m_find;

    int m_press_idx = -1, m_press_y = 0;
    int m_col_press = -1, m_col_press_x = 0, m_col_slot = -1;
    bool m_col_drag = false, m_resize_cursor = false;
    int m_rs_col = -1, m_rs_x = 0, m_rs_w = 0;
    bool m_press_deferred = false;
    bool m_dragging = false;
    int m_drop_idx = -1;

    SortState m_sort;
    bool m_sorting = false;
    ColumnRef m_hover_col;
};

}
