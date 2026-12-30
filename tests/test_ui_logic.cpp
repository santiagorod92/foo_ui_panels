#include "test.h"
#include "core/ui_logic.h"
#include <cstring>

using namespace pui;

TEST("WheelAccumulator: small Windows wheel deltas add up to whole steps") {
    WheelAccumulator w;
    CHECK_EQ(w.take(120), 1);
    CHECK_EQ(w.take(-240), -2);
    CHECK_EQ(w.take(40), 0);
    CHECK_EQ(w.take(40), 0);
    CHECK_EQ(w.take(40), 1);
    CHECK_EQ(w.take(100), 0);
    CHECK_EQ(w.take(-100), 0);
    CHECK_EQ(w.take(-20), -1);
}

TEST("zoom_step: presets up and down, clamped at the ends") {
    CHECK_EQ(zoom_step(100, +1), 110);
    CHECK_EQ(zoom_step(100, -1), 90);
    CHECK_EQ(zoom_step(130, +1), 150);
    CHECK_EQ(zoom_step(130, -1), 125);
    CHECK_EQ(zoom_step(300, +1), 300);
    CHECK_EQ(zoom_step(75, -1), 75);
    CHECK_EQ(zoom_step(60, -1), 60);
    CHECK_EQ(zoom_step(100, 0), 100);
}

TEST("zoom_factor_for: automatic follows the system dpi") {
    CHECK_EQ(zoom_factor_for(0, 96), 1.0);
    CHECK_EQ(zoom_factor_for(0, 144), 1.5);
    CHECK_EQ(zoom_factor_for(0, 0), 1.0);
    CHECK_EQ(zoom_factor_for(125, 144), 1.25);
    CHECK_EQ(zoom_factor_for(1000, 96), 4.0);
}

TEST("to_device / to_logical round-trip without overshooting the edge") {
    CHECK_EQ(to_device(100, 1.5), 150);
    CHECK_EQ(to_logical(150, 1.5), 100);
    CHECK_EQ(to_logical(149, 1.5), 99);
    CHECK_EQ(to_device(7, 1.25), 9);
    CHECK_EQ(to_logical(5, 1.0), 5);
}

TEST("split_actions: semicolons, whitespace, empties") {
    auto a = split_actions(" PVAR:SET:a:1 ; WINDOWSIZE:430:172:RIGHT:TOP;;  ");
    CHECK_EQ(a.size(), (size_t)2);
    CHECK_EQ(a[0], std::string("PVAR:SET:a:1"));
    CHECK_EQ(a[1], std::string("WINDOWSIZE:430:172:RIGHT:TOP"));
    CHECK(split_actions("").empty());
    auto one = split_actions("Next");
    CHECK(one.size() == 1 && one[0] == "Next");
}

TEST("parse_anchor: separators and case") {
    std::string h, v;
    parse_anchor("right top", h, v);
    CHECK_EQ(h, std::string("RIGHT")); CHECK_EQ(v, std::string("TOP"));
    parse_anchor("CENTER:BOTTOM", h, v);
    CHECK_EQ(h, std::string("CENTER")); CHECK_EQ(v, std::string("BOTTOM"));
    parse_anchor("", h, v);
    CHECK(h.empty() && v.empty());
}

TEST("name_hash128: deterministic, distinct names differ") {
    uint8_t a[16], b[16], c[16];
    name_hash128("Mini mode", a);
    name_hash128("Mini mode", b);
    name_hash128("Mini mode ", c);
    CHECK(memcmp(a, b, 16) == 0);
    CHECK(memcmp(a, c, 16) != 0);
}

TEST("mini_mode_plan: enter, leave, nothing to do") {
    MiniPlan p = mini_mode_plan(950, 750, 430, 172, 0, 0);
    CHECK(p.act && p.enter && p.w == 430 && p.h == 172);
    p = mini_mode_plan(430, 172, 430, 172, 950, 750);
    CHECK(p.act && !p.enter && p.w == 950 && p.h == 750);
    CHECK(!mini_mode_plan(430, 172, 430, 172, 0, 0).act);
    CHECK(!mini_mode_plan(430, 172, 430, 172, 430, 172).act);
    CHECK(!mini_mode_plan(950, 750, 0, 0, 0, 0).act);
}

TEST("skin_size_plan: once per skin and size") {
    SkinSizePlan p = skin_size_plan("/skins/np", { 286, 426 }, "");
    CHECK(p.act && p.w == 286 && p.h == 426);
    CHECK(!skin_size_plan("/skins/np", { 286, 426 }, p.stamp).act);
    CHECK(skin_size_plan("/skins/np", { 300, 426 }, p.stamp).act);
    CHECK(skin_size_plan("/skins/other", { 286, 426 }, p.stamp).act);
    CHECK(!skin_size_plan("/skins/np", {}, "").act);
    CHECK(!skin_size_plan("/skins/np", { 0, 426 }, "").act);
    CHECK(!skin_size_plan("", { 286, 426 }, "").act);
}

TEST("filter_matches: every word, case-insensitive") {
    CHECK(filter_matches("", "anything"));
    CHECK(filter_matches("pink", "Pink Floyd|The Wall"));
    CHECK(filter_matches("wall PINK", "Pink Floyd|The Wall"));
    CHECK(!filter_matches("pink zeppelin", "Pink Floyd|The Wall"));
    CHECK(filter_matches("  floyd  ", "Pink Floyd"));
}

TEST("album_sort_from / album_sort_name round-trip") {
    for (AlbumSort s : { AlbumSort::Artist, AlbumSort::Album, AlbumSort::Year, AlbumSort::Decade, AlbumSort::Added })
        CHECK(album_sort_from(album_sort_name(s)) == s);
    CHECK(album_sort_from("") == AlbumSort::Artist);
    CHECK(album_sort_from("YEAR") == AlbumSort::Year);
}

TEST("format_time / seek helpers") {
    CHECK_EQ(format_time(0), std::string("0:00"));
    CHECK_EQ(format_time(5.9), std::string("0:05"));
    CHECK_EQ(format_time(83), std::string("1:23"));
    CHECK_EQ(format_time(3723), std::string("1:02:03"));
    CHECK_EQ(format_time(-3), std::string("0:00"));
    CHECK_EQ(seek_position_at(50, 100, 200.0), 100.0);
    CHECK_EQ(seek_position_at(-10, 100, 200.0), 0.0);
    CHECK_EQ(seek_position_at(150, 100, 200.0), 200.0);
    CHECK_EQ(seek_position_at(50, 0, 200.0), 0.0);
    CHECK_EQ(seek_by(10, 200, -5), 5.0);
    CHECK_EQ(seek_by(3, 200, -5), 0.0);
    CHECK_EQ(seek_by(198, 200, 5), 200.0);
    CHECK_EQ(seek_by(10, 0, 5), 0.0);
    CHECK_EQ(seek_tooltip(83, 296), std::string("1:23 / 4:56"));
    CHECK_EQ(seek_tooltip(10, 0), std::string());
}

TEST("volume_label") {
    CHECK_EQ(volume_label(-100.0f), std::string("Muted"));
    CHECK_EQ(volume_label(0.0f), std::string("0 dB"));
    CHECK_EQ(volume_label(-6.0f), std::string("-6.0 dB"));
    CHECK_EQ(volume_label(-12.34f), std::string("-12.3 dB"));
}

TEST("volume_step: 2.5 dB per step, clamped") {
    CHECK_EQ(volume_step(-10.0f, 1), -7.5f);
    CHECK_EQ(volume_step(-10.0f, -2), -15.0f);
    CHECK_EQ(volume_step(-1.0f, 1), 0.0f);
    CHECK_EQ(volume_step(-99.0f, -1), -100.0f);
}

TEST("wheel_steps: whole notches pass through, fractions accumulate, reversal resets") {
    float acc = 0;
    CHECK_EQ(wheel_steps(acc, 2.0f), 2);
    CHECK_EQ(wheel_steps(acc, 0.4f), 0);
    CHECK_EQ(wheel_steps(acc, 0.4f), 0);
    CHECK_EQ(wheel_steps(acc, 0.4f), 1);
    CHECK_EQ(wheel_steps(acc, -0.5f), 0);
    CHECK_EQ(wheel_steps(acc, -0.6f), -1);
    CHECK_EQ(wheel_steps(acc, -3.0f), -3);
}

TEST("folder_picker_start: skip the wizard's own folder") {
    CHECK_EQ(folder_picker_start("", "/p/skins"), std::string());
    CHECK_EQ(folder_picker_start("/p/skins", "/p/skins"), std::string());
    CHECK_EQ(folder_picker_start("/p/skins/Playlist", "/p/skins"), std::string());
    CHECK_EQ(folder_picker_start("C:\\p\\skins\\x", "C:\\p\\skins"), std::string());
    CHECK_EQ(folder_picker_start("/p/skins2", "/p/skins"), std::string("/p/skins2"));
    CHECK_EQ(folder_picker_start("/home/me/Documents", "/p/skins"), std::string("/home/me/Documents"));
    CHECK_EQ(folder_picker_start("/home/me/Documents", ""), std::string("/home/me/Documents"));
}

TEST("resize_rect: dragged edges move, the others stay, minimum size kept") {
    const EdgeRect s{ 100, 100, 500, 400 };
    EdgeRect r = resize_rect(s, kEdgeRight | kEdgeBottom, 50, -20, 200, 100);
    CHECK_EQ(r.l, 100); CHECK_EQ(r.t, 100); CHECK_EQ(r.r, 550); CHECK_EQ(r.b, 380);
    r = resize_rect(s, kEdgeLeft | kEdgeTop, -30, 40, 200, 100);
    CHECK_EQ(r.l, 70); CHECK_EQ(r.t, 140); CHECK_EQ(r.r, 500); CHECK_EQ(r.b, 400);
    r = resize_rect(s, kEdgeLeft, 390, 0, 200, 100);
    CHECK_EQ(r.l, 300); CHECK_EQ(r.r, 500);
    r = resize_rect(s, kEdgeBottom, 0, -500, 200, 100);
    CHECK_EQ(r.b, 200);
    r = resize_rect(s, 0, 50, 50, 200, 100);
    CHECK_EQ(r.r, 500); CHECK_EQ(r.b, 400);
}

TEST("cache_victims: under budget nothing goes") {
    std::vector<CacheItem> items{ { 1, 40, false }, { 2, 40, false } };
    CHECK(cache_victims(items, 80, 100).empty());
}

TEST("cache_victims: least recently used first, down to three quarters of the budget") {
    std::vector<CacheItem> items{ { 3, 30, false }, { 1, 30, false }, { 2, 30, false }, { 4, 30, false } };
    std::vector<size_t> v = cache_victims(items, 120, 100);
    CHECK_EQ(v.size(), (size_t)2);
    CHECK_EQ(v[0], (size_t)1);
    CHECK_EQ(v[1], (size_t)2);
}

TEST("cache_victims: images still on screen are never evicted, even over budget") {
    std::vector<CacheItem> items{ { 1, 36, true }, { 2, 36, true }, { 3, 36, false }, { 4, 36, true } };
    std::vector<size_t> v = cache_victims(items, 144, 100);
    CHECK_EQ(v.size(), (size_t)1);
    CHECK_EQ(v[0], (size_t)2);
    for (auto& i : items) i.in_use = true;
    CHECK(cache_victims(items, 144, 100).empty());
}

TEST("thumb_size: fits the longer side, keeps the aspect, never upscales") {
    Size2 t = thumb_size(3000, 3000, 600);
    CHECK_EQ(t.w, 600); CHECK_EQ(t.h, 600);
    t = thumb_size(3000, 1500, 600);
    CHECK_EQ(t.w, 600); CHECK_EQ(t.h, 300);
    t = thumb_size(1000, 4000, 600);
    CHECK_EQ(t.w, 150); CHECK_EQ(t.h, 600);
    t = thumb_size(400, 300, 600);
    CHECK_EQ(t.w, 400); CHECK_EQ(t.h, 300);
    t = thumb_size(0, 300, 600);
    CHECK_EQ(t.w, 0); CHECK_EQ(t.h, 0);
}

TEST("panel_action: hide, show, toggle, reset") {
    PanelOverrides o;
    int x = 1, y = 2, w = 3, h = 4;
    CHECK(panel_action(o, "HIDE:Cover"));
    CHECK(!apply_panel_override(o, "Cover", x, y, w, h));
    CHECK(apply_panel_override(o, "Other", x, y, w, h));
    CHECK(panel_action(o, "show:'Cover'"));
    CHECK(o.empty());
    CHECK(panel_action(o, "TOGGLE:Cover"));
    CHECK(o["Cover"].hidden);
    CHECK(panel_action(o, "TOGGLE:Cover"));
    CHECK(o.empty());
    CHECK(panel_action(o, "HIDE:Cover"));
    CHECK(panel_action(o, "RESET:Cover"));
    CHECK(o.empty());
    CHECK(!panel_action(o, "HIDE:"));
    CHECK(!panel_action(o, "FLIP:Cover"));
    CHECK(!panel_action(o, "Cover"));
}

TEST("panel_action: move keeps its rect through show and hide") {
    PanelOverrides o;
    CHECK(panel_action(o, "MOVE:Js:Panel:10, 20 ,300,40"));
    int x = 0, y = 0, w = 0, h = 0;
    CHECK(apply_panel_override(o, "Js:Panel", x, y, w, h));
    CHECK_EQ(x, 10); CHECK_EQ(y, 20); CHECK_EQ(w, 300); CHECK_EQ(h, 40);
    CHECK(panel_action(o, "HIDE:Js:Panel"));
    CHECK(!apply_panel_override(o, "Js:Panel", x, y, w, h));
    CHECK(panel_action(o, "SHOW:Js:Panel"));
    CHECK(o.count("Js:Panel") == 1);
    CHECK(!panel_action(o, "MOVE:Js:10,20,0,40"));
    CHECK(!panel_action(o, "MOVE:Js:10,20,30"));
    CHECK(!panel_action(o, "MOVE:Js:10,20,30,40x"));
    CHECK(!panel_action(o, "MOVE::10,20,30,40"));
}

TEST("ui_logic: html_to_text drops tags and decodes entities for artist biographies") {
    CHECK_EQ(html_to_text("  Radiohead are an English band.<br/>Formed in 1985 &amp; more. <a href=\"https://www.last.fm/music/Radiohead\">Read more on Last.fm</a>\n"),
             std::string("Radiohead are an English band.\nFormed in 1985 & more. Read more on Last.fm"));
    CHECK_EQ(html_to_text("Bj&#246;rk &#x2014; &quot;Hom&ouml;genic&quot;"), std::string("Bj\xC3\xB6rk \xE2\x80\x94 \"Hom&ouml;genic\""));
    CHECK_EQ(html_to_text("a < b"), std::string("a < b"));
    CHECK_EQ(html_to_text("AT&T"), std::string("AT&T"));
    CHECK_EQ(html_to_text(""), std::string());
}

TEST("ui_logic: track_identity drops the metadata a navidrome:// location carries") {
    CHECK_EQ(track_identity("navidrome://track/abc?title=Hello&rating=3"), std::string("navidrome://track/abc"));
    CHECK_EQ(track_identity("navidrome://track/abc"), std::string("navidrome://track/abc"));
    CHECK_EQ(track_identity("file:///music/a.flac?x"), std::string("file:///music/a.flac?x"));
}

TEST("resolve_ui_font: foobar2000's font unless Preferences overrides the face or size") {
    UiFontChoice c = resolve_ui_font("Segoe UI", 9, "", "");
    CHECK_EQ(c.face, std::string("Segoe UI"));
    CHECK(c.pt == 9 && c.scale == 1);
    c = resolve_ui_font("Segoe UI", 9, " Verdana ", "12");
    CHECK_EQ(c.face, std::string("Verdana"));
    CHECK(c.pt == 12 && c.scale > 1.33f && c.scale < 1.34f);
    c = resolve_ui_font("", 13, "", "500");
    CHECK_EQ(c.face, std::string());
    CHECK(c.pt == 13 && c.scale == 1);
    c = resolve_ui_font("Tahoma", 0, "", "x");
    CHECK(c.pt == 9 && c.platformPt == 9);
}

TEST("ui_font and ui_scaled: the default face, sizes scaled by the chosen size") {
    const UiFontChoice before = ui_font_choice();
    set_ui_font_choice(resolve_ui_font("Segoe UI", 9, "", "18"));
    const gfx::FontSpec f = ui_font(13, true);
    CHECK_EQ(f.face, std::string());
    CHECK(f.size == 26 && !f.points && f.bold && !f.italic);
    CHECK_EQ(ui_scaled(20), 40);
    set_ui_font_choice(before);
    CHECK_EQ(ui_scaled(20), 20);
}
