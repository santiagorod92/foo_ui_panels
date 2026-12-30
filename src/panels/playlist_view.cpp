#include "playlist_view.h"
#include "../core/ui_logic.h"
#include "../core/skin_engine.h"
#include "../core/image_cache.h"
#include "../core/playlist_ops.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>
#include <vector>

namespace pui {

struct PLScripts {
    service_ptr_t<titleformat_object> key, artist, album, year, genre, len, rating, cover, title;
    bool ok = false;
    void ensure() {
        if (ok) return;
        auto c = titleformat_compiler::get();
        c->compile_safe(key,    "[%album artist%]|[%album%]");
        c->compile_safe(artist, "[%album artist%]");
        c->compile_safe(album,  "[%album%]");
        c->compile_safe(year,   "[%date%]");
        c->compile_safe(genre,  "[%genre%]");
        c->compile_safe(len,    "[%length%]");
        c->compile_safe(title,  "[%title%]");
        c->compile_safe(rating, "$if2(%navidrome_rating%,[%rating%])");
        c->compile_safe(cover,  "$replace(%path%,%filename_ext%,*folder*.*)");
        ok = true;
    }
};
static PLScripts g_pl;

static pfc::string8 fmt(const metadb_handle_ptr& h, const service_ptr_t<titleformat_object>& s) {
    pfc::string8 o; if (h.is_valid()) h->format_title(nullptr, o, s, nullptr); return o;
}

static const char* const kDefaultRowFormat = "[$num(%tracknumber%,2). ][%title%]";

const service_ptr_t<titleformat_object>& PlaylistView::script(const std::string& spec) {
    auto it = m_scripts.find(spec);
    if (it == m_scripts.end()) {
        it = m_scripts.emplace(spec, service_ptr_t<titleformat_object>()).first;
        titleformat_compiler::get()->compile_safe(it->second, spec.c_str());
    }
    return it->second;
}

namespace {

const char* const kBuiltinColumns[] = {
    "Item index|@index|50|right",
    "Artist|[%artist%]|200",
    "Album|[%album%]|220",
    "Artist/album|$if2(%album artist%,%artist%)[ - %album%]|260",
    "Track no|[%tracknumber%]|60|right",
    "Title|[%title%]|*",
    "Title / track artist|%title%[ '//' %track artist%]|300",
    "Date|[%date%]|70",
    "Duration|[%length%]|70|right",
    "Codec|%codec%|60",
    "Bitrate|[%bitrate% kbps]|80|right",
    "Playing|@playing|24",
    "File name|%filename%|200",
    "File extension|$ext(%path%)|60",
    "File path|%path%|300",
    "File size|$div(%filesize%,1024) KB|80|right",
    "Rating|@stars|84",
    "Play Count|[%play_count%]|70|right",
    "Last Played|[%last_played%]|120",
    "First Played|[%first_played%]|120",
    "Date Added|[%added%]|120",
    "Album artist|[%album artist%]|180",
    "Genre|[%genre%]|120",
    "Disc|[%discnumber%]|44|right",
    "Composer|[%composer%]|160",
    "Folder|$directory(%path%)|220" };

std::vector<ProviderColumn> provider_columns() {
    std::vector<ProviderColumn> out;
    service_enum_t<fb2k::playlistColumnProvider> e;
    fb2k::playlistColumnProvider::ptr p;
    auto str = [](fb2k::stringRef s) { return s.is_valid() ? std::string(s->c_str()) : std::string(); };
    while (e.next(p)) {
        const size_t n = p->numColumns();
        for (size_t i = 0; i < n; ++i) {
            ProviderColumn c;
            c.id = pfc::print_guid(p->columnID(i)).get_ptr();
            c.label = str(p->columnName(i));
            c.format = str(p->columnFormatSpec(i));
            c.sort = str(p->columnSortScript(i));
            c.right = (p->columnFlags(i) & fb2k::playlistColumnProvider::flag_alignMask) == fb2k::playlistColumnProvider::flag_alignRight;
            out.push_back(std::move(c));
        }
    }
    return out;
}

std::string default_ui_config() {
    try {
        return std::string(fb2k::configStore::get()->getConfigString("mac.playlist.columns")->c_str());
    } catch (...) {
        return std::string();
    }
}

}

const std::vector<CustomColumn>& PlaylistView::catalog_columns() const {
    if (m_catalog) return *m_catalog;
    std::vector<CustomColumn>& v = m_catalog.emplace();
    if (!m_engine) return v;
    auto add = [&v](CustomColumn c, bool shown) {
        for (const auto& e : v) if (e.label == c.label) return;
        c.shown = shown;
        v.push_back(std::move(c));
    };
    auto builtin = [](const std::string& label, CustomColumn& out) {
        for (const auto& b : kBuiltinColumns) {
            CustomColumn c;
            if (parse_custom_column(b, c) && c.label == label) { out = c; return true; }
        }
        return false;
    };
    const std::vector<ProviderColumn> prov = provider_columns();
    std::vector<CustomColumn> ini;
    for (int i = 1;; ++i) {
        const std::string spec = m_engine->config().str("table.column." + std::to_string(i));
        if (spec.empty()) break;
        CustomColumn c;
        if (parse_custom_column(spec, c)) ini.push_back(std::move(c));
    }
    const std::string mode = m_engine->config().str("table.columns");
    size_t unresolved = 0;
    std::vector<CustomColumn> du;
    if (mode == "default_ui") du = default_ui_columns(default_ui_config(), prov, &unresolved);
    const bool duShown = unresolved == 0 && std::any_of(du.begin(), du.end(), [](const CustomColumn& c) { return c.shown; });
    if (mode == "ini" && !ini.empty()) {
        for (const auto& c : ini) add(c, true);
    } else if (duShown) {
        for (const auto& c : du) add(c, c.shown);
    } else {
        static const char* const kDefaultOrder[] = { "Playing", "Item index", "Rating", "Track no", "Title", "Album",
                                                     "Artist", "Duration", "Play Count", "Last Played" };
        for (const char* label : kDefaultOrder) {
            CustomColumn c;
            if (!builtin(label, c)) continue;
            for (const auto& p : prov)
                if (p.label == label && c.format[0] != '@') {
                    c.format = p.format; c.sort = p.sort; c.right = p.right;
                    break;
                }
            add(c, true);
        }
    }
    for (const auto& c : ini) add(c, false);
    for (const auto& c : du) add(c, false);
    for (const auto& p : prov) {
        CustomColumn c;
        c.label = p.label; c.format = p.format; c.sort = p.sort; c.right = p.right; c.width = 110;
        if (!c.label.empty()) add(c, false);
    }
    for (const auto& b : kBuiltinColumns) {
        CustomColumn c;
        if (parse_custom_column(b, c)) add(c, false);
    }
    return v;
}

std::vector<CustomColumn> PlaylistView::custom_columns() const {
    if (m_table)
        return m_engine ? apply_column_widths(columns_for_order(catalog_columns(), m_engine->view_state("table.cols")),
                                              m_engine->view_state("table.widths"))
                        : std::vector<CustomColumn>();
    std::vector<CustomColumn> v;
    if (!m_engine) return v;
    for (int i = 1;; ++i) {
        const std::string spec = m_engine->config().str("playlist.column." + std::to_string(i));
        if (spec.empty()) break;
        CustomColumn c;
        if (parse_custom_column(spec, c)) v.push_back(std::move(c));
    }
    return v;
}

void PlaylistView::set_column_order(const std::string& order) {
    if (!m_engine) return;
    m_engine->set_view_state("table.cols", order);
    m_sort = SortState();
    m_hover_col = ColumnRef();
    invalidate();
}

void PlaylistView::table_header_menu(int x, int y) {
    const std::vector<CustomColumn>& catalog = catalog_columns();
    const std::vector<CustomColumn> shown = custom_columns();
    const std::vector<HeaderColumn> cols = columns(host()->bounds().w);
    ui::Menu m;
    for (size_t i = 0; i < catalog.size(); ++i) {
        ui::MenuItem it;
        it.label = catalog[i].label;
        it.id = 1 + (int)i;
        for (const auto& s : shown) if (s.label == catalog[i].label) it.checked = true;
        m.push_back(it);
    }
    m.push_back(ui::MenuItem::sep());
    ui::MenuItem reset;
    reset.label = tr("Reset columns");
    reset.id = 900;
    m.push_back(reset);
    m.push_back(ui::MenuItem::sep());
    for (size_t i = 0; i < cols.size(); ++i) {
        ui::MenuItem it;
        it.label = trf("Sort by {0}", { cols[i].label });
        it.id = 1000 + (int)i;
        it.checked = cols[i].col == m_sort.col;
        m.push_back(it);
    }
    const int id = ui::popup_menu(host(), x, y, m);
    if (id >= 1 && id <= (int)catalog.size())
        set_column_order(toggle_column_order(catalog, m_engine->view_state("table.cols"), catalog[id - 1].label));
    else if (id == 900) {
        m_engine->set_view_state("table.widths", "");
        set_column_order("");
    }
    else if (id >= 1000 && id - 1000 < (int)cols.size()) sort_by(cols[id - 1000].col);
}

PlaylistView::Events::Events(PlaylistView* v)
    : playlist_callback_impl_base(flag_on_items_added | flag_on_items_reordered | flag_on_items_removed |
                                  flag_on_items_modified | flag_on_items_replaced | flag_on_playlist_activate |
                                  flag_on_playlists_reorder | flag_on_playlists_removed |
                                  flag_on_items_selection_change | flag_on_item_focus_change |
                                  flag_on_item_ensure_visible),
      m_v(v) {}

t_size PlaylistView::shown_playlist() const {
    return m_follow && m_engine ? m_engine->shown_playlist() : playlist_manager::get()->get_active_playlist();
}

void PlaylistView::refresh_follow() {
    const bool follow = !m_engine || m_name.empty() || m_engine->config().num("panel." + m_name + ".follow_selection", 1) != 0;
    if (follow == m_follow) return;
    m_follow = follow;
    invalidate();
}

t_size PlaylistView::sync_playlist() {
    const t_size pl = shown_playlist();
    const GUID g = pl == pfc_infinite ? pfc::guid_null : playlist_manager_v5::get()->playlist_get_guid(pl);
    if (g != m_shownGuid) {
        m_shownGuid = g;
        m_dirty = m_restoreScroll = true;
        m_anchor = m_hover_row = -1;
        cancel_drag();
        m_sort = SortState{};
        m_find.clear();
    }
    return pl;
}

std::string PlaylistView::scroll_state_key() const {
    auto pm = playlist_manager::get();
    pfc::string8 name;
    const t_size i = shown_playlist();
    if (i != pfc_infinite) pm->playlist_get_name(i, name);
    return std::string("playlist.scroll.") + name.c_str();
}

void PlaylistView::on_attached() {
    refresh_follow();
    if (!m_events) m_events = std::make_unique<Events>(this);
    update_fonts();
}

static void fill_bar(gfx::Canvas& cv, bool flat, int x, int y, int w, int h, gfx::Color c) {
    if (flat) cv.fill_rect(gfx::Rect{ x, y, w, h }, c);
    else fill_gradient_v(cv, x, y, w, h, c);
}

void PlaylistView::update_fonts() {
    auto resolve = [this](const char* kind, const ListFont& fallback) {
        ConfigFont cf;
        if (!m_engine || !m_engine->panel_font(m_name, kind, cf)) return fallback;
        return ListFont{ cf.face.empty() ? fallback.face : cf.face, cf.style, cf.px > 0 ? list_scale(cf.px, kBaseFontPx) : fallback.sc };
    };
    m_rows = resolve("playlists", ListFont{ "", 0, list_scale(ui_scaled(kBaseFontPx), kBaseFontPx) });
    m_groups = resolve("playlist_groups", m_rows);
    m_columns = resolve("playlist_columns", m_rows);
    const GroupedRows want = m_table ? GroupedRows(0, m_rows.sc(kTableRowH)) : GroupedRows(m_groups.sc(46), m_rows.sc(19));
    if (want.header_h() == m_layout.header_h() && want.row_h() == m_layout.row_h()) return;
    m_layout = want;
    m_dirty = true;
}

gfx::FontSpec PlaylistView::font(const ListFont& lf, float px, bool bold) {
    gfx::FontSpec f{ lf.face, px * lf.sc.factor, false, bold || (lf.style & 1) != 0 };
    f.italic = (lf.style & 2) != 0;
    f.underline = (lf.style & 4) != 0;
    return f;
}

bool PlaylistView::flat() const { return m_engine && m_engine->config().num("playlist.flat", 0) != 0; }

const GroupedRows& PlaylistView::layout() {
    update_fonts();
    const t_size pl = sync_playlist();
    if (!m_dirty) return m_layout;
    g_pl.ensure();
    auto pm = playlist_manager::get();
    const t_size n = pl == pfc_infinite ? 0 : pm->playlist_get_item_count(pl);
    if (m_table) {
        m_layout.set_groups(n ? std::vector<size_t>{ n } : std::vector<size_t>{});
        m_dirty = false;
        return m_layout;
    }
    std::vector<std::string> keys(n);
    for (t_size i = 0; i < n; ++i) {
        metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, i);
        keys[i] = fmt(h, g_pl.key).c_str();
    }
    m_layout.set_groups(GroupedRows::runs(keys));
    m_dirty = false;
    return m_layout;
}

void PlaylistView::paint(gfx::Canvas& cv) {
    const t_size pl = sync_playlist();
    const int W = cv.width(), H = cv.height();
    auto col = [this](const char* role, gfx::Color def) { return m_engine ? m_engine->color("playlist", role, def) : def; };
    bool drewbg = false;
    gfx::Color hl(36, 86, 180);
    const bool hlFixed = m_engine && m_engine->configured_color("playlist", "highlight", hl);
    if (m_engine && !hlFixed) m_engine->theme_color(hl);
    if (m_engine) {
        const std::string wppath = m_engine->background_path();
        if (!wppath.empty()) {
            drewbg = m_engine->draw_canvas_snapshot(cv, *host());
            if (!drewbg) {
                drewbg = draw_image(cv, wppath, 0, 0, W, H);
                if (drewbg) fill_alpha(cv, 0, 0, W, H, col("overlay", gfx::Color(24, 24, 26)), 215);
            }
            if (drewbg) {
                gfx::Color avg;
                if (!hlFixed && image_avg_color(wppath, avg)) {
                    auto up = [](int v){ int r = v * 3; return r > 255 ? 255 : (r < 40 ? 40 : r); };
                    hl = gfx::Color(up(avg.r), up(avg.g), up(avg.b));
                }
            }
        }
    }
    if (!drewbg && m_engine) drewbg = m_engine->draw_canvas_snapshot(cv, *host());
    const bool isFlat = flat();
    if (!drewbg) fill_bar(cv, isFlat, 0, 0, W, H, col("background", gfx::Color(30, 30, 34)));

    const unsigned kLine = gfx::kSingleLine | gfx::kVCenter;

    const GroupedRows& L = layout();
    const int HEADER_H = L.header_h(), ROW_H = L.row_h();
    auto pm = playlist_manager::get();
    metadb_handle_ptr np; playback_control::get()->get_now_playing(np);

    if (m_restoreScroll && m_engine) {
        m_restoreScroll = false;
        m_scroll = m_savedScroll = atoi(m_engine->view_state(scroll_state_key()).c_str());
    }
    if (m_engine) {
        metadb_handle_ptr target = m_engine->take_scroll_to_track();
        if (target.is_valid()) {
            m_restoreScroll = false;
            const t_size count = pm->playlist_get_item_count(pl);
            for (t_size i = 0; i < count; ++i) {
                metadb_handle_ptr h;
                pm->playlist_get_item_handle(h, pl, i);
                if (h == target) {
                    m_scroll = L.reveal(m_scroll, (int)i, view_h());
                    break;
                }
            }
        }
    }
    clamp_scroll();
    if (m_engine && m_scroll != m_savedScroll) {
        m_savedScroll = m_scroll;
        m_engine->set_view_state(scroll_state_key(), std::to_string(m_scroll));
    }
    const int top = header_h();
    const gfx::Color selc = col("selection", hl), playc = col("playing", hl);
    if (m_table) { paint_table(cv, W, H, top, hl, selc, playc); paint_header(cv, hl); return; }
    const std::vector<CustomColumn> custom = custom_columns();
    std::vector<HeaderColumn> cells;
    const ListScale& sc = m_rows.sc;
    int titleR = W - sc(94) - 56;
    if (!custom.empty())
        for (auto& c : playlist_header_columns(W, has_stars(), custom, sc))
            if (c.col.kind == PlaylistColumn::Custom) {
                if (cells.empty()) titleR = std::min(titleR, c.x - 4);
                cells.push_back(std::move(c));
            }
    const std::string rowFormat = m_engine ? m_engine->config().str("playlist.row_format", kDefaultRowFormat) : kDefaultRowFormat;
    const auto& rowScript = script(rowFormat);
    for (size_t g = L.group_count() ? L.group_at(m_scroll) : 0; g < L.group_count(); ++g) {
        int y = L.group_top(g) - m_scroll + top;
        if (y >= H) break;
        const t_size first = L.group_start(g), count = L.group_size(g);
        if (y + HEADER_H > 0) {
            metadb_handle_ptr h0; pm->playlist_get_item_handle(h0, pl, first);
            const ListScale& gs = m_groups.sc;
            {
                pfc::string8 cov = fmt(h0, g_pl.cover);
                draw_cover_thumb(cv, cov.get_ptr(), h0, 160, 5, y + gs(4), gs(38), gs(38));
            }
            const int textX = gs(38) + 12;
            cv.set_font(font(m_groups, 15, true));
            pfc::string8 art = fmt(h0, g_pl.artist);
            cv.draw_text(art.get_ptr(), gfx::Rect::ltrb(textX, y + gs(2), W - gs(70), y + gs(18)), kLine | gfx::kEndEllipsis,
                         col("text", gfx::Color(235, 240, 255)));
            const std::string cnt = trf("{0} TRACKS", { std::to_string(count) });
            cv.set_font(font(m_groups, 12));
            cv.draw_text(cnt, gfx::Rect::ltrb(W - gs(120), y + gs(3), W - 6, y + gs(18)), gfx::kAlignRight | kLine,
                         col("text_dim", gfx::Color(150, 170, 210)));
            pfc::string8 alb = fmt(h0, g_pl.album);
            cv.draw_text(alb.get_ptr(), gfx::Rect::ltrb(textX, y + gs(18), W - gs(70), y + gs(32)), kLine | gfx::kEndEllipsis,
                         col("text_secondary", gfx::Color(200, 210, 235)));
            pfc::string8 yr = fmt(h0, g_pl.year);
            cv.draw_text(yr.get_ptr(), gfx::Rect::ltrb(textX, y + gs(31), W - gs(70), y + gs(45)), kLine, col("text_dim", gfx::Color(140, 160, 200)));
            pfc::string8 gen = fmt(h0, g_pl.genre);
            cv.draw_text(gen.get_ptr(), gfx::Rect::ltrb(W - gs(160), y + gs(31), W - 6, y + gs(45)),
                         gfx::kAlignRight | kLine | gfx::kEndEllipsis, col("text_dim", gfx::Color(140, 160, 200)));
            cv.line(4, y + HEADER_H - 1, W - 4, y + HEADER_H - 1, col("separator", gfx::Color(40, 55, 90)));
        }
        y += HEADER_H;
        for (t_size idx = first; idx < first + count && y < H; ++idx) {
            if (y + ROW_H > 0) {
                metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, idx);
                bool playing = np.is_valid() && h == np;
                bool selected = pm->playlist_is_item_selected(pl, idx);
                if (playing) {
                    fill_bar(cv, isFlat, 2, y, W - 4, ROW_H, playc);
                } else if (selected) {
                    fill_alpha(cv, 2, y, W - 4, ROW_H, selc, 90);
                    auto lt = [](int v){ int r = v + 60; return r > 255 ? 255 : r; };
                    if (!isFlat) cv.line(6, y + ROW_H - 1, W - 8, y + ROW_H - 1, gfx::Color(lt(selc.r), lt(selc.g), lt(selc.b)));
                }
                cv.set_font(font(12));
                gfx::Color tc = (playing || selected) ? col("row_text_selected", gfx::Color(255, 255, 255))
                                                       : col("row_text", gfx::Color(205, 215, 235));
                pfc::string8 line = fmt(h, rowScript);
                cv.draw_text(line.get_ptr(), gfx::Rect::ltrb(10, y, titleR, y + ROW_H), kLine | gfx::kEndEllipsis, tc);
                for (const auto& c : cells) {
                    const CustomColumn& cc = custom[c.col.custom];
                    pfc::string8 cell = fmt(h, script(cc.format));
                    cv.draw_text(cell.get_ptr(), gfx::Rect::ltrb(c.x + 4, y, c.x + c.w - 4, y + ROW_H),
                                 kLine | gfx::kEndEllipsis | (cc.right ? gfx::kAlignRight : 0u), tc);
                }
                pfc::string8 ln = fmt(h, g_pl.len);
                cv.draw_text(ln.get_ptr(), gfx::Rect::ltrb(W - sc(46), y, W - 8, y + ROW_H), gfx::kAlignRight | kLine, tc);
                int r = ((int)idx == m_hover_row)
                            ? m_hover_stars
                            : atoi(fmt(h, g_pl.rating).get_ptr());
                if (r < 0) r = 0; if (r > 5) r = 5;
                const std::string stars = m_engine ? m_engine->asset("rating_stars", r) : std::string();
                const StarStrip ss = star_strip(W, sc);
                if (!stars.empty())
                    draw_image(cv, stars, ss.x, y + (ROW_H - 11) / 2, ss.w, 11);
            }
            y += ROW_H;
        }
    }

    if (m_dragging && m_drop_idx >= 0) {
        const t_size n = pm->playlist_get_item_count(pl);
        int ly = (t_size)m_drop_idx < n ? L.item_top(m_drop_idx) : (n ? L.item_top((int)n - 1) + ROW_H : 0);
        ly += top - m_scroll;
        cv.fill_rect(gfx::Rect{ 2, ly - 1, W - 4, 2 }, gfx::Color(std::min(255, hl.r + 80), std::min(255, hl.g + 80), std::min(255, hl.b + 80)));
    }
    if (top > 0) paint_header(cv, hl);
}

void PlaylistView::paint_table(gfx::Canvas& cv, int W, int H, int top, gfx::Color hl, gfx::Color selc, gfx::Color playc) {
    const t_size pl = sync_playlist();
    auto col = [this](const char* role, gfx::Color def) { return m_engine ? m_engine->color("playlist", role, def) : def; };
    const GroupedRows& L = layout();
    const int ROW_H = L.row_h();
    const bool isFlat = flat();
    auto pm = playlist_manager::get();
    const int n = pl == pfc_infinite ? 0 : (int)pm->playlist_get_item_count(pl);
    metadb_handle_ptr np; playback_control::get()->get_now_playing(np);
    const std::vector<CustomColumn> custom = custom_columns();
    const std::vector<HeaderColumn> cols = columns(W);
    cv.set_font(font(12));
    for (int idx = std::max(0, m_scroll / ROW_H); idx < n; ++idx) {
        const int y = idx * ROW_H - m_scroll + top;
        if (y >= H) break;
        if (y + ROW_H <= top) continue;
        metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, idx);
        const bool playing = np.is_valid() && h == np;
        const bool selected = pm->playlist_is_item_selected(pl, idx);
        if (playing)                fill_bar(cv, isFlat, 2, y, W - 4, ROW_H, playc);
        else if (selected)          fill_alpha(cv, 2, y, W - 4, ROW_H, selc, 90);
        else if (idx % 2 && !isFlat) fill_alpha(cv, 0, y, W, ROW_H, gfx::Color(255, 255, 255), 6);
        const gfx::Color tc = (playing || selected) ? col("row_text_selected", gfx::Color(255, 255, 255))
                                                    : col("row_text", gfx::Color(205, 215, 235));
        for (const auto& c : cols) {
            const CustomColumn& cc = custom[c.col.custom];
            const gfx::Rect r = gfx::Rect::ltrb(c.x + 6, y, c.x + c.w - 6, y + ROW_H);
            if (cc.format == "@index") {
                cv.draw_text(std::to_string(idx + 1), r, gfx::kSingleLine | gfx::kVCenter | gfx::kAlignRight, tc);
            } else if (cc.format == "@playing") {
                if (playing) cv.draw_text("\xE2\x96\xB6", r, gfx::kSingleLine | gfx::kVCenter | gfx::kAlignCenter, tc);
            } else if (cc.format == "@stars") {
                int stars = idx == m_hover_row ? m_hover_stars : atoi(fmt(h, g_pl.rating).get_ptr());
                stars = std::max(0, std::min(5, stars));
                std::string s;
                for (int i = 0; i < 5; ++i) s += i < stars ? "\xE2\x98\x85" : "\xE2\x98\x86";
                cv.draw_text(s, r, gfx::kSingleLine | gfx::kVCenter, tc);
            } else {
                pfc::string8 cell = fmt(h, script(cc.format));
                cv.draw_text(cell.get_ptr(), r, gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis |
                             (cc.right ? gfx::kAlignRight : 0u), tc);
            }
        }
    }
    if (m_dragging && m_drop_idx >= 0) {
        const int ly = std::min(m_drop_idx, n) * ROW_H + top - m_scroll;
        cv.fill_rect(gfx::Rect{ 2, ly - 1, W - 4, 2 }, gfx::Color(std::min(255, hl.r + 80), std::min(255, hl.g + 80), std::min(255, hl.b + 80)));
    }
}

int PlaylistView::header_h() const {
    if (m_table) return m_columns.sc(kTableHeaderH);
    return m_engine && m_engine->config().num("playlist.header", 0) ? m_columns.sc(20) : 0;
}

int PlaylistView::view_h() const {
    return host() ? std::max(0, host()->bounds().h - header_h()) : 0;
}

void PlaylistView::paint_header(gfx::Canvas& cv, gfx::Color hl) {
    const int W = cv.width(), HH = header_h();
    auto col = [this](const char* role, gfx::Color def) { return m_engine ? m_engine->color("playlist", role, def) : def; };
    gfx::Color bg(30, 30, 34);
    const bool ownBg = m_engine && m_engine->configured_color("playlist", "header_background", bg);
    if (!ownBg) bg = col("background", bg);
    cv.fill_rect(gfx::Rect{ 0, 0, W, HH }, bg);
    if (!ownBg && !flat()) fill_alpha(cv, 0, 0, W, HH, gfx::Color(0, 0, 0), 90);
    cv.set_font(font(m_columns, 12));
    const gfx::Color sep = col("separator", gfx::Color(40, 55, 90));
    const std::vector<CustomColumn> custom = custom_columns();
    for (const auto& c : columns(W)) {
        if (c.w <= 0) continue;
        const bool sorted = c.col == m_sort.col, hover = c.col == m_hover_col;
        if (hover) fill_alpha(cv, c.x, 0, c.w, HH, gfx::Color(255, 255, 255), 24);
        const gfx::Color tc = sorted || hover ? col("text", gfx::Color(235, 240, 255)) : col("text_dim", gfx::Color(150, 170, 210));
        const bool right = c.col == PlaylistColumn::Length ||
                           (c.col.kind == PlaylistColumn::Custom && custom[c.col.custom].right);
        const int arrowW = sorted ? 12 : 0;
        gfx::Rect r = gfx::Rect::ltrb(c.x + 6, 0, c.x + c.w - 4 - (right ? arrowW : 0), HH);
        cv.draw_text(c.label, r, gfx::kSingleLine | gfx::kVCenter | gfx::kEndEllipsis | (right ? gfx::kAlignRight : 0u), tc);
        if (sorted) {
            const float ax = right ? (float)(c.x + c.w - 12) : (float)std::min(c.x + c.w - 12, c.x + 10 + cv.text_width(c.label));
            const float cy = HH / 2.0f;
            gfx::PointF tri[3];
            if (m_sort.desc) { tri[0] = { ax, cy - 2 }; tri[1] = { ax + 7, cy - 2 }; tri[2] = { ax + 3.5f, cy + 2 }; }
            else             { tri[0] = { ax, cy + 2 }; tri[1] = { ax + 7, cy + 2 }; tri[2] = { ax + 3.5f, cy - 2 }; }
            cv.fill_polygon(tri, 3, hl.r + hl.g + hl.b > 150 ? gfx::Color(std::min(255, hl.r + 60), std::min(255, hl.g + 60), std::min(255, hl.b + 60)) : tc);
        }
        if (c.x > 0) cv.line(c.x, 4, c.x, HH - 4, sep);
    }
    if (m_col_drag) {
        const std::vector<HeaderColumn> cols = columns(W);
        if (m_col_press >= 0 && m_col_press < (int)cols.size())
            fill_alpha(cv, cols[m_col_press].x, 0, cols[m_col_press].w, HH, gfx::Color(0, 0, 0), 110);
        if (m_col_slot >= 0 && !cols.empty()) {
            const int sx = m_col_slot < (int)cols.size() ? cols[m_col_slot].x : cols.back().x + cols.back().w;
            cv.fill_rect(gfx::Rect{ std::max(0, sx - 1), 2, 2, HH - 4 }, hl);
        }
    }
    cv.line(0, HH - 1, W, HH - 1, sep);
}

void PlaylistView::sort_by(ColumnRef c) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return;
    const SortState s = next_sort(m_sort, c);
    std::string spec = playlist_sort_format(s.col.kind);
    if (s.col.kind == PlaylistColumn::Custom) {
        const std::vector<CustomColumn> custom = custom_columns();
        if (s.col.custom >= 0 && s.col.custom < (int)custom.size())
            spec = custom[s.col.custom].sort.empty() ? custom[s.col.custom].format : custom[s.col.custom].sort;
        if (spec == "@stars") spec = playlist_sort_format(PlaylistColumn::Rating);
    }
    if (spec.empty() || spec[0] == '@') return;
    auto pm = playlist_manager::get();
    const t_size n = pm->playlist_get_item_count(pl);
    const auto& tf = script(spec);
    std::vector<std::string> keys(n);
    for (t_size i = 0; i < n; ++i) {
        metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, i);
        keys[i] = fmt(h, tf).c_str();
    }
    const std::vector<size_t> order = sort_order(ui::collation_ranks(keys), s.desc);
    if (n > 1) {
        pm->playlist_undo_backup(pl);
        m_sorting = true;
        pm->playlist_reorder_items(pl, order.data(), n);
        m_sorting = false;
    }
    m_sort = s;
    m_anchor = -1;
    const t_size focus = pm->playlist_get_focus_item(pl);
    if (focus != pfc_infinite) ensure_visible((int)focus);
    invalidate();
}

void PlaylistView::header_menu(int x, int y) {
    const std::vector<HeaderColumn> cols = columns(host()->bounds().w);
    ui::Menu m;
    for (size_t i = 0; i < cols.size(); ++i) {
        const HeaderColumn& c = cols[i];
        ui::MenuItem it;
        static const char* const kSortBy[] = { N_("Sort by album"), N_("Sort by title"), N_("Sort by rating"), N_("Sort by length") };
        it.label = c.col.kind == PlaylistColumn::Custom ? trf("Sort by {0}", { c.label }) : tr(kSortBy[(int)c.col.kind]);
        it.id = 1 + (int)i;
        it.checked = c.col == m_sort.col;
        m.push_back(it);
    }
    const int id = ui::popup_menu(host(), x, y, m);
    if (id > 0 && id <= (int)cols.size()) sort_by(cols[id - 1].col);
}

enum { kTimerFind = 2, kTimerAutoScroll = 3, kFindResetMs = 1000, kDragThreshold = 4 };

void PlaylistView::cancel_drag() {
    if (m_press_idx < 0) return;
    if (host()) {
        host()->capture_mouse(false);
        host()->kill_timer(kTimerAutoScroll);
    }
    m_press_idx = m_drop_idx = -1;
    m_press_deferred = m_dragging = false;
}

int PlaylistView::item_at(int y) {
    if (y < header_h()) return -1;
    return layout().item_at(y - header_h() + m_scroll);
}

int PlaylistView::group_first_at(int y) {
    if (y < header_h()) return -1;
    return layout().header_first_item_at(y - header_h() + m_scroll);
}

int PlaylistView::drop_index_at(int y) { return layout().drop_index_at(std::max(0, y - header_h()) + m_scroll); }

void PlaylistView::clamp_scroll() {
    m_scroll = pui::clamp_scroll(m_scroll, layout().content_height(), view_h());
}

void PlaylistView::ensure_visible(int idx) {
    if (!host()) return;
    m_scroll = layout().reveal(m_scroll, idx, view_h());
    invalidate();
}

int PlaylistView::star_under(int x) const {
    if (m_table) {
        if (!host()) return 0;
        const std::vector<CustomColumn> custom = custom_columns();
        for (const auto& c : columns(host()->bounds().w))
            if (custom[c.col.custom].format == "@stars") return star_at(StarStrip{ c.x + 6, std::max(0, c.w - 12) }, x);
        return 0;
    }
    if (!has_stars() || !host()) return 0;
    return star_at(star_strip(host()->bounds().w, m_rows.sc), x);
}

void PlaylistView::on_click(int x, int y, bool dbl, bool shift, bool ctrl) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return;
    int idx = item_at(y);
    if (idx < 0 && dbl) idx = group_first_at(y);
    if (idx < 0) return;
    auto pm = playlist_manager::get();
    const int star = star_under(x);
    if (!dbl && !shift && !ctrl && star) {
        metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, idx);
        if (m_engine) m_engine->set_rating(h, star);
        invalidate();
        return;
    }
    if (shift && m_anchor >= 0) {
        int a = m_anchor < idx ? m_anchor : idx, b = m_anchor < idx ? idx : m_anchor;
        pm->playlist_clear_selection(pl);
        pm->playlist_set_selection(pl, bit_array_range(a, b - a + 1, true), bit_array_true());
    } else if (ctrl) {
        pm->playlist_set_selection_single(pl, idx, !pm->playlist_is_item_selected(pl, idx));
        m_anchor = idx;
    } else {
        pm->playlist_clear_selection(pl);
        pm->playlist_set_selection_single(pl, idx, true);
        m_anchor = idx;
    }
    pm->playlist_set_focus_item(pl, idx);
    if (dbl) pm->playlist_execute_default_action(pl, idx);
    invalidate();
}

void PlaylistView::on_rclick(int x, int y) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return;
    auto pm = playlist_manager::get();
    int idx = item_at(y);
    if (idx >= 0 && !pm->playlist_is_item_selected(pl, idx)) {
        pm->playlist_clear_selection(pl);
        pm->playlist_set_selection_single(pl, idx, true);
        pm->playlist_set_focus_item(pl, idx);
        m_anchor = idx;
        invalidate();
    }
    metadb_handle_list sel; pm->playlist_get_selected_items(pl, sel);
    if (sel.get_count() == 0) return;
    ui::track_context_menu(*host(), x, y, sel);
    invalidate();
}

void PlaylistView::on_wheel(int, int, float notches) {
    m_scroll -= (int)(notches * m_layout.row_h() * 3);
    clamp_scroll();
    invalidate();
}

bool PlaylistView::has_stars() const {
    return m_engine && !m_engine->asset("rating_stars", 0).empty();
}

void PlaylistView::on_mouse_move(int x, int y, unsigned, bool left_down) {
    if (m_rs_col >= 0 && left_down) {
        const std::vector<CustomColumn> custom = custom_columns();
        if (m_rs_col < (int)custom.size()) {
            m_engine->set_view_state("table.widths", set_column_width(m_engine->view_state("table.widths"),
                                                                       custom[m_rs_col].label, m_rs_w + x - m_rs_x));
            invalidate();
        }
        return;
    }
    if (m_table && !left_down) {
        const bool over = y < header_h() && column_resize_handle(columns(host()->bounds().w), x) >= 0;
        if (over != m_resize_cursor) {
            m_resize_cursor = over;
            host()->set_cursor(over ? ui::Cursor::ResizeH : ui::Cursor::Arrow);
        }
    }
    if (m_col_press >= 0 && left_down) {
        if (!m_col_drag && std::abs(x - m_col_press_x) > kDragThreshold) m_col_drag = true;
        if (m_col_drag) {
            const int slot = column_drop_slot(columns(host()->bounds().w), x);
            if (slot != m_col_slot) { m_col_slot = slot; invalidate(); }
            return;
        }
    }
    if (m_press_idx >= 0 && left_down) {
        if (!m_dragging && std::abs(y - m_press_y) > kDragThreshold) {
            m_dragging = true;
            host()->set_timer(kTimerAutoScroll, 50);
        }
        if (m_dragging) {
            m_press_y = y;
            const int d = drop_index_at(y);
            if (d != m_drop_idx) { m_drop_idx = d; invalidate(); }
            return;
        }
    }
    const ColumnRef hc = y >= 0 && y < header_h() ? header_column_at(columns(host()->bounds().w), x) : ColumnRef();
    if (hc != m_hover_col) { m_hover_col = hc; invalidate(); }
    int hr = -1, hs = 0;
    const int idx = item_at(y), star = star_under(x);
    if (idx >= 0 && star) { hr = idx; hs = star; }
    if (hr != m_hover_row || hs != m_hover_stars) {
        m_hover_row = hr; m_hover_stars = hs;
        invalidate();
    }
}

void PlaylistView::on_mouse_leave() {
    if (m_hover_row != -1 || m_hover_col != PlaylistColumn::None) {
        m_hover_row = -1; m_hover_col = PlaylistColumn::None; invalidate();
    }
}

void PlaylistView::on_mouse_down(const ui::MouseEvent& e) {
    const t_size pl = sync_playlist();
    if (e.y < header_h()) {
        if (m_table && e.button == ui::MouseButton::Left) {
            const std::vector<HeaderColumn> cols = columns(host()->bounds().w);
            const int handle = column_resize_handle(cols, e.x);
            if (handle >= 0) {
                m_rs_col = handle; m_rs_x = e.x; m_rs_w = cols[handle].w;
                host()->capture_mouse(true);
                return;
            }
            for (size_t i = 0; i < cols.size(); ++i)
                if (e.x >= cols[i].x && e.x < cols[i].x + cols[i].w) {
                    m_col_press = (int)i; m_col_press_x = e.x; m_col_drag = false; m_col_slot = -1;
                    host()->capture_mouse(true);
                    break;
                }
        } else if (e.button == ui::MouseButton::Left)
            sort_by(header_column_at(columns(host()->bounds().w), e.x));
        else if (e.button == ui::MouseButton::Right) {
            if (m_table) table_header_menu(e.x, e.y);
            else header_menu(e.x, e.y);
        }
        return;
    }
    if (e.button == ui::MouseButton::Left) {
        if (e.double_click) { on_click(e.x, e.y, true, false, false); return; }
        const bool shift = (e.mods & ui::kShift) != 0, ctrl = (e.mods & ui::kCtrl) != 0;
        const int idx = item_at(e.y);
        auto pm = playlist_manager::get();
        const bool onStars = star_under(e.x) != 0;
        m_press_deferred = idx >= 0 && !shift && !ctrl && !onStars && pm->playlist_is_item_selected(pl, idx);
        if (!m_press_deferred) on_click(e.x, e.y, false, shift, ctrl);
        if (idx >= 0 && !onStars && pm->playlist_is_item_selected(pl, idx)) {
            m_press_idx = idx; m_press_y = e.y; m_dragging = false; m_drop_idx = -1;
            host()->capture_mouse(true);
        }
    } else if (e.button == ui::MouseButton::Right) {
        on_rclick(e.x, e.y);
    }
}

void PlaylistView::on_mouse_up(const ui::MouseEvent& e) {
    if (e.button == ui::MouseButton::Left && m_rs_col >= 0) {
        host()->capture_mouse(false);
        m_rs_col = -1;
        invalidate();
        return;
    }
    if (e.button == ui::MouseButton::Left && m_col_press >= 0) {
        host()->capture_mouse(false);
        const std::vector<HeaderColumn> cols = columns(host()->bounds().w);
        const int from = m_col_press, slot = m_col_slot;
        const bool dragged = m_col_drag;
        m_col_press = -1; m_col_drag = false; m_col_slot = -1;
        if (dragged && slot >= 0)
            set_column_order(move_column_order(catalog_columns(), m_engine->view_state("table.cols"), from, slot));
        else if (!dragged && from < (int)cols.size())
            sort_by(cols[from].col);
        invalidate();
        return;
    }
    sync_playlist();
    if (e.button != ui::MouseButton::Left || m_press_idx < 0) return;
    host()->capture_mouse(false);
    host()->kill_timer(kTimerAutoScroll);
    if (m_dragging) finish_drag(e.y);
    else if (m_press_deferred) on_click(e.x, e.y, false, false, false);
    m_press_idx = -1; m_press_deferred = false; m_dragging = false; m_drop_idx = -1;
    invalidate();
}

void PlaylistView::finish_drag(int y) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return;
    auto pm = playlist_manager::get();
    const t_size n = pm->playlist_get_item_count(pl);
    pfc::bit_array_bittable mask(n);
    pm->playlist_get_selection_mask(pl, mask);
    std::vector<bool> sel(n);
    for (t_size i = 0; i < n; ++i) sel[i] = mask.get(i);
    const std::vector<size_t> order = drop_order(sel, (size_t)drop_index_at(y));
    if (order.empty()) return;
    pm->playlist_undo_backup(pl);
    pm->playlist_reorder_items(pl, order.data(), n);
    m_anchor = -1;
}

void PlaylistView::on_timer(int id) {
    if (id == kTimerFind) { host()->kill_timer(kTimerFind); m_find.clear(); return; }
    if (id == kTimerAutoScroll && m_dragging) {
        const int H = host()->bounds().h, old = m_scroll, ROW_H = m_layout.row_h();
        if (m_press_y < header_h() + ROW_H) m_scroll -= ROW_H;
        else if (m_press_y > H - ROW_H) m_scroll += ROW_H;
        clamp_scroll();
        if (m_scroll != old) { m_drop_idx = drop_index_at(m_press_y); invalidate(); }
    }
}

void PlaylistView::on_drop_files(const std::vector<std::string>& paths, int, int y) {
    const t_size pl = sync_playlist();
    const GUID into = pl == pfc_infinite ? pfc::guid_null : m_shownGuid;
    SkinEngine::add_files(paths, (t_size)drop_index_at(y), into);
}

void PlaylistView::move_focus(int idx, unsigned mods) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return;
    auto pm = playlist_manager::get();
    const int n = (int)pm->playlist_get_item_count(pl);
    if (n <= 0) return;
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;
    if (mods & ui::kShift) {
        if (m_anchor < 0) { m_anchor = (int)pm->playlist_get_focus_item(pl); if (m_anchor < 0 || m_anchor >= n) m_anchor = idx; }
        const int a = std::min(m_anchor, idx), b = std::max(m_anchor, idx);
        pm->playlist_set_selection(pl, bit_array_true(), bit_array_range(a, b - a + 1, true));
    } else if (!(mods & ui::kCtrl)) {
        pm->playlist_clear_selection(pl);
        pm->playlist_set_selection_single(pl, idx, true);
        m_anchor = idx;
    }
    pm->playlist_set_focus_item(pl, idx);
    ensure_visible(idx);
}

bool PlaylistView::find_as_you_type(int key) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return false;
    if (!typeahead_key(key, !m_find.empty())) return false;
    m_find += (char)key;
    host()->set_timer(kTimerFind, kFindResetMs);
    auto pm = playlist_manager::get();
    const t_size n = pm->playlist_get_item_count(pl);
    if (!n) return true;
    g_pl.ensure();
    const int hit = typeahead_find(n, pm->playlist_get_focus_item(pl), m_find.size(), [&](size_t i) {
        metadb_handle_ptr h; pm->playlist_get_item_handle(h, pl, i);
        return starts_with_upper(fmt(h, g_pl.title).c_str(), m_find) ||
               starts_with_upper(fmt(h, g_pl.artist).c_str(), m_find);
    });
    if (hit >= 0) move_focus(hit, 0);
    return true;
}

void PlaylistView::before_shortcut(int, unsigned mods) {
    if (m_follow && m_engine && (mods & (ui::kCtrl | ui::kAlt))) m_engine->activate_shown_playlist();
}

bool PlaylistView::on_key_down(int key, unsigned mods) {
    const t_size pl = sync_playlist();
    if (pl == pfc_infinite) return false;
    auto pm = playlist_manager::get();
    if (key == 'A' && (mods & ui::kCtrl) && !(mods & ui::kAlt)) {
        pm->playlist_set_selection(pl, bit_array_true(), bit_array_true());
        invalidate();
        return true;
    }
    if ((key == ui::kKeyDelete || key == ui::kKeyBackspace) && !(mods & (ui::kCtrl | ui::kAlt))) {
        pm->playlist_undo_backup(pl);
        pm->playlist_remove_selection(pl);
        m_anchor = -1;
        invalidate();
        return true;
    }
    if (mods & ui::kAlt) return false;
    const int n = (int)pm->playlist_get_item_count(pl);
    int focus = (int)pm->playlist_get_focus_item(pl);
    if (focus < 0 || focus >= n) focus = -1;
    const int page = std::max(1, view_h() / m_layout.row_h() - 1);
    const int to = list_nav(key, focus, n, page);
    if (to >= 0) { move_focus(to, mods); return true; }
    if (key == ui::kKeyEnter) {
        if (focus >= 0) pm->playlist_execute_default_action(pl, focus);
        return true;
    }
    if (!(mods & ui::kCtrl)) return find_as_you_type(key);
    return false;
}

}
