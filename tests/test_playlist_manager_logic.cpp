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

TEST("estimate_menu_height: grows with items and separators") {
    CHECK(estimate_menu_height(2, 0) < estimate_menu_height(3, 0));
    CHECK(estimate_menu_height(3, 1) > estimate_menu_height(3, 0));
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
