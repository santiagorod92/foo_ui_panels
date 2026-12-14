#include "playlist_manager_logic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pui {

std::string format_playlist_duration(double seconds) {
    long long total = seconds > 0 && std::isfinite(seconds) ? (long long)std::llround(seconds) : 0;
    const long long s = total % 60, m = (total / 60) % 60, h = (total / 3600) % 24, days = total / 86400;
    char buf[64];
    if (days >= 7) {
        std::snprintf(buf, sizeof(buf), "%lldwk %lldd %lld:%02lld:%02lld", days / 7, days % 7, h, m, s);
    } else if (days >= 1) {
        std::snprintf(buf, sizeof(buf), "%lldd %lld:%02lld:%02lld", days, h, m, s);
    } else if (h >= 1) {
        std::snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", h, m, s);
    } else {
        std::snprintf(buf, sizeof(buf), "%lld:%02lld", m, s);
    }
    return buf;
}

std::string format_file_size(unsigned long long bytes) {
    char buf[32];
    if (bytes < 1024) { std::snprintf(buf, sizeof(buf), "%llu B", bytes); return buf; }
    static const char* units[] = { "KB", "MB", "GB", "TB", "PB" };
    double v = (double)bytes;
    int u = -1;
    while (v >= 1024.0 && u < 4) { v /= 1024.0; ++u; }
    std::snprintf(buf, sizeof(buf), "%.1f %s", v, units[u]);
    return buf;
}

int estimate_menu_height(int items, int separators) {
    return items * 22 + separators * 9 + 10;
}

ManagerLayout manager_layout(int view_w) {
    ManagerLayout l;
    const int items = 64, dur = 96, size = 84, minName = 60;
    l.items_w = items;
    l.dur_w = dur;
    l.size_w = size;
    l.name_x = 0;
    l.name_w = std::max(minName, view_w - items - dur - size);
    l.items_x = l.name_w;
    l.dur_x = l.items_x + l.items_w;
    l.size_x = l.dur_x + l.dur_w;
    return l;
}

ToolbarButtons manager_toolbar(int view_w, int view_h, const ManagerLayout& l) {
    ToolbarButtons t;
    t.w = 34; t.h = 24;
    t.group_w = t.w * 3 + 2;
    t.group_x = std::max(4, view_w - t.group_w - 8);
    t.y = l.toolbar_top(view_h) + (l.toolbar_h - t.h) / 2;
    t.plus_x = t.group_x;
    t.minus_x = t.plus_x + t.w + 1;
    t.more_x = t.minus_x + t.w + 1;
    return t;
}

ToolbarHit toolbar_hit(const ToolbarButtons& t, int x, int y) {
    if (y < t.y || y >= t.y + t.h) return ToolbarHit::None;
    if (x >= t.plus_x && x < t.plus_x + t.w) return ToolbarHit::Plus;
    if (x >= t.minus_x && x < t.minus_x + t.w) return ToolbarHit::Minus;
    if (x >= t.more_x && x < t.more_x + t.w) return ToolbarHit::More;
    return ToolbarHit::None;
}

ManagerMenuEnabled manager_menu_enabled(const ManagerMenuState& s) {
    ManagerMenuEnabled e{};
    e.rename = s.has_selection && !s.rename_locked;
    e.remove = s.has_selection && !s.remove_locked;
    e.restore = s.recycler_count > 0;
    e.save = s.has_selection;
    e.edit_autoplaylist = s.has_selection && s.selection_is_autoplaylist;
    return e;
}

}
