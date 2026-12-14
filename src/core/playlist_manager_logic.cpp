#include "playlist_manager_logic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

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

static const int kMinColumn = 36, kMinName = 60;

bool manager_column_shown(const ManagerColumns& c, ManagerColumn which) {
    return which == ManagerColumn::Items ? c.items : which == ManagerColumn::Duration ? c.duration : which == ManagerColumn::Size ? c.size : true;
}

ManagerColumns toggle_manager_column(ManagerColumns c, ManagerColumn which) {
    if (which == ManagerColumn::Items) c.items = !c.items;
    else if (which == ManagerColumn::Duration) c.duration = !c.duration;
    else if (which == ManagerColumn::Size) c.size = !c.size;
    return c;
}

// Saved as the names of the shown columns; "none" means only Name, and an empty string (nothing
// saved yet) means all of them.
std::string format_manager_columns(const ManagerColumns& c) {
    std::string out;
    auto add = [&](bool on, const char* name) { if (on) { if (!out.empty()) out += ","; out += name; } };
    add(c.items, "items"); add(c.duration, "duration"); add(c.size, "size");
    return out.empty() ? "none" : out;
}

ManagerColumns parse_manager_columns(const std::string& s) {
    if (s.empty()) return ManagerColumns{};
    ManagerColumns c{ false, false, false };
    size_t pos = 0;
    while (pos <= s.size()) {
        const size_t comma = s.find(',', pos);
        const std::string part = s.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        if (part == "items") c.items = true;
        else if (part == "duration") c.duration = true;
        else if (part == "size") c.size = true;
        else if (part != "none") return ManagerColumns{};
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return c;
}

std::string format_manager_widths(const ManagerWidths& w) {
    return std::to_string(w.items) + "," + std::to_string(w.duration) + "," + std::to_string(w.size);
}

ManagerWidths parse_manager_widths(const std::string& s) {
    ManagerWidths w;
    int v[3] = { w.items, w.duration, w.size };
    size_t pos = 0;
    for (int i = 0; i < 3 && pos <= s.size(); ++i) {
        const size_t comma = s.find(',', pos);
        const std::string part = s.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        if (!part.empty() && part.find_first_not_of("0123456789") == std::string::npos && part.size() < 6) v[i] = std::atoi(part.c_str());
        else return ManagerWidths{};
        if (comma == std::string::npos) { if (i != 2) return ManagerWidths{}; break; }
        if (i == 2) return ManagerWidths{};
        pos = comma + 1;
    }
    w.items = v[0]; w.duration = v[1]; w.size = v[2];
    return w;
}

ManagerWidths clamp_manager_widths(ManagerWidths w, int view_w, const ManagerColumns& shown) {
    int* cols[3] = { &w.items, &w.duration, &w.size };
    const bool on[3] = { shown.items, shown.duration, shown.size };
    for (int* c : cols) *c = std::max(kMinColumn, *c);
    int total = 0;
    for (int i = 0; i < 3; ++i) if (on[i]) total += *cols[i];
    int excess = total + kMinName - view_w;
    for (int i = 2; i >= 0 && excess > 0; --i) {
        if (!on[i]) continue;
        const int take = std::min(excess, *cols[i] - kMinColumn);
        *cols[i] -= take;
        excess -= take;
    }
    return w;
}

int manager_column_width(const ManagerWidths& w, ManagerColumn c) {
    return c == ManagerColumn::Items ? w.items : c == ManagerColumn::Duration ? w.duration : c == ManagerColumn::Size ? w.size : 0;
}

ManagerWidths resize_manager_column(ManagerWidths w, ManagerColumn c, int start_width, int dx, int view_w, const ManagerColumns& shown) {
    int target = start_width - dx;
    target = std::max(kMinColumn, target);
    int others = (shown.items ? w.items : 0) + (shown.duration ? w.duration : 0) + (shown.size ? w.size : 0) - manager_column_width(w, c);
    target = std::min(target, std::max(kMinColumn, view_w - kMinName - others));
    if (c == ManagerColumn::Items) w.items = target;
    else if (c == ManagerColumn::Duration) w.duration = target;
    else if (c == ManagerColumn::Size) w.size = target;
    return w;
}

ManagerColumn separator_at(const ManagerLayout& l, int x, int slop) {
    if (l.items_w > 0 && std::abs(x - l.items_x) <= slop) return ManagerColumn::Items;
    if (l.dur_w > 0 && std::abs(x - l.dur_x) <= slop) return ManagerColumn::Duration;
    if (l.size_w > 0 && std::abs(x - l.size_x) <= slop) return ManagerColumn::Size;
    return ManagerColumn::None;
}

ManagerLayout manager_layout(int view_w, const ManagerWidths& widths, const ManagerColumns& shown) {
    ManagerLayout l;
    const ManagerWidths w = clamp_manager_widths(widths, view_w, shown);
    const int items = shown.items ? w.items : 0, dur = shown.duration ? w.duration : 0, size = shown.size ? w.size : 0;
    const int minName = kMinName;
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
