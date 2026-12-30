#include "script_util.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pui {

namespace {
struct Expr {
    const char* s;
    void skip() { while (*s == ' ') ++s; }
    long number() {
        skip();
        if (*s == '(' || *s == '{') {
            char close = (*s == '(') ? ')' : '}';
            ++s; long v = expr(); skip(); if (*s == close) ++s; return v;
        }
        long sign = 1; if (*s == '-') { sign = -1; ++s; }
        long v = 0; while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); ++s; }
        return sign * v;
    }
    long term() { long v = number();
        for (;;) { skip();
            if (*s == '*') { ++s; v *= number(); }
            else if (*s == '/') { ++s; long d = number(); v = d ? v / d : 0; }
            else if (*s == '%') { ++s; long d = number(); v = d ? v % d : 0; }
            else break; } return v; }
    long expr() { long v = term();
        for (;;) { skip();
            if (*s == '+') { ++s; v += term(); }
            else if (*s == '-') { ++s; v -= term(); }
            else break; } return v; }
};
}

long eval_expr(const std::string& in) { Expr e{ in.c_str() }; return e.expr(); }

gfx::Color parse_rgb(const char* s) {
    int v[4] = { 0,0,0,255 }, n = 0;
    while (*s && n < 4) {
        while (*s && (*s < '0' || *s > '9')) ++s;
        if (!*s) break;
        int x = 0; while (*s >= '0' && *s <= '9') { x = x * 10 + (*s - '0'); ++s; }
        v[n++] = x;
        if (*s == '-') ++s; else break;
    }
    return gfx::Color(v[0], v[1], v[2]);
}

bool parse_config_color(const std::string& v, gfx::Color& out) {
    size_t i = v.find_first_not_of(" \t");
    if (i == std::string::npos) return false;
    if (v[i] == '#') {
        unsigned x = 0;
        if (v.size() - i - 1 < 6 || sscanf(v.c_str() + i + 1, "%6x", &x) != 1) return false;
        out = gfx::Color((x >> 16) & 255, (x >> 8) & 255, x & 255);
        return true;
    }
    int c[3], n = 0; const char* p = v.c_str() + i;
    while (*p && n < 3) {
        while (*p && (*p < '0' || *p > '9')) ++p;
        if (!*p) break;
        c[n++] = (int)strtol(p, const_cast<char**>(&p), 10) & 255;
    }
    if (n != 3) return false;
    out = gfx::Color(c[0], c[1], c[2]);
    return true;
}

bool parse_config_font(const std::string& v, ConfigFont& out) {
    std::vector<std::string> parts;
    size_t start = 0;
    for (size_t comma; (comma = v.find(',', start)) != std::string::npos; start = comma + 1) parts.push_back(v.substr(start, comma - start));
    parts.push_back(v.substr(start));
    for (auto& s : parts) {
        const size_t a = s.find_first_not_of(" \t"), b = s.find_last_not_of(" \t");
        s = a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    }
    if (parts.size() == 1 && parts[0].empty()) return false;
    ConfigFont f;
    f.face = parts[0];
    for (size_t i = 1; i < parts.size(); ++i) {
        std::string w = parts[i];
        for (auto& ch : w) ch = (char)tolower((unsigned char)ch);
        if (!w.empty() && w.find_first_not_of("0123456789") == std::string::npos) f.px = atoi(w.c_str());
        else if (w == "bold") f.style |= 1;
        else if (w == "italic") f.style |= 2;
        else if (w == "underline") f.style |= 4;
        else if (!w.empty()) return false;
    }
    out = f;
    return true;
}

std::vector<std::string> color_config_keys(const std::string& panel, const std::string& role, bool dark) {
    const std::string own = "color." + panel + "." + role, shared = "color." + role;
    if (dark) return { own, shared };
    return { own + ".light", shared + ".light", own, shared };
}

const char* ui_font_kind(int kind) {
    static const char* const kinds[] = { "default", "tabs", "lists", "playlists", "statusbar", "console" };
    return kind >= 0 && kind < 6 ? kinds[kind] : nullptr;
}

std::vector<const char*> ui_colour_roles(int kind) {
    switch (kind) {
    case 0: return { "text" };
    case 1: return { "background" };
    case 2: return { "highlight" };
    case 3: return { "selection", "highlight" };
    case 4: return { "selection_text", "row_text_selected" };
    case 5: return { "inactive_selection" };
    default: return {};
    }
}

bool find_color(const std::string& spec, const char* key, gfx::Color& out) {
    auto p = spec.find(key);
    if (p == std::string::npos) return false;
    const char* v = spec.c_str() + p + strlen(key);
    while (*v == '-' || *v == ' ') ++v;
    if (strncmp(v, "null", 4) == 0) return false;
    out = parse_rgb(v);
    return true;
}

bool parse_argb(const std::string& s, gfx::Color& out, int& alpha) {
    int v[4] = { 0, 0, 0, 0 }, n = 0;
    for (const char* q = s.c_str(); *q && n < 4;) {
        if (*q < '0' || *q > '9') { ++q; continue; }
        v[n++] = atoi(q);
        while (*q >= '0' && *q <= '9') ++q;
    }
    if (n >= 4) { alpha = v[0]; out = gfx::Color(v[1], v[2], v[3]); return true; }
    if (n == 3) { alpha = 255; out = gfx::Color(v[0], v[1], v[2]); return true; }
    return false;
}

unsigned long parse_hex_colorref(const std::string& s) {
    return strtoul(s.c_str(), nullptr, 16);
}

std::string hex_colorref(unsigned long c) {
    char buf[16]; snprintf(buf, sizeof buf, "%lx", c & 0xFFFFFFul); return buf;
}

std::string trailing_literal(const std::string& body) {
    size_t i = 0;
    while (i < body.size()) {
        while (i < body.size() && (body[i] == ' ' || body[i] == '\t' || body[i] == '\r')) ++i;
        if (i >= body.size()) break;
        if (body[i] != '$') return body.substr(i);
        size_t op = body.find('(', i);
        if (op == std::string::npos) return std::string();
        int depth = 1;
        size_t j = op + 1;
        for (; j < body.size() && depth > 0; ++j) {
            if (body[j] == '(') ++depth;
            else if (body[j] == ')') --depth;
        }
        if (depth > 0) return std::string();
        i = j;
    }
    return std::string();
}

std::string clean_action(std::string a) {
    size_t b = a.find_first_not_of(" \t"), e = a.find_last_not_of(" \t");
    if (b == std::string::npos) return {};
    a = a.substr(b, e - b + 1);
    if (a.size() >= 2 && a.front() == '\'' && a.back() == '\'') a = a.substr(1, a.size() - 2);
    return a;
}

std::string unquote(std::string s) {
    if (s.size() >= 2 && s.front() == '\'' && s.back() == '\'') s = s.substr(1, s.size() - 2);
    return s;
}

std::string tf_quote(const std::string& text) {
    std::string out = "'";
    for (char c : text) {
        if (c == '\'') out += "''''";
        else out += c;
    }
    return out + "'";
}

void parse_img_opts(const std::string& o, int& alpha, int& flip) {
    auto a = o.find("alpha-");        if (a != std::string::npos) alpha = atoi(o.c_str() + a + 6);
    auto r = o.find("ROTATEFLIP-");   if (r != std::string::npos) flip  = atoi(o.c_str() + r + 11);
}

unsigned text_opts(const std::string& o) {
    unsigned f = gfx::kEndEllipsis;
    if (o.find("center")  != std::string::npos) f |= gfx::kAlignCenter;
    if (o.find("right")   != std::string::npos) f |= gfx::kAlignRight;
    if (o.find("vcenter") != std::string::npos) f |= gfx::kVCenter | gfx::kSingleLine;
    if (o.find("wrap") != std::string::npos && !(f & gfx::kSingleLine)) f |= gfx::kWordWrap;
    return f;
}

void parse_glow_tail(const std::string& t, int& expand, int& alpha) {
    size_t e = t.find("glowexpand-");
    if (e != std::string::npos) expand = atoi(t.c_str() + e + 11);
    size_t a = t.find("glowalpha-");
    if (a != std::string::npos) alpha = atoi(t.c_str() + a + 10);
}

const char* panel_kind_name(PanelKind k) {
    switch (k) {
    case PanelKind::TrackDisplay: return "Track Display";
    case PanelKind::Seekbar: return "Seekbar";
    case PanelKind::Volume: return "Volume";
    case PanelKind::Playlist: return "Playlist";
    case PanelKind::Spectrum: return "Spectrum";
    case PanelKind::PeakMeter: return "Peak Meter";
    case PanelKind::AlbumArt: return "Album Art";
    case PanelKind::AlbumList: return "Album list";
    case PanelKind::Lyrics: return "Lyric Show";
    case PanelKind::QuickSearch: return "Quick Search";
    case PanelKind::LibraryTree: return "Playlist switcher";
    case PanelKind::Biography: return "Biography";
    case PanelKind::PlaylistManager: return "Playlist Manager";
    case PanelKind::Embedded: return "UI element";
    }
    return "?";
}

PanelKind panel_kind(const std::string& type, PanelZ* z) {
    auto has = [&](const char* k) { return type.find(k) != std::string::npos; };
    PanelZ zz = PanelZ::Child;
    PanelKind k;
    std::string lowered = type;
    for (auto& c : lowered) c = (char)tolower((unsigned char)c);
    const bool manager = lowered.find("playlist manager") != std::string::npos;
    if (manager)                                                   k = PanelKind::PlaylistManager;
    else if (has("Playlist switcher") || has("Library Filter"))    k = PanelKind::LibraryTree;
    else if (has("Quick Search"))                                  { k = PanelKind::QuickSearch; zz = PanelZ::Top; }
    else if (has("Lyric"))                                         k = PanelKind::Lyrics;
    else if (has("Biography"))                                     k = PanelKind::Biography;
    else if (has("Track Display"))                                 k = PanelKind::TrackDisplay;
    else if (has("Seek"))                                          { k = PanelKind::Seekbar; zz = PanelZ::Bottom; }
    else if (has("Volume"))                                        { k = PanelKind::Volume; zz = PanelZ::Bottom; }
    else if (has("Table Playlist") || has("Single Column Playlist") || has("ELPlaylist")) { k = PanelKind::Playlist; zz = PanelZ::Bottom; }
    else if (has("Album list") || has("Graphical Browser") || has("Chronflow")) k = PanelKind::AlbumList;
    else if (has("Peakmeter") || has("Peak Meter"))                { k = PanelKind::PeakMeter; zz = PanelZ::Top; }
    else if (has("Album Art"))                                     k = PanelKind::AlbumArt;
    else if (type != "spectrum-analyzer" && (has("spectrum") || has("Spectrum"))) { k = PanelKind::Spectrum; zz = PanelZ::Top; }
    else                                                           { k = PanelKind::Embedded; zz = PanelZ::Bottom; }
    if (z) *z = zz;
    return k;
}

const char* map_type(const std::string& t) {
    auto has = [&](const char* k) { return t.find(k) != std::string::npos; };
    if (panel_kind(t) == PanelKind::PlaylistManager) return nullptr;
    if (has("Channel spectrum") || t == "Spectrum" || t == "spectrum-analyzer") return "Spectrum";
    if (t == "album-art-extended") return "Album Art (Extended)";
    if (has("Table Playlist")) return nullptr;
    if (has("Single Column Playlist") || has("ELPlaylist")) return "Playlist View";
    if (has("Track Display") || has("Peakmeter") || has("Peak Meter") || has("Album Art") || has("Lyric") || has("Playlist switcher") || has("Seek") || has("Volume") || has("Chronflow") ||
        has("Quick Search") || has("Album list") || has("Graphical Browser") || has("Biography") || has("Library Filter"))
        return nullptr;
    return t.c_str();
}

std::string menu_label(const char* s) {
    std::string out;
    for (; *s; ++s) {
        if (*s == '&') { if (s[1] == '&') out += *++s; continue; }
        out += (char)tolower((unsigned char)*s);
    }
    return out;
}

int best_menu_match(const std::vector<std::string>& paths, const std::string& action) {
    const std::string want = menu_label(action.c_str());
    const std::string tail = "/" + want;
    int best = -1; size_t bestLen = 0;
    for (size_t i = 0; i < paths.size(); ++i) {
        const std::string& path = paths[i];
        if (path == want) return (int)i;
        if (path.size() > tail.size() && path.compare(path.size() - tail.size(), tail.size(), tail) == 0
            && (best < 0 || path.size() < bestLen)) { best = (int)i; bestLen = path.size(); }
    }
    return best;
}

namespace {

size_t skip_quote(const std::string& s, size_t i) {
    const size_t e = s.find('\'', i + 1);
    return e == std::string::npos ? s.size() : e + 1;
}

size_t call_end(const std::string& s, size_t open) {
    int depth = 0;
    for (size_t i = open; i < s.size();) {
        const char c = s[i];
        if (c == '\'') { i = skip_quote(s, i); continue; }
        if (c == '(') ++depth;
        else if (c == ')' && --depth == 0) return i;
        ++i;
    }
    return std::string::npos;
}

std::vector<std::pair<size_t, size_t>> split_args(const std::string& s, size_t open, size_t close) {
    std::vector<std::pair<size_t, size_t>> out;
    int depth = 0;
    size_t start = open + 1;
    for (size_t i = open + 1; i < close;) {
        const char c = s[i];
        if (c == '\'') { i = skip_quote(s, i); continue; }
        if (c == '(') ++depth;
        else if (c == ')') --depth;
        else if (c == ',' && depth == 0) { out.push_back({ start, i }); start = i + 1; }
        ++i;
    }
    out.push_back({ start, close });
    return out;
}

bool starts_call(const std::string& s, size_t i, const char* name) {
    const size_t n = strlen(name);
    if (i + n >= s.size() || s[i] != '$' || s[i + n] != '(') return false;
    for (size_t k = 1; k < n; ++k)
        if (tolower((unsigned char)s[i + k]) != name[k]) return false;
    return true;
}

std::string quote_images(const std::string& arg) {
    std::string out;
    for (size_t i = 0; i < arg.size();) {
        if (arg[i] == '\'') { const size_t e = skip_quote(arg, i); out.append(arg, i, e - i); i = e; continue; }
        if (!starts_call(arg, i, "$imageabs2")) { out += arg[i++]; continue; }
        const size_t open = i + 10, close = call_end(arg, open);
        if (close == std::string::npos) { out.append(arg, i, std::string::npos); break; }
        out += "'$imageabs2('";
        const auto parts = split_args(arg, open, close);
        for (size_t k = 0; k < parts.size(); ++k) {
            if (k) out += "','";
            out.append(arg, parts[k].first, parts[k].second - parts[k].first);
        }
        out += "')'";
        i = close + 1;
    }
    return out;
}

}

std::string defer_button_images(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        if (s[i] == '\'') { const size_t e = skip_quote(s, i); out.append(s, i, e - i); i = e; continue; }
        const char* name = starts_call(s, i, "$button2") ? "$button2" : starts_call(s, i, "$button") ? "$button" : nullptr;
        if (!name) { out += s[i++]; continue; }
        const size_t open = i + strlen(name), close = call_end(s, open);
        if (close == std::string::npos) { out.append(s, i, std::string::npos); break; }
        const auto parts = split_args(s, open, close);
        out.append(s, i, open + 1 - i);
        for (size_t k = 0; k < parts.size(); ++k) {
            if (k) out += ',';
            const std::string arg = s.substr(parts[k].first, parts[k].second - parts[k].first);
            out += (k == 6 || k == 7) ? quote_images(arg) : defer_button_images(arg);
        }
        out += ')';
        i = close + 1;
    }
    return out;
}

}
