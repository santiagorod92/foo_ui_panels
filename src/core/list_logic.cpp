#include "list_logic.h"
#include "i18n.h"
#include "../ui/keys.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <functional>

namespace pui {

int clamp_scroll(int scroll, int content_h, int view_h) {
    const int maxs = std::max(0, content_h - view_h);
    return std::max(0, std::min(scroll, maxs));
}

int scroll_into_view(int scroll, int top, int bottom, int view_h) {
    if (top < scroll) return top;
    if (bottom > scroll + view_h) return std::min(top, bottom - view_h);
    return scroll;
}

ScrollThumb scroll_thumb(int scroll, int content_h, int view_h, int min_h) {
    ScrollThumb t;
    if (view_h <= 0 || content_h <= view_h) return t;
    t.visible = true;
    t.h = std::min(view_h, std::max(min_h, (int)((long long)view_h * view_h / content_h)));
    const int range = content_h - view_h;
    t.y = (int)((long long)(view_h - t.h) * std::max(0, std::min(scroll, range)) / range);
    return t;
}

double ease_toward(double cur, double target, double rate, double snap, bool& settled) {
    const double d = target - cur;
    if (std::abs(d) < snap) return target;
    settled = false;
    return cur + d * rate;
}

int list_nav(int key, int cur, int count, int page) {
    if (count <= 0) return -1;
    int t;
    switch (key) {
    case ui::kKeyUp:       t = cur < 0 ? 0 : cur - 1; break;
    case ui::kKeyDown:     t = cur + 1; break;
    case ui::kKeyPageUp:   t = cur < 0 ? 0 : cur - page; break;
    case ui::kKeyPageDown: t = cur + page; break;
    case ui::kKeyHome:     t = 0; break;
    case ui::kKeyEnd:      t = count - 1; break;
    default: return -1;
    }
    return std::clamp(t, 0, count - 1);
}

int grid_nav(int key, int sel, int count, int cols, int page) {
    if (count <= 0) return -1;
    const int cur = sel < 0 ? 0 : sel;
    int t;
    switch (key) {
    case ui::kKeyLeft:     t = cur - 1; break;
    case ui::kKeyRight:    t = sel < 0 ? 0 : cur + 1; break;
    case ui::kKeyUp:       t = cur - cols; break;
    case ui::kKeyDown:     t = sel < 0 ? 0 : cur + cols; break;
    case ui::kKeyPageUp:   t = cur - page; break;
    case ui::kKeyPageDown: t = cur + page; break;
    case ui::kKeyHome:     t = 0; break;
    case ui::kKeyEnd:      t = count - 1; break;
    default: return -1;
    }
    return std::clamp(t, 0, count - 1);
}

bool typeahead_key(int key, bool have_text) {
    return (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || (key == ' ' && have_text);
}

bool starts_with_upper(const std::string& s, const std::string& p) {
    if (s.size() < p.size()) return false;
    for (size_t i = 0; i < p.size(); ++i)
        if (toupper((unsigned char)s[i]) != (unsigned char)p[i]) return false;
    return true;
}

int typeahead_find(size_t n, size_t focus, size_t typed_len, const std::function<bool(size_t)>& match) {
    if (!n) return -1;
    if (focus >= n) focus = 0;
    const size_t first = typed_len == 1 ? focus + 1 : focus;
    for (size_t k = 0; k < n; ++k) {
        const size_t i = (first + k) % n;
        if (match(i)) return (int)i;
    }
    return -1;
}

void GroupedRows::set_groups(const std::vector<size_t>& sizes) {
    m_start.clear();
    m_count = 0;
    for (size_t s : sizes) {
        if (!s) continue;
        m_start.push_back(m_count);
        m_count += s;
    }
}

std::vector<size_t> GroupedRows::runs(const std::vector<std::string>& keys) {
    std::vector<size_t> out;
    for (size_t i = 0; i < keys.size(); ++i) {
        if (i == 0 || keys[i] != keys[i - 1]) out.push_back(0);
        ++out.back();
    }
    return out;
}

size_t GroupedRows::group_size(size_t g) const {
    return (g + 1 < m_start.size() ? m_start[g + 1] : m_count) - m_start[g];
}

size_t GroupedRows::group_of(int idx) const {
    auto it = std::upper_bound(m_start.begin(), m_start.end(), (size_t)idx);
    return (size_t)(it - m_start.begin()) - 1;
}

size_t GroupedRows::group_at(int y) const {
    size_t lo = 0, hi = m_start.size();
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        if (group_top(mid) <= y) lo = mid + 1; else hi = mid;
    }
    return lo ? lo - 1 : 0;
}

int GroupedRows::item_at(int y) const {
    if (m_start.empty() || y < 0) return -1;
    const size_t g = group_at(y);
    const int off = y - group_top(g) - m_header;
    if (off < 0) return -1;
    const size_t i = (size_t)(off / m_row);
    return i < group_size(g) ? (int)(m_start[g] + i) : -1;
}

int GroupedRows::header_first_item_at(int y) const {
    if (m_start.empty() || y < 0 || y >= content_height()) return -1;
    const size_t g = group_at(y);
    return y - group_top(g) < m_header ? (int)m_start[g] : -1;
}

int GroupedRows::item_top(int idx) const {
    if (idx < 0 || (size_t)idx >= m_count) return -1;
    return (int)(group_of(idx) + 1) * m_header + idx * m_row;
}

bool GroupedRows::is_group_first(int idx) const {
    return idx >= 0 && (size_t)idx < m_count && m_start[group_of(idx)] == (size_t)idx;
}

int GroupedRows::drop_index_at(int y) const {
    if (m_start.empty() || y < 0) return 0;
    const size_t g = group_at(y);
    const int top = group_top(g);
    if (y < top + m_header) return (int)m_start[g];
    const size_t i = (size_t)((y - top - m_header + (m_row - m_row / 2)) / m_row);
    return (int)(m_start[g] + std::min(i, group_size(g)));
}

int GroupedRows::reveal(int scroll, int idx, int view_h) const {
    const int top = item_top(idx);
    if (top < 0) return scroll;
    const int want = is_group_first(idx) ? top - m_header : top;
    if (want < scroll) return want;
    if (top + m_row > scroll + view_h) return top + m_row - view_h;
    return scroll;
}

int ListScale::operator()(int v) const { return (int)std::lround(v * factor); }

ListScale list_scale(int font_px, int base_px) {
    if (font_px <= 0 || base_px <= 0) return {};
    return { std::clamp((float)font_px / (float)base_px, 0.5f, 4.0f) };
}

StarStrip star_strip(int view_w, const ListScale& sc) { return StarStrip{ view_w - sc(50) - 56, 55 }; }

int star_at(const StarStrip& s, int x) {
    if (x < s.x || x >= s.x + s.w || s.w <= 0) return 0;
    return std::clamp((x - s.x) * 5 / s.w + 1, 1, 5);
}

bool parse_custom_column(const std::string& spec, CustomColumn& out) {
    std::vector<std::string> parts;
    size_t start = 0;
    for (size_t bar; (bar = spec.find('|', start)) != std::string::npos; start = bar + 1)
        parts.push_back(spec.substr(start, bar - start));
    parts.push_back(spec.substr(start));
    auto trim = [](std::string s) {
        const size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
        return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    for (auto& p : parts) p = trim(p);
    if (parts.size() < 2) return false;
    CustomColumn c;
    c.label = parts.front();
    parts.erase(parts.begin());
    if (parts.size() > 1 && (parts.back() == "right" || parts.back() == "left")) {
        c.right = parts.back() == "right";
        parts.pop_back();
    }
    if (parts.size() > 1 && parts.back() == "*") {
        c.width = 0;
        parts.pop_back();
    } else if (parts.size() > 1 && !parts.back().empty() &&
        parts.back().find_first_not_of("0123456789") == std::string::npos) {
        c.width = std::clamp(std::atoi(parts.back().c_str()), 16, 400);
        parts.pop_back();
    }
    for (size_t i = 0; i < parts.size(); ++i) c.format += (i ? "|" : "") + parts[i];
    if (c.format.empty()) return false;
    out = std::move(c);
    return true;
}

std::vector<HeaderColumn> playlist_header_columns(int view_w, bool stars, const std::vector<CustomColumn>& custom,
                                                  const ListScale& sc) {
    const int albumW = std::min(64, std::max(0, view_w / 4));
    const int lengthX = std::max(albumW, view_w - sc(50));
    const int ratingX = stars ? std::max(albumW, star_strip(view_w, sc).x - 4) : lengthX;
    const int titleMin = 60;
    size_t fit = 0;
    int customW = 0;
    while (fit < custom.size() && albumW + titleMin + customW + custom[fit].width <= ratingX)
        customW += custom[fit++].width;
    std::vector<HeaderColumn> v;
    v.push_back({ PlaylistColumn::Album, 0, albumW, tr("Album") });
    v.push_back({ PlaylistColumn::Title, albumW, ratingX - customW - albumW, tr("Title") });
    for (size_t i = 0, x = ratingX - customW; i < fit; x += custom[i++].width)
        v.push_back({ { PlaylistColumn::Custom, (int)i }, (int)x, custom[i].width, custom[i].label });
    if (stars) v.push_back({ PlaylistColumn::Rating, ratingX, lengthX - ratingX, tr("Rating") });
    v.push_back({ PlaylistColumn::Length, lengthX, std::max(0, view_w - lengthX), tr("Length") });
    return v;
}

std::vector<HeaderColumn> table_columns(int view_w, const std::vector<CustomColumn>& cols) {
    int fixed = 0;
    bool flex = false;
    for (const auto& c : cols) { if (c.width > 0) fixed += c.width; else flex = true; }
    const int flexW = flex ? std::max(60, view_w - fixed) : 0;
    std::vector<HeaderColumn> v;
    int x = 0;
    for (size_t i = 0; i < cols.size() && x < view_w; ++i) {
        const int w = std::min(cols[i].width > 0 ? cols[i].width : flexW, view_w - x);
        v.push_back({ { PlaylistColumn::Custom, (int)i }, x, w, cols[i].label });
        x += w;
    }
    return v;
}

namespace {

std::vector<std::string> visible_labels(const std::vector<CustomColumn>& catalog, const std::string& order) {
    std::vector<std::string> v;
    auto known = [&](const std::string& l) {
        return std::any_of(catalog.begin(), catalog.end(), [&](const CustomColumn& c) { return c.label == l; });
    };
    auto have = [&](const std::string& l) { return std::find(v.begin(), v.end(), l) != v.end(); };
    size_t i = 0;
    while (i <= order.size() && !order.empty()) {
        size_t e = order.find('\n', i);
        if (e == std::string::npos) e = order.size();
        const std::string l = order.substr(i, e - i);
        if (!l.empty() && known(l) && !have(l)) v.push_back(l);
        i = e + 1;
    }
    if (v.empty())
        for (const auto& c : catalog)
            if (c.shown && !have(c.label)) v.push_back(c.label);
    return v;
}

std::string join_labels(const std::vector<std::string>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) { if (i) s += '\n'; s += v[i]; }
    return s;
}

}

std::vector<CustomColumn> default_ui_columns(const std::string& config, const std::vector<ProviderColumn>& available, size_t* unresolved) {
    auto upper = [](std::string s) { for (auto& ch : s) ch = (char)std::toupper((unsigned char)ch); return s; };
    std::vector<CustomColumn> out;
    std::vector<bool> used(available.size(), false);
    auto has_label = [&out](const std::string& l) {
        return std::any_of(out.begin(), out.end(), [&](const CustomColumn& c) { return c.label == l; });
    };
    auto make = [](const ProviderColumn& p, int width, bool shown) {
        CustomColumn c;
        c.label = p.label; c.format = p.format; c.sort = p.sort; c.right = p.right; c.width = width; c.shown = shown;
        return c;
    };
    size_t i = 0;
    while (i < config.size()) {
        size_t e = config.find('\n', i);
        if (e == std::string::npos) e = config.size();
        const std::string line = config.substr(i, e - i);
        i = e + 1;
        const size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const std::string id = upper(line.substr(0, tab));
        const int w = std::max(16, std::min(600, atoi(line.c_str() + tab + 1)));
        bool found = false;
        for (size_t k = 0; k < available.size(); ++k)
            if (!used[k] && !available[k].id.empty() && upper(available[k].id) == id) {
                used[k] = true;
                found = true;
                if (!available[k].label.empty() && !has_label(available[k].label)) out.push_back(make(available[k], w, true));
                break;
            }
        if (!found && unresolved) ++*unresolved;
    }
    size_t widest = out.size();
    for (size_t k = 0; k < out.size(); ++k)
        if (widest == out.size() || out[k].width > out[widest].width) widest = k;
    if (widest < out.size()) out[widest].width = 0;
    for (size_t k = 0; k < available.size(); ++k)
        if (!used[k] && !available[k].label.empty() && !has_label(available[k].label)) out.push_back(make(available[k], 110, false));
    return out;
}

std::vector<CustomColumn> columns_for_order(const std::vector<CustomColumn>& catalog, const std::string& order) {
    std::vector<CustomColumn> out;
    for (const auto& l : visible_labels(catalog, order))
        for (const auto& c : catalog)
            if (c.label == l) { out.push_back(c); break; }
    return out;
}

std::string toggle_column_order(const std::vector<CustomColumn>& catalog, const std::string& order, const std::string& label) {
    std::vector<std::string> v = visible_labels(catalog, order);
    const auto it = std::find(v.begin(), v.end(), label);
    if (it != v.end()) { if (v.size() > 1) v.erase(it); }
    else v.push_back(label);
    return join_labels(v);
}

std::string move_column_order(const std::vector<CustomColumn>& catalog, const std::string& order, int from, int slot) {
    std::vector<std::string> v = visible_labels(catalog, order);
    if (from < 0 || from >= (int)v.size()) return join_labels(v);
    const std::string l = v[from];
    v.erase(v.begin() + from);
    if (slot > from) --slot;
    slot = std::max(0, std::min(slot, (int)v.size()));
    v.insert(v.begin() + slot, l);
    return join_labels(v);
}

int column_drop_slot(const std::vector<HeaderColumn>& cols, int x) {
    for (size_t i = 0; i < cols.size(); ++i)
        if (x < cols[i].x + cols[i].w / 2) return (int)i;
    return (int)cols.size();
}

std::vector<CustomColumn> apply_column_widths(std::vector<CustomColumn> cols, const std::string& widths) {
    size_t i = 0;
    while (i < widths.size()) {
        size_t e = widths.find('\n', i);
        if (e == std::string::npos) e = widths.size();
        const std::string line = widths.substr(i, e - i);
        i = e + 1;
        const size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const int w = atoi(line.c_str() + tab + 1);
        if (w < 1) continue;
        for (auto& c : cols)
            if (c.label == line.substr(0, tab)) { c.width = std::max(24, std::min(1200, w)); break; }
    }
    return cols;
}

std::string set_column_width(const std::string& widths, const std::string& label, int width) {
    width = std::max(24, std::min(1200, width));
    std::string out;
    size_t i = 0;
    while (i < widths.size()) {
        size_t e = widths.find('\n', i);
        if (e == std::string::npos) e = widths.size();
        const std::string line = widths.substr(i, e - i);
        i = e + 1;
        const size_t tab = line.find('\t');
        if (tab == std::string::npos || line.substr(0, tab) == label) continue;
        out += line + "\n";
    }
    return out + label + "\t" + std::to_string(width) + "\n";
}

int column_resize_handle(const std::vector<HeaderColumn>& cols, int x, int grab) {
    for (size_t i = 0; i < cols.size(); ++i)
        if (std::abs(x - (cols[i].x + cols[i].w)) <= grab) return (int)i;
    return -1;
}

ColumnRef header_column_at(const std::vector<HeaderColumn>& cols, int x) {
    for (const auto& c : cols)
        if (c.w > 0 && x >= c.x && x < c.x + c.w) return c.col;
    return {};
}

const char* playlist_sort_format(PlaylistColumn c) {
    switch (c) {
    case PlaylistColumn::Album:
        return "[%album artist%]|[%date%]|[%album%]|$num(%discnumber%,3)|$num(%tracknumber%,4)";
    case PlaylistColumn::Title:  return "[%title%]";
    case PlaylistColumn::Rating: return "$num($if2(%navidrome_rating%,%rating%),1)";
    case PlaylistColumn::Length: return "$num(%length_seconds%,9)";
    default: return "";
    }
}

SortState next_sort(SortState cur, ColumnRef clicked) {
    if (clicked.kind == PlaylistColumn::None) return cur;
    if (cur.col == clicked) return { clicked, !cur.desc };
    return { clicked, clicked.kind == PlaylistColumn::Rating };
}

std::vector<std::string> unique_keys(const std::vector<std::string>& keys) {
    std::vector<std::string> u(keys);
    std::sort(u.begin(), u.end());
    u.erase(std::unique(u.begin(), u.end()), u.end());
    return u;
}

std::vector<int> collation_ranks_by(const std::vector<std::string>& keys, const std::vector<std::string>& unique,
                                    const std::function<int(size_t, size_t)>& cmp) {
    std::vector<size_t> order(unique.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        const int c = cmp(a, b);
        return c != 0 ? c < 0 : a < b;
    });
    std::vector<int> rank_of(unique.size());
    int rank = 0;
    for (size_t i = 0; i < order.size(); ++i) {
        if (i && cmp(order[i - 1], order[i]) != 0) ++rank;
        rank_of[order[i]] = rank;
    }
    std::vector<int> ranks(keys.size());
    for (size_t i = 0; i < keys.size(); ++i)
        ranks[i] = rank_of[std::lower_bound(unique.begin(), unique.end(), keys[i]) - unique.begin()];
    return ranks;
}

std::vector<int> folded_ranks(const std::vector<std::string>& keys) {
    const std::vector<std::string> u = unique_keys(keys);
    std::vector<std::string> folded(u);
    for (auto& k : folded)
        for (char& ch : k) ch = (char)std::tolower((unsigned char)ch);
    return collation_ranks_by(keys, u, [&](size_t a, size_t b) { return folded[a].compare(folded[b]); });
}

std::vector<size_t> sort_order(const std::vector<int>& ranks, bool desc) {
    std::vector<size_t> order(ranks.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        return desc ? ranks[b] < ranks[a] : ranks[a] < ranks[b];
    });
    return order;
}

int TreeRows::add(int parent, std::string label, int kind, int a, int b) {
    TreeItem it;
    it.label = std::move(label);
    it.kind = kind; it.a = a; it.b = b;
    it.depth = parent < 0 ? 0 : items[parent].depth + 1;
    items.push_back(std::move(it));
    const int idx = (int)items.size() - 1;
    if (parent < 0) roots.push_back(idx); else items[parent].children.push_back(idx);
    return idx;
}

void TreeRows::rebuild_rows() {
    rows.clear();
    std::function<void(int)> walk = [&](int i) {
        rows.push_back(i);
        if (items[i].expanded) for (int c : items[i].children) walk(c);
    };
    for (int r : roots) walk(r);
}

int TreeRows::row_of(int item) const {
    for (int r = 0; r < (int)rows.size(); ++r) if (rows[r] == item) return r;
    return -1;
}

bool TreeRows::toggle(int item) {
    if (item < 0 || item >= (int)items.size() || items[item].children.empty()) return false;
    items[item].expanded = !items[item].expanded;
    rebuild_rows();
    return true;
}

int TreeRows::parent_row(int row) const {
    if (row < 0 || row >= (int)rows.size()) return -1;
    const int depth = items[rows[row]].depth;
    for (int r = row - 1; r >= 0; --r) if (items[rows[r]].depth < depth) return r;
    return -1;
}

bool TreeRows::horizontal_key(int key, int row, int& select_row, int& toggle_item) const {
    select_row = toggle_item = -1;
    if ((key != ui::kKeyLeft && key != ui::kKeyRight) || row < 0 || row >= (int)rows.size()) return false;
    const int item = rows[row];
    const TreeItem& it = items[item];
    if (key == ui::kKeyRight) {
        if (it.children.empty()) return true;
        if (!it.expanded) toggle_item = item;
        else select_row = std::min(row + 1, (int)rows.size() - 1);
    } else {
        if (it.expanded) toggle_item = item;
        else select_row = parent_row(row);
    }
    return true;
}

int fixed_row_at(int y, int scroll, int row_h, int rows) {
    if (y < 0 || row_h <= 0) return -1;
    const int r = (y + scroll) / row_h;
    return r >= 0 && r < rows ? r : -1;
}

GridLayout album_grid(int client_w, int case_w, int case_h) {
    GridLayout g;
    if (case_w <= 0 || case_h <= 0) case_w = case_h = 1;
    g.cols = std::max(1, std::min(8, (client_w - g.margin * 2 + g.gutter) / (100 + g.gutter)));
    g.cellW = (client_w - g.margin * 2 - (g.cols - 1) * g.gutter) / g.cols;
    g.cellH = (g.cellW - 10) * case_h / case_w + 10 + 32;
    return g;
}

int GridLayout::content_height(int count) const {
    const int rows = (count + cols - 1) / cols;
    return margin * 2 + rows * (cellH + gutter);
}

int GridLayout::page(int view_h) const { return cols * std::max(1, view_h / (cellH + gutter)); }

int GridLayout::item_at(int x, int y, int count) const {
    const int gx = x - margin, gy = y - margin;
    if (gx < 0 || gy < 0) return -1;
    const int col = gx / (cellW + gutter), row = gy / (cellH + gutter);
    if (col >= cols) return -1;
    if (gx % (cellW + gutter) > cellW || gy % (cellH + gutter) > cellH) return -1;
    const int idx = row * cols + col;
    return idx < count ? idx : -1;
}

int GridLayout::reveal(int scroll, int idx, int view_h) const {
    if (idx < 0) return scroll;
    const int top = cell_y(idx), bottom = top + cellH;
    if (top < scroll) return std::max(0, top - margin);
    if (bottom > scroll + view_h) return bottom - view_h + margin;
    return scroll;
}

CoverFlow CoverFlow::fit(int w, int h) {
    CoverFlow f;
    f.size = std::min(h * 0.48f, w * 0.32f);
    f.cx = w * 0.5f;
    f.yMid = h * 0.38f;
    f.sideOff = f.size * 0.68f;
    f.spacing = f.size * 0.20f;
    return f;
}

FlowSlot CoverFlow::slot(float d) const {
    const float ad = std::fabs(d), t = std::min(ad, 1.0f), sign = d < 0 ? -1.0f : 1.0f;
    const float xc = cx + sign * (sideOff * t + spacing * std::max(ad - 1.0f, 0.0f));
    const float w = size * (1.0f - 0.62f * t);
    const float hOuter = size * (1.0f - 0.08f * t), hInner = size * (1.0f - 0.30f * t);
    FlowSlot s;
    s.x0 = xc - w / 2; s.x1 = xc + w / 2;
    s.h0 = d < 0 ? hOuter : hInner;
    s.h1 = d < 0 ? hInner : hOuter;
    return s;
}

bool coverflow_step(float& pos, int target) {
    const float diff = (float)target - pos;
    if (std::fabs(diff) < 0.004f) { pos = (float)target; return true; }
    pos += diff * 0.22f;
    return false;
}

}
