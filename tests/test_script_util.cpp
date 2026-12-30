#include "test.h"
#include "core/script_util.h"
#include "gfx/font_fallback.h"

using namespace pui;

static bool same(gfx::Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b; }

TEST("eval_expr: precedence, grouping, signs") {
    CHECK_EQ(eval_expr("1+2*3"), 7L);
    CHECK_EQ(eval_expr("(1+2)*3"), 9L);
    CHECK_EQ(eval_expr("{10}-3"), 7L);
    CHECK_EQ(eval_expr(" 4 * ( 2 + 1 ) "), 12L);
    CHECK_EQ(eval_expr("-5+2"), -3L);
    CHECK_EQ(eval_expr("100/7"), 14L);
    CHECK_EQ(eval_expr("10 % 3"), 1L);
    CHECK_EQ(eval_expr("12abc"), 12L);
    CHECK_EQ(eval_expr(""), 0L);
}

TEST("eval_expr: division and modulo by zero give 0") {
    CHECK_EQ(eval_expr("7/0"), 0L);
    CHECK_EQ(eval_expr("7%0"), 0L);
    CHECK_EQ(eval_expr("3+7/(2-2)"), 3L);
}

TEST("parse_rgb: dashes, prefixes, alpha and glued tails") {
    CHECK(same(parse_rgb("10-20-30"), 10, 20, 30));
    CHECK(same(parse_rgb("glow-1-2-3-4"), 1, 2, 3));
    CHECK(same(parse_rgb("114-114-114glowexpand-0"), 114, 114, 114));
    CHECK(same(parse_rgb(""), 0, 0, 0));
}

TEST("parse_config_color: the ini formats") {
    gfx::Color c;
    CHECK(parse_config_color("#ff8000", c) && same(c, 255, 128, 0));
    CHECK(parse_config_color("  1 2 3", c) && same(c, 1, 2, 3));
    CHECK(parse_config_color("4-5-6", c) && same(c, 4, 5, 6));
    CHECK(parse_config_color("7,8,9", c) && same(c, 7, 8, 9));
    CHECK(!parse_config_color("#12", c));
    CHECK(!parse_config_color("#zzzzzz", c));
    CHECK(!parse_config_color("1 2", c));
    CHECK(!parse_config_color("", c));
    CHECK(!parse_config_color("   ", c));
}

TEST("color_config_keys: the light variants win only in light appearance") {
    using V = std::vector<std::string>;
    CHECK(color_config_keys("playlist", "background", true) == V({ "color.playlist.background", "color.background" }));
    CHECK(color_config_keys("playlist", "background", false)
          == V({ "color.playlist.background.light", "color.background.light", "color.playlist.background", "color.background" }));
}

TEST("panel_kind_name: every native kind's name maps back to it") {
    for (PanelKind k : { PanelKind::TrackDisplay, PanelKind::Seekbar, PanelKind::Volume, PanelKind::Spectrum,
                         PanelKind::PeakMeter, PanelKind::AlbumArt, PanelKind::AlbumList, PanelKind::Lyrics,
                         PanelKind::QuickSearch, PanelKind::LibraryTree, PanelKind::Biography, PanelKind::PlaylistManager })
        CHECK(panel_kind(panel_kind_name(k)) == k);
    CHECK(panel_kind("Album List") == PanelKind::Embedded);
}

TEST("parse_config_font: face, size and styles") {
    ConfigFont f;
    CHECK(parse_config_font(" Segoe UI , 13, Bold italic", f) == false);
    CHECK(parse_config_font(" Segoe UI , 13, Bold, italic", f));
    CHECK_EQ(f.face, std::string("Segoe UI")); CHECK_EQ(f.px, 13); CHECK_EQ(f.style, 3);
    CHECK(parse_config_font("Tahoma", f));
    CHECK_EQ(f.face, std::string("Tahoma")); CHECK_EQ(f.px, 0); CHECK_EQ(f.style, 0);
    CHECK(parse_config_font("Menlo,underline", f) && f.style == 4 && f.px == 0);
    CHECK(!parse_config_font("", f));
    CHECK(parse_config_font(" , 12, bold", f));
    CHECK_EQ(f.face, std::string()); CHECK_EQ(f.px, 12); CHECK_EQ(f.style, 1);
    CHECK(parse_config_font("Menlo,underline", f));
    CHECK(!parse_config_font("Arial, huge", f));
    CHECK_EQ(f.face, std::string("Menlo"));
}

TEST("ui_font_kind and ui_colour_roles: Default UI kinds") {
    CHECK_EQ(std::string(ui_font_kind(0)), std::string("default"));
    CHECK_EQ(std::string(ui_font_kind(5)), std::string("console"));
    CHECK(ui_font_kind(6) == nullptr && ui_font_kind(-1) == nullptr);
    CHECK_EQ(ui_colour_roles(3).size(), (size_t)2);
    CHECK_EQ(std::string(ui_colour_roles(3)[1]), std::string("highlight"));
    CHECK(ui_colour_roles(6).empty());
}

TEST("find_color: present, null (transparent), absent") {
    gfx::Color c;
    CHECK(find_color("brushcolor-10-20-30 pencolor-null", "brushcolor", c) && same(c, 10, 20, 30));
    CHECK(!find_color("brushcolor-10-20-30 pencolor-null", "pencolor", c));
    CHECK(!find_color("brushcolor-10-20-30", "pencolor", c));
}

TEST("hex COLORREF round trip") {
    CHECK_EQ(parse_hex_colorref("0000ff"), 255UL);
    CHECK_EQ(hex_colorref(parse_hex_colorref("ff0000")), std::string("ff0000"));
    CHECK_EQ(hex_colorref(0x1ff00ffUL), std::string("ff00ff"));
}

TEST("trailing_literal: label after balanced $func prefixes") {
    CHECK_EQ(trailing_literal("$font(a,b,c)Label"), std::string("Label"));
    CHECK_EQ(trailing_literal("$font(a,$rgb(1,2,3))$x()  Two words"), std::string("Two words"));
    CHECK_EQ(trailing_literal("$imageabs2(1,2)"), std::string());
    CHECK_EQ(trailing_literal("plain"), std::string("plain"));
    CHECK_EQ(trailing_literal("$font(unclosed"), std::string());
    CHECK_EQ(trailing_literal("$noparen"), std::string());
}

TEST("clean_action / unquote") {
    CHECK_EQ(clean_action("  'Next'  "), std::string("Next"));
    CHECK_EQ(clean_action("PVAR:SET:x:1"), std::string("PVAR:SET:x:1"));
    CHECK_EQ(clean_action("''"), std::string());
    CHECK_EQ(clean_action("   "), std::string());
    CHECK_EQ(unquote("'736'"), std::string("736"));
    CHECK_EQ(unquote("'"), std::string("'"));
    CHECK_EQ(unquote("bare"), std::string("bare"));
}

TEST("parse_img_opts / parse_glow_tail leave absent keys alone") {
    int alpha = 255, flip = 0;
    parse_img_opts("alpha-200nokeepaspectROTATEFLIP-6", alpha, flip);
    CHECK_EQ(alpha, 200); CHECK_EQ(flip, 6);
    alpha = 255; flip = 0;
    parse_img_opts("nokeepaspect", alpha, flip);
    CHECK_EQ(alpha, 255); CHECK_EQ(flip, 0);

    int expand = 1, galpha = 128;
    parse_glow_tail("glow-1-2-3glowexpand-4 glowalpha-90", expand, galpha);
    CHECK_EQ(expand, 4); CHECK_EQ(galpha, 90);
    expand = 1; galpha = 128;
    parse_glow_tail("glow-1-2-3", expand, galpha);
    CHECK_EQ(expand, 1); CHECK_EQ(galpha, 128);
}

TEST("text_opts") {
    CHECK_EQ(text_opts(""), (unsigned)gfx::kEndEllipsis);
    CHECK_EQ(text_opts("right"), (unsigned)(gfx::kEndEllipsis | gfx::kAlignRight));
    CHECK_EQ(text_opts("wrap"), (unsigned)(gfx::kEndEllipsis | gfx::kWordWrap));
    CHECK_EQ(text_opts("vcenter wrap") & gfx::kWordWrap, 0u);
    CHECK_EQ(text_opts("vcenter"),
             (unsigned)(gfx::kEndEllipsis | gfx::kAlignCenter | gfx::kVCenter | gfx::kSingleLine));
}

TEST("map_type: legacy panel types") {
    CHECK_EQ(std::string(map_type("Channel spectrum panel")), std::string("Spectrum"));
    CHECK(panel_kind("spectrum-analyzer") == PanelKind::Embedded);
    CHECK_EQ(std::string(map_type("spectrum-analyzer")), std::string("Spectrum"));
    CHECK(panel_kind("album-art-extended") == PanelKind::Embedded);
    CHECK_EQ(std::string(map_type("album-art-extended")), std::string("Album Art (Extended)"));
    CHECK_EQ(std::string(map_type("Single Column Playlist")), std::string("Playlist View"));
    CHECK(map_type("Peakmeter") == nullptr);
    CHECK(map_type("Album Art") == nullptr);
    CHECK(map_type("Biography View") == nullptr);
    CHECK(panel_kind("Biography View") == PanelKind::Biography);
    CHECK(map_type("Library Filter") == nullptr);
    CHECK(panel_kind("Library Filter") == PanelKind::LibraryTree);
    CHECK_EQ(std::string(panel_kind_name(PanelKind::Biography)), std::string("Biography"));
    CHECK(panel_kind("Playlist manager") == PanelKind::PlaylistManager);
    CHECK(panel_kind("Playlist Manager") == PanelKind::PlaylistManager);
    CHECK(map_type("Playlist manager") == nullptr);
    CHECK(panel_kind("Playlist switcher") == PanelKind::LibraryTree);
    CHECK_EQ(std::string(panel_kind_name(PanelKind::PlaylistManager)), std::string("Playlist Manager"));
    CHECK(map_type("Track Display") == nullptr);
    CHECK(map_type("Album list") == nullptr);
    CHECK(map_type("Chronflow") == nullptr);
    const std::string other = "Some Element";
    CHECK(map_type(other) == other.c_str());
}

TEST("menu_label: lower-case, accelerators dropped") {
    CHECK_EQ(menu_label("&Playback"), std::string("playback"));
    CHECK_EQ(menu_label("Rock && Roll"), std::string("rock & roll"));
    CHECK_EQ(menu_label(""), std::string());
}

TEST("best_menu_match: full path, shortest suffix, no partial words") {
    const std::vector<std::string> paths = {
        "playback/random", "playback/order/random", "library/album list", "file/restart", "view/album list",
    };
    CHECK_EQ(best_menu_match(paths, "Playback/Random"), 0);
    CHECK_EQ(best_menu_match(paths, "Random"), 0);
    CHECK_EQ(best_menu_match(paths, "Order/Random"), 1);
    CHECK_EQ(best_menu_match(paths, "Library/Album List"), 2);
    CHECK_EQ(best_menu_match(paths, "Album List"), 4);
    CHECK_EQ(best_menu_match(paths, "&File/Restart"), 3);
    CHECK_EQ(best_menu_match(paths, "dom"), -1);
    CHECK_EQ(best_menu_match(paths, "Nope"), -1);
    CHECK_EQ(best_menu_match({}, "Random"), -1);
}

TEST("parse_argb: A-R-G-B, opaque R-G-B, malformed") {
    gfx::Color c; int a = -1;
    CHECK(parse_argb("120-190-220-255", c, a) && a == 120 && same(c, 190, 220, 255));
    CHECK(parse_argb("255-0-0-0", c, a) && a == 255 && same(c, 0, 0, 0));
    CHECK(parse_argb("10-20-30", c, a) && a == 255 && same(c, 10, 20, 30));
    a = 7;
    CHECK(!parse_argb("10-20", c, a) && a == 7);
    CHECK(!parse_argb("", c, a));
}

TEST("defer_button_images: sized button state images become literal text, nothing else changes") {
    CHECK_EQ(defer_button_images("$button2(1,2,0,0,5,6,$imageabs2($get(w),9,0,0,0,0,0,0,a.png,nokeepaspect),"
                                 "$imageabs2(3,4,0,0,0,0,0,0,b.png),ACT,TOOLTIP:x)"),
             std::string("$button2(1,2,0,0,5,6,'$imageabs2('$get(w)','9','0','0','0','0','0','0','a.png','nokeepaspect')',"
                         "'$imageabs2('3','4','0','0','0','0','0','0','b.png')',ACT,TOOLTIP:x)"));
    CHECK_EQ(defer_button_images("$imageabs2(1,2,0,0,0,0,0,0,x.png)$BUTTON(0,0,0,0,0,0,n.png,h.png,A)"),
             std::string("$imageabs2(1,2,0,0,0,0,0,0,x.png)$BUTTON(0,0,0,0,0,0,n.png,h.png,A)"));
    CHECK_EQ(defer_button_images("$if(1,$button($eval(1+2),0,0,0,0,0,$imageabs2(1,1,0,0,0,0,0,0,'a,b.png'),,X),)"),
             std::string("$if(1,$button($eval(1+2),0,0,0,0,0,'$imageabs2('1','1','0','0','0','0','0','0',''a,b.png'')',,X),)"));
    CHECK_EQ(defer_button_images("'$button2(' $buttons(1)"), std::string("'$button2(' $buttons(1)"));
}

TEST("symbol_font and symbol_text: Segoe icon and Marlett glyphs when the font is missing") {
    CHECK(gfx::symbol_font("segoe fluent icons") == gfx::SymbolFont::Fluent);
    CHECK(gfx::symbol_font("Segoe MDL2 Assets") == gfx::SymbolFont::Fluent);
    CHECK(gfx::symbol_font("MARLETT") == gfx::SymbolFont::Marlett);
    CHECK(gfx::symbol_font("Segoe UI") == gfx::SymbolFont::None);
    CHECK_EQ(gfx::symbol_text("\xee\x9d\xa8 a", gfx::SymbolFont::Fluent), std::string("\xe2\x96\xb6\xef\xb8\x8e a"));
    CHECK_EQ(gfx::symbol_text("r", gfx::SymbolFont::Marlett), std::string("\xe2\x9c\x95"));
    CHECK_EQ(gfx::symbol_text("\xee\x9d\xa8", gfx::SymbolFont::None), std::string("\xee\x9d\xa8"));
    gfx::set_default_face("Tahoma");
    CHECK_EQ(gfx::default_face(), std::string("Tahoma"));
    gfx::set_default_face("");
}
