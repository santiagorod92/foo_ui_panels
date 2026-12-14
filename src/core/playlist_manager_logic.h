#pragma once
#include <string>

namespace pui {

std::string format_playlist_duration(double seconds);
std::string format_file_size(unsigned long long bytes);
int estimate_menu_height(int items, int separators);

struct ManagerLayout {
    int header_h = 22, row_h = 20, toolbar_h = 34;
    int name_x = 0, name_w = 0, items_x = 0, items_w = 0, dur_x = 0, dur_w = 0, size_x = 0, size_w = 0;
    int list_top() const { return header_h; }
    int list_h(int view_h) const { return view_h - header_h - toolbar_h > 0 ? view_h - header_h - toolbar_h : 0; }
    int toolbar_top(int view_h) const { return view_h - toolbar_h; }
};
ManagerLayout manager_layout(int view_w);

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
