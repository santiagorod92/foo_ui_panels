#include "test.h"
#include "core/list_logic.h"
#include "core/ui_logic.h"
#include "ui/keys.h"
#include <cstdlib>

using namespace pui;

TEST("clamp_scroll / scroll_into_view") {
    CHECK_EQ(clamp_scroll(50, 300, 100), 50);
    CHECK_EQ(clamp_scroll(250, 300, 100), 200);
    CHECK_EQ(clamp_scroll(-5, 300, 100), 0);
    CHECK_EQ(clamp_scroll(30, 80, 100), 0);
    CHECK_EQ(scroll_into_view(100, 40, 60, 100), 40);
    CHECK_EQ(scroll_into_view(0, 120, 140, 100), 40);
    CHECK_EQ(scroll_into_view(50, 60, 80, 100), 50);
    CHECK_EQ(scroll_into_view(0, 120, 300, 100), 120);
}

TEST("scroll_thumb: size and position along the track") {
    CHECK(!scroll_thumb(0, 100, 100).visible);
    CHECK(!scroll_thumb(0, 500, 0).visible);
    ScrollThumb t = scroll_thumb(0, 400, 100);
    CHECK(t.visible); CHECK_EQ(t.h, 25); CHECK_EQ(t.y, 0);
    t = scroll_thumb(300, 400, 100);
    CHECK_EQ(t.y, 75);
    t = scroll_thumb(0, 100000, 100);
    CHECK_EQ(t.h, 20);
    t = scroll_thumb(999999, 400, 100);
    CHECK_EQ(t.y, 75);
}

TEST("ease_toward: approaches, then snaps") {
    bool settled = true;
    double v = ease_toward(0, 100, 0.2, 1.0, settled);
    CHECK_EQ(v, 20.0); CHECK(!settled);
    settled = true;
    v = ease_toward(99.5, 100, 0.2, 1.0, settled);
    CHECK_EQ(v, 100.0); CHECK(settled);
}

TEST("list_nav: arrows, pages, ends, nothing focused") {
    CHECK_EQ(list_nav(ui::kKeyDown, 3, 10, 4), 4);
    CHECK_EQ(list_nav(ui::kKeyUp, 3, 10, 4), 2);
    CHECK_EQ(list_nav(ui::kKeyUp, 0, 10, 4), 0);
    CHECK_EQ(list_nav(ui::kKeyDown, 9, 10, 4), 9);
    CHECK_EQ(list_nav(ui::kKeyPageDown, 8, 10, 4), 9);
    CHECK_EQ(list_nav(ui::kKeyPageUp, 2, 10, 4), 0);
    CHECK_EQ(list_nav(ui::kKeyHome, 5, 10, 4), 0);
    CHECK_EQ(list_nav(ui::kKeyEnd, 5, 10, 4), 9);
    CHECK_EQ(list_nav(ui::kKeyUp, -1, 10, 4), 0);
    CHECK_EQ(list_nav(ui::kKeyDown, -1, 10, 4), 0);
    CHECK_EQ(list_nav(ui::kKeyEnter, 3, 10, 4), -1);
    CHECK_EQ(list_nav(ui::kKeyDown, 0, 0, 4), -1);
}

TEST("grid_nav: rows, columns, nothing selected") {
    CHECK_EQ(grid_nav(ui::kKeyRight, 1, 10, 4, 8), 2);
    CHECK_EQ(grid_nav(ui::kKeyDown, 1, 10, 4, 8), 5);
    CHECK_EQ(grid_nav(ui::kKeyDown, 7, 10, 4, 8), 9);
    CHECK_EQ(grid_nav(ui::kKeyUp, 2, 10, 4, 8), 0);
    CHECK_EQ(grid_nav(ui::kKeyPageDown, 0, 10, 4, 8), 8);
    CHECK_EQ(grid_nav(ui::kKeyEnd, 0, 10, 4, 8), 9);
    CHECK_EQ(grid_nav(ui::kKeyRight, -1, 10, 4, 8), 0);
    CHECK_EQ(grid_nav(ui::kKeyDown, -1, 10, 4, 8), 0);
    CHECK_EQ(grid_nav(ui::kKeyLeft, -1, 10, 4, 8), 0);
    CHECK_EQ(grid_nav('A', 1, 10, 4, 8), -1);
    CHECK_EQ(grid_nav(ui::kKeyRight, 0, 0, 4, 8), -1);
}

TEST("typeahead: keys, prefix, search order") {
    CHECK(typeahead_key('Q', false));
    CHECK(typeahead_key('7', false));
    CHECK(!typeahead_key(' ', false));
    CHECK(typeahead_key(' ', true));
    CHECK(!typeahead_key(ui::kKeyUp, true));
    CHECK(starts_with_upper("Beatles", "BEA"));
    CHECK(!starts_with_upper("Be", "BEA"));
    CHECK(!starts_with_upper("Abba", "B"));
    std::vector<std::string> t = { "Abba", "Blur", "Beck", "Bjork" };
    auto match = [&](const std::string& p) { return [&, p](size_t i) { return starts_with_upper(t[i], p); }; };
    CHECK_EQ(typeahead_find(t.size(), 1, 1, match("B")), 2);
    CHECK_EQ(typeahead_find(t.size(), 3, 1, match("B")), 1);
    CHECK_EQ(typeahead_find(t.size(), 2, 2, match("BE")), 2);
    CHECK_EQ(typeahead_find(t.size(), 0, 1, match("Z")), -1);
    CHECK_EQ(typeahead_find(0, 0, 1, match("A")), -1);
}

TEST("GroupedRows: runs and layout") {
    auto r = GroupedRows::runs({ "a", "a", "b", "c", "c", "c" });
    CHECK_EQ(r.size(), (size_t)3);
    CHECK(r[0] == 2 && r[1] == 1 && r[2] == 3);
    CHECK(GroupedRows::runs({}).empty());

    GroupedRows L(40, 10);
    L.set_groups({ 2, 0, 3 });
    CHECK_EQ(L.count(), (size_t)5);
    CHECK_EQ(L.group_count(), (size_t)2);
    CHECK_EQ(L.content_height(), 2 * 40 + 5 * 10);
    CHECK_EQ(L.item_top(0), 40);
    CHECK_EQ(L.item_top(1), 50);
    CHECK_EQ(L.item_top(2), 100);
    CHECK_EQ(L.item_top(4), 120);
    CHECK_EQ(L.item_top(5), -1);
    CHECK_EQ(L.item_at(-1), -1);
    CHECK_EQ(L.item_at(10), -1);
    CHECK_EQ(L.item_at(45), 0);
    CHECK_EQ(L.item_at(59), 1);
    CHECK_EQ(L.item_at(70), -1);
    CHECK_EQ(L.item_at(105), 2);
    CHECK_EQ(L.item_at(129), 4);
    CHECK_EQ(L.item_at(130), -1);
    CHECK_EQ(L.group_at(0), (size_t)0);
    CHECK_EQ(L.group_at(59), (size_t)0);
    CHECK_EQ(L.group_at(60), (size_t)1);
    CHECK(L.is_group_first(0) && !L.is_group_first(1) && L.is_group_first(2));
    CHECK_EQ(L.header_first_item_at(-1), -1);
    CHECK_EQ(L.header_first_item_at(0), 0);
    CHECK_EQ(L.header_first_item_at(39), 0);
    CHECK_EQ(L.header_first_item_at(40), -1);
    CHECK_EQ(L.header_first_item_at(60), 2);
    CHECK_EQ(L.header_first_item_at(99), 2);
    CHECK_EQ(L.header_first_item_at(100), -1);
    CHECK_EQ(L.header_first_item_at(500), -1);
    GroupedRows flat(0, 10);
    flat.set_groups({ 4 });
    CHECK_EQ(flat.header_first_item_at(5), -1);
    GroupedRows none(40, 10);
    CHECK_EQ(none.header_first_item_at(5), -1);
}

TEST("GroupedRows: drop index and reveal") {
    GroupedRows L(40, 10);
    L.set_groups({ 2, 3 });
    CHECK_EQ(L.drop_index_at(-3), 0);
    CHECK_EQ(L.drop_index_at(20), 0);
    CHECK_EQ(L.drop_index_at(44), 0);
    CHECK_EQ(L.drop_index_at(45), 1);
    CHECK_EQ(L.drop_index_at(57), 2);
    CHECK_EQ(L.drop_index_at(70), 2);
    CHECK_EQ(L.drop_index_at(126), 5);
    CHECK_EQ(L.drop_index_at(500), 5);
    GroupedRows empty(40, 10);
    CHECK_EQ(empty.drop_index_at(10), 0);

    CHECK_EQ(L.reveal(200, 2, 50), 60);
    CHECK_EQ(L.reveal(200, 3, 50), 110);
    CHECK_EQ(L.reveal(0, 4, 50), 80);
    CHECK_EQ(L.reveal(40, 1, 50), 40);
    CHECK_EQ(L.reveal(7, 99, 50), 7);
}

TEST("list_scale: sizes follow the configured font, unset keeps them") {
    CHECK_EQ(list_scale(0, 12)(19), 19);
    CHECK_EQ(list_scale(12, 12)(46), 46);
    CHECK_EQ(list_scale(16, 12)(19), 25);
    CHECK_EQ(list_scale(16, 12)(46), 61);
    CHECK_EQ(list_scale(9, 12)(20), 15);
    CHECK_EQ(list_scale(200, 12)(10), 40);
    CHECK_EQ(list_scale(1, 12)(10), 5);
    const ListScale big = list_scale(24, 12);
    CHECK_EQ(star_strip(400, big).x, 400 - 100 - 56);
    const auto cols = playlist_header_columns(400, true, {}, big);
    CHECK(cols.back().col == PlaylistColumn::Length);
    CHECK_EQ(cols.back().x, 300); CHECK_EQ(cols.back().w, 100);
    CHECK_EQ(star_strip(400).x, 294);
}

TEST("star_at: the strip left of the duration") {
    const StarStrip s = star_strip(300);
    CHECK_EQ(s.x, 194); CHECK_EQ(s.w, 55);
    CHECK_EQ(star_at(s, 193), 0);
    CHECK_EQ(star_at(s, 194), 1);
    CHECK_EQ(star_at(s, 194 + 54), 5);
    CHECK_EQ(star_at(s, 194 + 55), 0);
    CHECK_EQ(star_at(s, 194 + 27), 3);
}

TEST("TreeRows: flatten, toggle, parent, Left/Right") {
    TreeRows t;
    const int a = t.add(-1, "A", 1), a1 = t.add(a, "A1", 2), a2 = t.add(a, "A2", 2);
    const int a1x = t.add(a1, "A1x", 3), b = t.add(-1, "B", 1);
    CHECK_EQ(t.items[a1x].depth, 2);
    t.rebuild_rows();
    CHECK_EQ(t.rows.size(), (size_t)2);
    CHECK(t.toggle(a));
    CHECK_EQ(t.rows.size(), (size_t)4);
    CHECK_EQ(t.row_of(a2), 2);
    CHECK_EQ(t.row_of(a1x), -1);
    CHECK(!t.toggle(a2));
    CHECK_EQ(t.parent_row(2), 0);
    CHECK_EQ(t.parent_row(0), -1);

    int sel, tog;
    CHECK(t.horizontal_key(ui::kKeyRight, 1, sel, tog));
    CHECK(tog == a1 && sel == -1);
    t.toggle(a1);
    CHECK(t.horizontal_key(ui::kKeyRight, 1, sel, tog));
    CHECK(sel == 2 && tog == -1);
    CHECK(t.horizontal_key(ui::kKeyLeft, 2, sel, tog));
    CHECK(sel == 1 && tog == -1);
    CHECK(t.horizontal_key(ui::kKeyLeft, 0, sel, tog));
    CHECK(tog == a && sel == -1);
    CHECK(t.horizontal_key(ui::kKeyRight, t.row_of(b), sel, tog));
    CHECK(sel == -1 && tog == -1);
    CHECK(!t.horizontal_key(ui::kKeyUp, 0, sel, tog));
    CHECK(!t.horizontal_key(ui::kKeyLeft, 99, sel, tog));

    CHECK_EQ(fixed_row_at(25, 0, 20, 4), 1);
    CHECK_EQ(fixed_row_at(25, 40, 20, 4), 3);
    CHECK_EQ(fixed_row_at(25, 60, 20, 4), -1);
    CHECK_EQ(fixed_row_at(-1, 0, 20, 4), -1);
}

TEST("album_grid: columns, hit testing, reveal") {
    GridLayout g = album_grid(430, 1, 1);
    CHECK_EQ(g.cols, 4);
    CHECK_EQ(g.cellW, (430 - 12 - 15) / 4);
    CHECK_EQ(g.cellH, 90 + 10 + 32);
    CHECK_EQ(album_grid(50, 1, 1).cols, 1);
    CHECK_EQ(album_grid(5000, 1, 1).cols, 8);
    CHECK_EQ(album_grid(430, 0, 0).cellH, g.cellH);
    CHECK_EQ(album_grid(430, 2, 1).cellH, 45 + 10 + 32);

    CHECK_EQ(g.cell_x(5), 6 + 105);
    CHECK_EQ(g.cell_y(5), 6 + 137);
    CHECK_EQ(g.item_at(10, 10, 10), 0);
    CHECK_EQ(g.item_at(6 + 105 + 1, 6 + 137 + 1, 10), 5);
    CHECK_EQ(g.item_at(6 + 102, 10, 10), -1);
    CHECK_EQ(g.item_at(3, 10, 10), -1);
    CHECK_EQ(g.item_at(10, 6 + 2 * 137 + 1, 10), 8);
    CHECK_EQ(g.item_at(6 + 3 * 105 + 1, 6 + 2 * 137 + 1, 10), -1);
    CHECK_EQ(g.content_height(10), 12 + 3 * 137);
    CHECK_EQ(g.page(300), 8);
    CHECK_EQ(g.page(10), 4);
    CHECK_EQ(g.reveal(500, 0, 200), 0);
    CHECK_EQ(g.reveal(0, 8, 200), 6 + 2 * 137 + 132 - 200 + 6);
    CHECK_EQ(g.reveal(5, 1, 200), 5);
}

TEST("cover flow: slots and glide") {
    CoverFlow f = CoverFlow::fit(400, 300);
    CHECK_EQ(f.size, 128.0f);
    FlowSlot c = f.slot(0);
    CHECK_EQ(c.x1 - c.x0, 128.0f);
    CHECK_EQ(c.h0, c.h1);
    FlowSlot l = f.slot(-1), r = f.slot(1);
    CHECK(l.x1 < c.x1 && r.x0 > c.x0);
    CHECK(l.h0 > l.h1 && r.h1 > r.h0);
    CHECK(f.slot(3).x0 > r.x0);

    float pos = 0;
    CHECK(!coverflow_step(pos, 4));
    CHECK(pos > 0 && pos < 4);
    for (int i = 0; i < 200 && !coverflow_step(pos, 4); ++i) {}
    CHECK_EQ(pos, 4.0f);
}

TEST("line_at: the last line already reached") {
    struct L { double t; };
    std::vector<L> ls = { { 1.0 }, { 2.0 }, { 5.0 } };
    CHECK_EQ(line_at(ls, 0.5), -1);
    CHECK_EQ(line_at(ls, 1.0), 0);
    CHECK_EQ(line_at(ls, 4.9), 1);
    CHECK_EQ(line_at(ls, 99.0), 2);
    CHECK_EQ(line_at(std::vector<L>{}, 1.0), -1);
}

TEST("album_view: filter and sort orders") {
    std::vector<AlbumKeys> all = {
        { "ABBA", "Waterloo", "1974", "2024-01-01" },
        { "Blur", "Parklife", "1994", "" },
        { "Blur", "Blur", "", "2025-03-01" },
        { "Cake", "Prolonging the Magic", "1998", "2023-05-05" },
    };
    std::vector<std::string> names;
    for (const auto& a : all) names.push_back(a.album);
    const std::vector<int> ranks = folded_ranks(names);
    auto v = album_view(all, AlbumSort::Artist, "", {});
    CHECK(v == std::vector<size_t>({ 0, 1, 2, 3 }));
    v = album_view(all, AlbumSort::Artist, "blur", {});
    CHECK(v == std::vector<size_t>({ 1, 2 }));
    v = album_view(all, AlbumSort::Album, "", ranks);
    CHECK(v == std::vector<size_t>({ 2, 1, 3, 0 }));
    v = album_view(all, AlbumSort::Year, "", {});
    CHECK(v == std::vector<size_t>({ 3, 1, 0, 2 }));
    v = album_view(all, AlbumSort::Added, "", {});
    CHECK(v == std::vector<size_t>({ 2, 0, 3, 1 }));
    CHECK(album_view(all, AlbumSort::Year, "zeppelin", {}).empty());
}

TEST("album_view: recently added mixes server and local dates") {
    CHECK(added_from_iso("2024-05-01T12:34:56.123456Z") == "2024-05-01 12:34:56.123456");
    CHECK(added_from_iso("2024-05-01T12:34:56Z") == "2024-05-01 12:34:56");
    CHECK(added_from_iso("").empty());
    std::vector<AlbumKeys> all = {
        { "ABBA", "Waterloo", "1974", added_from_iso("2023-02-01T08:00:00Z") },
        { "Blur", "Parklife", "1994", "2024-06-01 10:00:00" },
        { "Cake", "Fashion Nugget", "1996", added_from_iso("2024-06-01T09:00:00.5Z") },
        { "Dido", "No Angel", "1999", "" },
        { "Eels", "Beautiful Freak", "1996", added_from_iso("2024-06-01T09:00:00.57Z") },
    };
    CHECK(album_view(all, AlbumSort::Added, "", {}) == std::vector<size_t>({ 1, 4, 2, 0, 3 }));
}

TEST("album_view: decade sort keeps artist order inside a decade") {
    std::vector<AlbumKeys> all = {
        { "ABBA", "Waterloo", "1974", "" },
        { "Blur", "Parklife", "1994", "" },
        { "Blur", "Blur", "", "" },
        { "Cake", "Fashion Nugget", "1996", "" },
        { "Cake", "Motorcade of Generosity", "1994", "" },
        { "Kraftwerk", "Autobahn", "1974", "" },
    };
    auto v = album_view(all, AlbumSort::Decade, "", {});
    CHECK(v == std::vector<size_t>({ 1, 3, 4, 0, 5, 2 }));
    v = album_view(all, AlbumSort::Decade, "cake", {});
    CHECK(v == std::vector<size_t>({ 3, 4 }));
}

TEST("playlist header: columns follow the row layout") {
    auto cols = playlist_header_columns(400, true);
    CHECK_EQ(cols.size(), (size_t)4);
    CHECK(cols[0].col == PlaylistColumn::Album);  CHECK_EQ(cols[0].x, 0);   CHECK_EQ(cols[0].w, 64);
    CHECK(cols[1].col == PlaylistColumn::Title);  CHECK_EQ(cols[1].x, 64);
    CHECK(cols[2].col == PlaylistColumn::Rating); CHECK_EQ(cols[2].x, star_strip(400).x - 4);
    CHECK(cols[3].col == PlaylistColumn::Length); CHECK_EQ(cols[3].x, 350); CHECK_EQ(cols[3].w, 50);
    CHECK(header_column_at(cols, 10) == PlaylistColumn::Album);
    CHECK(header_column_at(cols, 200) == PlaylistColumn::Title);
    CHECK(header_column_at(cols, 300) == PlaylistColumn::Rating);
    CHECK(header_column_at(cols, 399) == PlaylistColumn::Length);
    CHECK(header_column_at(cols, 400) == PlaylistColumn::None);
    cols = playlist_header_columns(400, false);
    CHECK_EQ(cols.size(), (size_t)3);
    CHECK_EQ(cols[1].w, 350 - 64);
    cols = playlist_header_columns(20, true);
    for (const auto& c : cols) CHECK(c.w >= 0);
}

TEST("playlist sort: click toggles, rating starts descending") {
    SortState s;
    s = next_sort(s, PlaylistColumn::Title);  CHECK(s.col == PlaylistColumn::Title); CHECK(!s.desc);
    s = next_sort(s, PlaylistColumn::Title);  CHECK(s.desc);
    s = next_sort(s, PlaylistColumn::Rating); CHECK(s.col == PlaylistColumn::Rating); CHECK(s.desc);
    s = next_sort(s, PlaylistColumn::None);   CHECK(s.col == PlaylistColumn::Rating);
    CHECK(std::string(playlist_sort_format(PlaylistColumn::Length)).find("length_seconds") != std::string::npos);
    CHECK_EQ(std::string(playlist_sort_format(PlaylistColumn::None)), std::string());
}

TEST("sort_order: stable by rank, both directions") {
    std::vector<std::string> k = { "b", "A", "a", "C", "b" };
    const std::vector<int> r = folded_ranks(k);
    CHECK(r[0] == r[4]);
    CHECK(r[1] == r[2]);
    CHECK(sort_order(r, false) == (std::vector<size_t>{ 1, 2, 0, 4, 3 }));
    CHECK(sort_order(r, true) == (std::vector<size_t>{ 3, 0, 4, 1, 2 }));
    CHECK(sort_order({}, false).empty());
}

TEST("collation ranks: the platform compare decides, equal compares share a rank") {
    const std::vector<std::string> k = { "item10", "item9", "Item9", "item10" };
    const std::vector<std::string> u = unique_keys(k);
    CHECK(u == (std::vector<std::string>{ "Item9", "item10", "item9" }));
    auto num = [&](size_t i) { return std::atoi(u[i].c_str() + 4); };
    const std::vector<int> r = collation_ranks_by(k, u, [&](size_t a, size_t b) { return num(a) - num(b); });
    CHECK(r == (std::vector<int>{ 1, 0, 0, 1 }));
    CHECK(sort_order(r, false) == (std::vector<size_t>{ 1, 2, 0, 3 }));
}

TEST("custom playlist columns: label|format|width|align") {
    CustomColumn c;
    CHECK(parse_custom_column("Bitrate | %bitrate% kbps | 70 | right", c));
    CHECK_EQ(c.label, std::string("Bitrate"));
    CHECK_EQ(c.format, std::string("%bitrate% kbps"));
    CHECK_EQ(c.width, 70);
    CHECK(c.right);
    CHECK(parse_custom_column("Codec|%codec%", c));
    CHECK_EQ(c.width, 60);
    CHECK(!c.right);
    CHECK(parse_custom_column("Mix|$if(%a%,x|y)|left", c));
    CHECK_EQ(c.format, std::string("$if(%a%,x|y)"));
    CHECK(parse_custom_column("Rate|%samplerate%|5", c));
    CHECK_EQ(c.width, 16);
    CHECK(parse_custom_column("Tiny|80", c));
    CHECK_EQ(c.format, std::string("80"));
    CHECK(!parse_custom_column("Nothing", c));
    CHECK(!parse_custom_column("Empty|", c));
}

TEST("playlist header: custom columns sit between the title and the rating") {
    std::vector<CustomColumn> custom = { { "Codec", "%codec%", 50, false }, { "Bitrate", "%bitrate%", 60, true } };
    auto cols = playlist_header_columns(400, true, custom);
    CHECK_EQ(cols.size(), (size_t)6);
    const int ratingX = star_strip(400).x - 4;
    CHECK(cols[2].col == ColumnRef(PlaylistColumn::Custom, 0)); CHECK_EQ(cols[2].x, ratingX - 110); CHECK_EQ(cols[2].w, 50);
    CHECK(cols[3].col == ColumnRef(PlaylistColumn::Custom, 1)); CHECK_EQ(cols[3].x, ratingX - 60);
    CHECK_EQ(cols[3].label, std::string("Bitrate"));
    CHECK_EQ(cols[1].x + cols[1].w, cols[2].x);
    CHECK(header_column_at(cols, ratingX - 30) == ColumnRef(PlaylistColumn::Custom, 1));
    cols = playlist_header_columns(260, true, custom);
    CHECK_EQ(cols.size(), (size_t)4);
    CHECK(cols[1].w >= 60);
    SortState s = next_sort({}, ColumnRef(PlaylistColumn::Custom, 1));
    CHECK(s.col == ColumnRef(PlaylistColumn::Custom, 1)); CHECK(!s.desc);
    s = next_sort(s, ColumnRef(PlaylistColumn::Custom, 0));
    CHECK(s.col.custom == 0); CHECK(!s.desc);
}

TEST("table playlist: columns run left to right and one flexible column takes the rest") {
    CustomColumn c;
    CHECK(parse_custom_column("Title|[%title%]|*", c));
    CHECK_EQ(c.width, 0); CHECK_EQ(c.format, std::string("[%title%]"));
    CHECK(parse_custom_column("Length|%length%|70|right", c));
    CHECK_EQ(c.width, 70); CHECK(c.right);
    std::vector<CustomColumn> cols = { { "#", "%tracknumber%", 40, true }, { "Title", "%title%", 0, false },
                                       { "Time", "%length%", 70, true } };
    auto v = table_columns(500, cols);
    CHECK_EQ(v.size(), (size_t)3);
    CHECK_EQ(v[0].x, 0);   CHECK_EQ(v[0].w, 40);
    CHECK_EQ(v[1].x, 40);  CHECK_EQ(v[1].w, 390);
    CHECK_EQ(v[2].x, 430); CHECK_EQ(v[2].w, 70);
    CHECK(v[1].col == ColumnRef(PlaylistColumn::Custom, 1));
    CHECK(header_column_at(v, 450) == ColumnRef(PlaylistColumn::Custom, 2));
    v = table_columns(100, cols);
    CHECK_EQ(v[1].w, 60);
    CHECK_EQ(v.back().x + v.back().w, 100);
    CHECK(table_columns(0, cols).empty());
}

TEST("table playlist: column visibility and order") {
    std::vector<CustomColumn> cat = { { "#", "%tracknumber%", 40, true, true }, { "Artist", "%artist%", 100, false, true },
                                      { "Title", "%title%", 0, false, true }, { "Genre", "%genre%", 80, false, false } };
    auto labels = [](const std::vector<CustomColumn>& v) { std::string s; for (auto& c : v) s += c.label + ","; return s; };
    CHECK_EQ(labels(columns_for_order(cat, "")), std::string("#,Artist,Title,"));
    std::string o = toggle_column_order(cat, "", "Genre");
    CHECK_EQ(labels(columns_for_order(cat, o)), std::string("#,Artist,Title,Genre,"));
    o = toggle_column_order(cat, o, "Artist");
    CHECK_EQ(labels(columns_for_order(cat, o)), std::string("#,Title,Genre,"));
    o = move_column_order(cat, o, 2, 0);
    CHECK_EQ(labels(columns_for_order(cat, o)), std::string("Genre,#,Title,"));
    o = move_column_order(cat, o, 0, 3);
    CHECK_EQ(labels(columns_for_order(cat, o)), std::string("#,Title,Genre,"));
    o = move_column_order(cat, o, 0, 1);
    CHECK_EQ(labels(columns_for_order(cat, o)), std::string("#,Title,Genre,"));
    CHECK_EQ(labels(columns_for_order(cat, "Nope\nTitle\nTitle")), std::string("Title,"));
    std::string last = toggle_column_order(cat, "Title", "Title");
    CHECK_EQ(labels(columns_for_order(cat, last)), std::string("Title,"));
    auto cols = table_columns(500, columns_for_order(cat, ""));
    CHECK_EQ(column_drop_slot(cols, 5), 0);
    CHECK_EQ(column_drop_slot(cols, 30), 1);
    CHECK_EQ(column_drop_slot(cols, 480), 3);
}

TEST("table playlist: columns imported from the default UI playlist") {
    std::vector<ProviderColumn> all = {
        { "aaaaaaaa-0000-0000-0000-000000000001", "Artist", "[%artist%]", "", false },
        { "AAAAAAAA-0000-0000-0000-000000000002", "Title", "[%title%]", "%title%", false },
        { "AAAAAAAA-0000-0000-0000-000000000003", "Duration", "[%length%]", "", true },
        { "AAAAAAAA-0000-0000-0000-000000000004", "Genre", "[%genre%]", "", false },
        { "AAAAAAAA-0000-0000-0000-000000000005", "", "x", "", false } };
    const std::string cfg = "AAAAAAAA-0000-0000-0000-000000000003\t70\nAAAAAAAA-0000-0000-0000-000000000001\t200\n"
                            "AAAAAAAA-0000-0000-0000-000000000002\t350\nFFFFFFFF-0000-0000-0000-000000000009\t90\nbad line\n";
    size_t unresolved = 0;
    auto v = default_ui_columns(cfg, all, &unresolved);
    CHECK_EQ(unresolved, (size_t)1);
    CHECK_EQ(v.size(), (size_t)4);
    CHECK_EQ(v[0].label, std::string("Duration")); CHECK(v[0].right); CHECK(v[0].shown); CHECK_EQ(v[0].width, 70);
    CHECK_EQ(v[1].label, std::string("Artist"));   CHECK_EQ(v[1].width, 200);
    CHECK_EQ(v[2].label, std::string("Title"));    CHECK_EQ(v[2].width, 0); CHECK_EQ(v[2].sort, std::string("%title%"));
    CHECK_EQ(v[3].label, std::string("Genre"));    CHECK(!v[3].shown);
    CHECK(default_ui_columns("", all).front().shown == false);
    CHECK(default_ui_columns("", {}).empty());
}

TEST("table playlist: column resize") {
    std::vector<CustomColumn> cols = { { "A", "%a%", 50, false }, { "B", "%b%", 0, false }, { "C", "%c%", 70, true } };
    auto laid = table_columns(300, cols);
    CHECK_EQ(column_resize_handle(laid, 50), 0);
    CHECK_EQ(column_resize_handle(laid, 53), 0);
    CHECK_EQ(column_resize_handle(laid, 60), -1);
    CHECK_EQ(column_resize_handle(laid, 230), 1);
    CHECK_EQ(column_resize_handle(laid, 300), 2);
    std::string w = set_column_width("", "A", 80);
    w = set_column_width(w, "B", 10);
    w = set_column_width(w, "A", 90);
    auto out = apply_column_widths(cols, w);
    CHECK_EQ(out[0].width, 90);
    CHECK_EQ(out[1].width, 24);
    CHECK_EQ(out[2].width, 70);
    auto untouched = apply_column_widths(cols, "A\tx\nZ\t99\n");
    CHECK_EQ(untouched.size(), (size_t)3);
    CHECK_EQ(untouched[0].width, 50);
}
