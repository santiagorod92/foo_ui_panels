#pragma once
#include <string>

namespace pui {

std::string format_playlist_duration(double seconds);
std::string format_file_size(unsigned long long bytes);

// Widths of the columns after the flexible Name column. They are anchored to the right edge, so a
// column's left separator is the one that moves when it is resized.
struct ManagerWidths { int items = 64, duration = 96, size = 84; };
enum class ManagerColumn { None = 0, Items, Duration, Size };
// Which of the optional columns are shown (Name is always shown).
struct ManagerColumns { bool items = true, duration = true, size = true; };
std::string format_manager_columns(const ManagerColumns& c);
ManagerColumns parse_manager_columns(const std::string& s);
ManagerColumns toggle_manager_column(ManagerColumns c, ManagerColumn which);
bool manager_column_shown(const ManagerColumns& c, ManagerColumn which);
std::string format_manager_widths(const ManagerWidths& w);
ManagerWidths parse_manager_widths(const std::string& s);
ManagerWidths clamp_manager_widths(ManagerWidths w, int view_w, const ManagerColumns& shown = ManagerColumns{});

struct ManagerLayout {
    int header_h = 22, row_h = 20, toolbar_h = 34;
    int name_x = 0, name_w = 0, items_x = 0, items_w = 0, dur_x = 0, dur_w = 0, size_x = 0, size_w = 0;
    int list_top() const { return header_h; }
    int list_h(int view_h) const { return view_h - header_h - toolbar_h > 0 ? view_h - header_h - toolbar_h : 0; }
    int toolbar_top(int view_h) const { return view_h - toolbar_h; }
};
ManagerLayout manager_layout(int view_w, const ManagerWidths& widths = ManagerWidths{}, const ManagerColumns& shown = ManagerColumns{});
ManagerColumn separator_at(const ManagerLayout& l, int x, int slop = 4);
int manager_column_width(const ManagerWidths& w, ManagerColumn c);
ManagerWidths resize_manager_column(ManagerWidths w, ManagerColumn c, int start_width, int dx, int view_w, const ManagerColumns& shown = ManagerColumns{});

struct ToolbarButtons { int plus_x = 0, minus_x = 0, more_x = 0, y = 0, w = 0, h = 0, group_x = 0, group_w = 0; };
ToolbarButtons manager_toolbar(int view_w, int view_h, const ManagerLayout& l);
enum class ToolbarHit { None, Plus, Minus, More };
ToolbarHit toolbar_hit(const ToolbarButtons& t, int x, int y);

struct ManagerMenuState {
    bool has_selection = false;
    bool rename_locked = false;
    bool remove_locked = false;
    bool selection_is_autoplaylist = false;
    int recycler_count = 0;
};
struct ManagerMenuEnabled { bool rename, remove, restore, save, edit_autoplaylist; };
ManagerMenuEnabled manager_menu_enabled(const ManagerMenuState& s);

}
