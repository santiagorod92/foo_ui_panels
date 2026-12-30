#pragma once
#include "../gfx/canvas.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace pui {

constexpr int kZoomMin = 50, kZoomMax = 400;
int clamp_zoom(int pct);
int zoom_step(int pct, int dir);
double zoom_factor_for(int setting_pct, int system_dpi);
int to_device(int logical, double f);
int to_logical(int device, double f);

std::vector<std::string> split_actions(const std::string& s);
void parse_anchor(const std::string& s, std::string& halign, std::string& valign);
void name_hash128(const std::string& name, uint8_t out[16]);

struct WheelAccumulator {
    int rest = 0;
    int take(int delta) {
        if ((delta > 0 && rest < 0) || (delta < 0 && rest > 0)) rest = 0;
        rest += delta;
        const int steps = rest / 120;
        rest -= steps * 120;
        return steps;
    }
};

struct MiniPlan {
    bool act = false;
    bool enter = false;
    int w = 0, h = 0;
};
MiniPlan mini_mode_plan(int curW, int curH, int miniW, int miniH, int savedW, int savedH);

struct SkinSizePlan {
    bool act = false;
    int w = 0, h = 0;
    std::string stamp;
};
SkinSizePlan skin_size_plan(const std::string& dir, const std::vector<int>& size, const std::string& applied);

bool filter_matches(const std::string& filter, const std::string& text);

enum class AlbumSort { Artist, Album, Year, Decade, Added };
AlbumSort album_sort_from(const std::string& s);
const char* album_sort_name(AlbumSort s);

struct AlbumKeys { std::string artist, album, year, added; };
std::vector<size_t> album_view(const std::vector<AlbumKeys>& all, AlbumSort sort, const std::string& filter,
                               const std::vector<int>& album_ranks);
std::string added_from_iso(const std::string& iso);

std::string format_time(double seconds);
double seek_position_at(int x, int width, double length);
double seek_by(double pos, double length, double delta);
std::string seek_tooltip(double at, double length);
std::string volume_label(float db);
float volume_step(float db, int steps);
int wheel_steps(float& acc, float notches);
std::string folder_picker_start(const std::string& current, const std::string& avoid);

enum ResizeEdge : int { kEdgeLeft = 1, kEdgeTop = 2, kEdgeRight = 4, kEdgeBottom = 8 };
struct EdgeRect { int l = 0, t = 0, r = 0, b = 0; };
EdgeRect resize_rect(EdgeRect start, int edges, int dx, int dy, int min_w, int min_h);

struct CacheItem { uint64_t used = 0; size_t bytes = 0; bool in_use = false; };
std::vector<size_t> cache_victims(const std::vector<CacheItem>& items, size_t total, size_t budget);

struct Size2 { int w = 0, h = 0; };
Size2 thumb_size(int w, int h, int side);

struct PanelOverride {
    bool hidden = false, moved = false;
    int x = 0, y = 0, w = 0, h = 0;
};
using PanelOverrides = std::map<std::string, PanelOverride>;
bool panel_action(PanelOverrides& o, const std::string& args);
bool apply_panel_override(const PanelOverrides& o, const std::string& name, int& x, int& y, int& w, int& h);

std::string html_to_text(const std::string& html);

std::string track_identity(const std::string& path);

struct UiFontChoice {
    std::string face;
    float pt = 9;
    float scale = 1;
    std::string platformFace;
    float platformPt = 9;
};
UiFontChoice resolve_ui_font(const std::string& platformFace, float platformPt, const std::string& faceOverride, const std::string& sizeOverride);
void set_ui_font_choice(const UiFontChoice& c);
UiFontChoice ui_font_choice();
gfx::FontSpec ui_font(float px, bool bold = false, bool italic = false);
int ui_scaled(int px);

}
