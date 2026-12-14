#include "test.h"
#include "core/playlist_manager_logic.h"

using namespace pui;

TEST("format_playlist_duration: minutes, hours, days, weeks") {
    CHECK_EQ(format_playlist_duration(0), std::string("0:00"));
    CHECK_EQ(format_playlist_duration(22), std::string("0:22"));
    CHECK_EQ(format_playlist_duration(279), std::string("4:39"));
    CHECK_EQ(format_playlist_duration(3169), std::string("52:49"));
    CHECK_EQ(format_playlist_duration(3828), std::string("1:03:48"));
    CHECK_EQ(format_playlist_duration(86400 + 5 * 3600 + 51 * 60 + 7), std::string("1d 5:51:07"));
    CHECK_EQ(format_playlist_duration(2 * 86400 + 21 * 3600 + 5 * 60 + 9), std::string("2d 21:05:09"));
    CHECK_EQ(format_playlist_duration(4 * 7 * 86400 + 2 * 86400 + 3600), std::string("4wk 2d 1:00:00"));
}

TEST("format_playlist_duration: bad input and rounding") {
    CHECK_EQ(format_playlist_duration(-5), std::string("0:00"));
    CHECK_EQ(format_playlist_duration(0.4), std::string("0:00"));
    CHECK_EQ(format_playlist_duration(59.6), std::string("1:00"));
    CHECK_EQ(format_playlist_duration(1.0 / 0.0), std::string("0:00"));
}

TEST("format_file_size: bytes through terabytes") {
    CHECK_EQ(format_file_size(0), std::string("0 B"));
    CHECK_EQ(format_file_size(1023), std::string("1023 B"));
    CHECK_EQ(format_file_size(1024), std::string("1.0 KB"));
    CHECK_EQ(format_file_size(1536), std::string("1.5 KB"));
    CHECK_EQ(format_file_size(5ULL * 1024 * 1024 * 1024 + 214748365ULL), std::string("5.2 GB"));
    CHECK_EQ(format_file_size(3ULL * 1024 * 1024 * 1024 * 1024), std::string("3.0 TB"));
}

TEST("manager_layout: columns fill the width, name keeps a minimum") {
    ManagerLayout l = manager_layout(400);
    CHECK_EQ(l.name_x, 0);
    CHECK_EQ(l.items_x, l.name_w);
    CHECK_EQ(l.dur_x, l.items_x + l.items_w);
    CHECK_EQ(l.size_x, l.dur_x + l.dur_w);
    CHECK_EQ(l.size_x + l.size_w, 400);
    l = manager_layout(50);
    CHECK_EQ(l.name_w, 60);
    CHECK_EQ(l.list_h(300), 300 - l.header_h - l.toolbar_h);
    CHECK_EQ(l.list_h(10), 0);
    CHECK_EQ(l.toolbar_top(300), 300 - l.toolbar_h);
}

TEST("manager_toolbar: three buttons, right-aligned, hit-tested") {
    const ManagerLayout l = manager_layout(300);
    const ToolbarButtons t = manager_toolbar(300, 200, l);
    CHECK(t.plus_x < t.minus_x);
    CHECK(t.minus_x < t.more_x);
    CHECK(t.more_x + t.w <= 300);
    CHECK(t.y >= l.toolbar_top(200));
    CHECK(t.y + t.h <= 200);
    CHECK(toolbar_hit(t, t.plus_x + 2, t.y + 2) == ToolbarHit::Plus);
    CHECK(toolbar_hit(t, t.minus_x + 2, t.y + 2) == ToolbarHit::Minus);
    CHECK(toolbar_hit(t, t.more_x + t.w - 1, t.y + t.h - 1) == ToolbarHit::More);
    CHECK(toolbar_hit(t, t.plus_x - 3, t.y + 2) == ToolbarHit::None);
    CHECK(toolbar_hit(t, t.plus_x + 2, t.y - 1) == ToolbarHit::None);
    CHECK(toolbar_hit(t, t.more_x + t.w, t.y + 2) == ToolbarHit::None);
    const ToolbarButtons narrow = manager_toolbar(60, 200, manager_layout(60));
    CHECK(narrow.group_x >= 4);
}

TEST("manager_menu_enabled: selection, locks, recycler, autoplaylist") {
    ManagerMenuState s;
    ManagerMenuEnabled e = manager_menu_enabled(s);
    CHECK(!e.rename); CHECK(!e.remove); CHECK(!e.restore); CHECK(!e.save); CHECK(!e.edit_autoplaylist);
    s.has_selection = true;
    e = manager_menu_enabled(s);
    CHECK(e.rename); CHECK(e.remove); CHECK(e.save); CHECK(!e.edit_autoplaylist);
    s.rename_locked = true;
    e = manager_menu_enabled(s);
    CHECK(!e.rename); CHECK(e.remove);
    s.rename_locked = false; s.remove_locked = true; s.selection_is_autoplaylist = true; s.recycler_count = 2;
    e = manager_menu_enabled(s);
    CHECK(e.rename); CHECK(!e.remove); CHECK(e.restore); CHECK(e.edit_autoplaylist);
}

TEST("manager widths: format/parse round trip and malformed input") {
    ManagerWidths w; w.items = 50; w.duration = 110; w.size = 70;
    const ManagerWidths r = parse_manager_widths(format_manager_widths(w));
    CHECK_EQ(r.items, 50); CHECK_EQ(r.duration, 110); CHECK_EQ(r.size, 70);
    for (const char* bad : { "", "1,2", "a,b,c", "10,20,30,40", "10,,30", "-5,20,30", "10 ,20,30" }) {
        const ManagerWidths d = parse_manager_widths(bad);
        CHECK_EQ(d.items, 64); CHECK_EQ(d.duration, 96); CHECK_EQ(d.size, 84);
    }
}

TEST("manager widths: clamping keeps columns usable and Name at its minimum") {
    ManagerWidths w; w.items = 5; w.duration = 500; w.size = 500;
    ManagerWidths c = clamp_manager_widths(w, 400);
    CHECK(c.items >= 36);
    CHECK(c.duration >= 36 && c.size >= 36);
    CHECK(c.items + c.duration + c.size + 60 <= 400);
    const ManagerLayout l = manager_layout(400, w);
    CHECK(l.name_w >= 60);
    CHECK_EQ(l.size_x + l.size_w, 400);
    c = clamp_manager_widths(ManagerWidths{}, 1000);
    CHECK_EQ(c.items, 64); CHECK_EQ(c.duration, 96); CHECK_EQ(c.size, 84);
}

TEST("manager resize: separator drag widens leftwards, respects min and Name") {
    const ManagerWidths w;
    ManagerWidths r = resize_manager_column(w, ManagerColumn::Duration, w.duration, -20, 600);
    CHECK_EQ(r.duration, 116); CHECK_EQ(r.items, 64); CHECK_EQ(r.size, 84);
    r = resize_manager_column(w, ManagerColumn::Duration, w.duration, 30, 600);
    CHECK_EQ(r.duration, 66);
    r = resize_manager_column(w, ManagerColumn::Items, w.items, 500, 600);
    CHECK_EQ(r.items, 36);
    r = resize_manager_column(w, ManagerColumn::Size, w.size, -1000, 400);
    CHECK_EQ(r.size, 400 - 60 - w.items - w.duration);
    CHECK(manager_layout(400, r).name_w >= 60);
}

TEST("separator_at: finds each column's left edge within the slop") {
    const ManagerLayout l = manager_layout(500);
    CHECK(separator_at(l, l.items_x) == ManagerColumn::Items);
    CHECK(separator_at(l, l.dur_x + 3) == ManagerColumn::Duration);
    CHECK(separator_at(l, l.size_x - 4) == ManagerColumn::Size);
    CHECK(separator_at(l, l.items_x - 20) == ManagerColumn::None);
    CHECK(separator_at(l, 5) == ManagerColumn::None);
}

TEST("manager columns: toggle, format/parse, unknown input shows everything") {
    ManagerColumns c;
    CHECK(c.items && c.duration && c.size);
    c = toggle_manager_column(c, ManagerColumn::Duration);
    CHECK(c.items && !c.duration && c.size);
    CHECK_EQ(format_manager_columns(c), std::string("items,size"));
    const ManagerColumns r = parse_manager_columns("items,size");
    CHECK(r.items && !r.duration && r.size);
    const ManagerColumns none = parse_manager_columns(format_manager_columns(ManagerColumns{ false, false, false }));
    CHECK(!none.items && !none.duration && !none.size);
    CHECK_EQ(format_manager_columns(ManagerColumns{ false, false, false }), std::string("none"));
    for (const char* all : { "", "bogus", "items,wat", "items,,size" }) {
        const ManagerColumns d = parse_manager_columns(all);
        CHECK(d.items && d.duration && d.size);
    }
    CHECK(manager_column_shown(c, ManagerColumn::None));
    CHECK(!manager_column_shown(c, ManagerColumn::Duration));
    c = toggle_manager_column(c, ManagerColumn::None);
    CHECK(c.items && !c.duration && c.size);
}

TEST("manager layout with hidden columns: no width, Name takes the room, neighbours stay put") {
    const ManagerWidths w;
    ManagerColumns shown;
    shown.duration = false;
    ManagerLayout l = manager_layout(500, w, shown);
    CHECK_EQ(l.dur_w, 0);
    CHECK_EQ(l.items_w, 64);
    CHECK_EQ(l.size_w, 84);
    CHECK_EQ(l.size_x + l.size_w, 500);
    CHECK_EQ(l.dur_x, l.size_x);
    CHECK_EQ(l.name_w, 500 - 64 - 84);
    l = manager_layout(500, w, ManagerColumns{ false, false, false });
    CHECK_EQ(l.name_w, 500);
    CHECK(separator_at(l, 500) == ManagerColumn::None);
}

TEST("separator_at ignores hidden columns even where they share a position") {
    ManagerColumns shown;
    shown.items = false;
    const ManagerLayout l = manager_layout(500, ManagerWidths{}, shown);
    CHECK_EQ(l.items_x, l.dur_x);
    CHECK(separator_at(l, l.dur_x) == ManagerColumn::Duration);
    CHECK(separator_at(l, l.size_x) == ManagerColumn::Size);
}

TEST("manager widths with hidden columns: they do not squeeze Name, and keep their width") {
    ManagerWidths w; w.items = 300; w.duration = 300; w.size = 300;
    ManagerColumns shown; shown.size = false;
    const ManagerWidths c = clamp_manager_widths(w, 500, shown);
    CHECK_EQ(c.items + c.duration + 60, 500);  // only the shown columns are squeezed
    CHECK_EQ(c.items, 300);
    CHECK_EQ(c.duration, 140);
    CHECK_EQ(c.size, 300);                     // the hidden one keeps its width
    const ManagerWidths r = resize_manager_column(ManagerWidths{}, ManagerColumn::Duration, 96, -1000, 400, shown);
    CHECK_EQ(r.duration, 400 - 60 - 64);       // the hidden Total Size column's 84 is not subtracted
}
