#include "gdi_canvas.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <vector>

namespace pui::gfx {

namespace {

std::wstring widen(std::string_view s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n > 0 ? n : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

UINT dt_flags(unsigned f) {
    UINT d = DT_NOPREFIX;
    if (f & kAlignCenter) d |= DT_CENTER;
    if (f & kAlignRight) d |= DT_RIGHT;
    if (f & kVCenter) d |= DT_VCENTER;
    if (f & kSingleLine) d |= DT_SINGLELINE;
    if (f & kNoClip) d |= DT_NOCLIP;
    if (f & kEndEllipsis) d |= DT_END_ELLIPSIS;
    if (f & kWordEllipsis) d |= DT_WORD_ELLIPSIS;
    if (f & kWordWrap) d |= DT_WORDBREAK;
    return d;
}

RECT to_rect(const Rect& r) { return RECT{ r.x, r.y, r.x + r.w, r.y + r.h }; }

ULONG_PTR g_gdipToken = 0;
bool g_gdipStarted = false;
std::mutex g_gdipMx;

void ensure_gdiplus() {
    std::lock_guard<std::mutex> lk(g_gdipMx);
    if (g_gdipStarted) return;
    Gdiplus::GdiplusStartupInput in;
    if (Gdiplus::GdiplusStartup(&g_gdipToken, &in, nullptr) == Gdiplus::Ok) g_gdipStarted = true;
}

class GdipImage : public Image {
public:
    explicit GdipImage(std::unique_ptr<Gdiplus::Bitmap> b) : m_bmp(std::move(b)) {}
    int width() const override { return (int)m_bmp->GetWidth(); }
    int height() const override { return (int)m_bmp->GetHeight(); }
    Color average_color() const override {
        Gdiplus::Bitmap tiny(1, 1, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&tiny);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(m_bmp.get(), Gdiplus::Rect(0, 0, 1, 1), 0, 0, width(), height(), Gdiplus::UnitPixel);
        Gdiplus::Color c;
        if (tiny.GetPixel(0, 0, &c) != Gdiplus::Ok) return Color();
        return Color(c.GetR(), c.GetG(), c.GetB());
    }
    Gdiplus::Bitmap* bitmap() const { return m_bmp.get(); }
    ~GdipImage() override {
        if (m_dib) DeleteObject(m_dib);
        std::lock_guard<std::mutex> lk(g_gdipMx);
        if (g_gdipStarted) m_bmp.reset();
        else (void)m_bmp.release();
    }
    HBITMAP dib() const {
        std::call_once(m_dibOnce, [this] {
            const UINT w = m_bmp->GetWidth(), h = m_bmp->GetHeight();
            BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
            bi.bmiHeader.biWidth = (LONG)w; bi.bmiHeader.biHeight = -(LONG)h; bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            HBITMAP dib = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (!dib) return;
            Gdiplus::BitmapData bd = {};
            bd.Width = w; bd.Height = h; bd.Stride = (INT)w * 4; bd.PixelFormat = PixelFormat32bppPARGB; bd.Scan0 = bits;
            Gdiplus::Rect all(0, 0, (INT)w, (INT)h);
            if (m_bmp->LockBits(&all, Gdiplus::ImageLockModeRead | Gdiplus::ImageLockModeUserInputBuf,
                                PixelFormat32bppPARGB, &bd) != Gdiplus::Ok) { DeleteObject(dib); return; }
            m_bmp->UnlockBits(&bd);
            m_dib = dib;
        });
        return m_dib;
    }
private:
    std::unique_ptr<Gdiplus::Bitmap> m_bmp;
    mutable std::once_flag m_dibOnce;
    mutable HBITMAP m_dib = nullptr;
};

class DibImage : public Image {
public:
    DibImage(int w, int h, int pw, int ph, double scale)
        : m_w(w), m_h(h), m_pw(pw), m_ph(ph), m_scale(scale), m_px((size_t)pw * ph) {}
    int width() const override { return m_w; }
    int height() const override { return m_h; }
    int pixel_width() const { return m_pw; }
    int pixel_height() const { return m_ph; }
    double scale() const { return m_scale; }
    Color average_color() const override {
        unsigned long long r = 0, g = 0, b = 0;
        for (uint32_t p : m_px) { r += (p >> 16) & 0xFF; g += (p >> 8) & 0xFF; b += p & 0xFF; }
        const size_t n = m_px.empty() ? 1 : m_px.size();
        return Color((int)(r / n), (int)(g / n), (int)(b / n));
    }
    BITMAPINFO info() const {
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = m_pw; bi.bmiHeader.biHeight = -m_ph; bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        return bi;
    }
    uint32_t* bits() { return m_px.data(); }
    const uint32_t* bits() const { return m_px.data(); }
private:
    int m_w, m_h, m_pw, m_ph;
    double m_scale;
    std::vector<uint32_t> m_px;
};

std::map<std::string, HFONT> g_fonts;
std::vector<HFONT> g_retiredFonts;
std::mutex g_fontMx;

HFONT cached_font(const std::wstring& face, int height, bool bold, bool italic, bool underline) {
    std::string key;
    key.reserve(face.size() * 2 + 16);
    for (wchar_t c : face) { key.push_back((char)(c & 0xFF)); key.push_back((char)(c >> 8)); }
    key += '|' + std::to_string(height) + (bold ? "b" : "") + (italic ? "i" : "") + (underline ? "u" : "");
    std::lock_guard<std::mutex> lk(g_fontMx);
    auto it = g_fonts.find(key);
    if (it != g_fonts.end()) return it->second;
    HFONT f = CreateFontW(height, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, italic ? TRUE : FALSE,
                          underline ? TRUE : FALSE, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face.c_str());
    g_fonts[key] = f;
    return f;
}

int CALLBACK font_found(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM found) {
    *(bool*)found = true;
    return 0;
}

bool font_installed(const std::wstring& face) {
    if (face.empty() || face.size() >= LF_FACESIZE) return false;
    static std::map<std::wstring, bool> known;
    static std::mutex mx;
    std::lock_guard<std::mutex> lk(mx);
    auto it = known.find(face);
    if (it != known.end()) return it->second;
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy_s(lf.lfFaceName, face.c_str(), _TRUNCATE);
    bool found = false;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &lf, font_found, (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    known[face] = found;
    return found;
}

std::wstring system_face() {
    NONCLIENTMETRICSW m{};
    m.cbSize = sizeof m;
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof m, &m, 0) && m.lfMessageFont.lfFaceName[0]) return m.lfMessageFont.lfFaceName;
    return L"Tahoma";
}

bool symbol_face(const std::wstring& face) {
    std::wstring f = face;
    for (auto& c : f) c = (c >= L'A' && c <= L'Z') ? (wchar_t)(c + 32) : c;
    return f.find(L"symbol") != std::wstring::npos || f.find(L"emoji") != std::wstring::npos ||
           f.find(L"icons") != std::wstring::npos || f.find(L"mdl2") != std::wstring::npos || f == L"marlett";
}

std::wstring usable_face(const std::wstring& want) {
    if (!want.empty() && font_installed(want)) return want;
    if (!want.empty() && symbol_face(want))
        for (const wchar_t* c : { L"Segoe UI Symbol", L"Noto Sans Symbols 2", L"Symbola", L"DejaVu Sans" })
            if (font_installed(c)) return c;
    std::wstring d = widen(default_face());
    return !d.empty() && font_installed(d) ? d : system_face();
}

bool same_face(const wchar_t* got, const std::wstring& want) {
    auto lower = [](wchar_t c) { return (c >= L'A' && c <= L'Z') ? (wchar_t)(c + 32) : c; };
    size_t i = 0;
    for (; got[i] && i < want.size(); ++i) if (lower(got[i]) != lower(want[i])) return false;
    return !got[i] && i == want.size();
}

}

namespace {

class PixelsCanvas : public Canvas {
public:
    PixelsCanvas(Pixels& px, double scale) : m_px(px) {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = px.w;
        bi.bmiHeader.biHeight = -px.h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        const size_t n = (size_t)px.w * px.h;
        for (int k = 0; k < 2; ++k) {
            m_dc[k] = CreateCompatibleDC(nullptr);
            void* bits = nullptr;
            m_bmp[k] = CreateDIBSection(m_dc[k], &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            m_bits[k] = static_cast<uint32_t*>(bits);
            if (!m_bmp[k]) continue;
            m_old[k] = SelectObject(m_dc[k], m_bmp[k]);
            for (size_t i = 0; i < n; ++i) {
                const uint32_t p = px.pargb[i];
                const uint32_t under = k ? 255 - (p >> 24) : 0;
                m_bits[k][i] = (p & 0xFFFFFFu) + under * 0x010101u;
            }
            m_canvas[k] = std::make_unique<GdiCanvas>(m_dc[k], px.w, px.h, scale);
        }
    }
    ~PixelsCanvas() override {
        m_canvas[0].reset();
        m_canvas[1].reset();
        GdiFlush();
        if (m_bits[0] && m_bits[1]) {
            const size_t n = (size_t)m_px.w * m_px.h;
            for (size_t i = 0; i < n; ++i) {
                const uint32_t b = m_bits[0][i], w = m_bits[1][i];
                int cover = 0;
                for (int s = 0; s < 24; s += 8) cover += 255 - std::clamp((int)((w >> s) & 0xFF) - (int)((b >> s) & 0xFF), 0, 255);
                const uint32_t a = (uint32_t)((cover + 1) / 3);
                uint32_t out = a << 24;
                for (int s = 0; s < 24; s += 8) out |= std::min((b >> s) & 0xFF, a) << s;
                m_px.pargb[i] = out;
            }
        }
        for (int k = 0; k < 2; ++k) {
            if (m_old[k]) SelectObject(m_dc[k], m_old[k]);
            if (m_bmp[k]) DeleteObject(m_bmp[k]);
            if (m_dc[k]) DeleteDC(m_dc[k]);
        }
    }
    bool ok() const { return m_canvas[0] && m_canvas[1]; }

    int width() const override { return m_canvas[0]->width(); }
    int height() const override { return m_canvas[0]->height(); }
    int dpi() const override { return m_canvas[0]->dpi(); }
    double device_scale() const override { return m_canvas[0]->device_scale(); }

    void fill_rect(const Rect& r, Color c) override { both([&](Canvas& cv) { cv.fill_rect(r, c); }); }
    void fill_rect_alpha(const Rect& r, Color c, int alpha) override { both([&](Canvas& cv) { cv.fill_rect_alpha(r, c, alpha); }); }
    void frame_rect(const Rect& r, Color c) override { both([&](Canvas& cv) { cv.frame_rect(r, c); }); }
    void fill_round_rect(const Rect& r, int rx, int ry, Color c) override { both([&](Canvas& cv) { cv.fill_round_rect(r, rx, ry, c); }); }
    void gradient_v(const Rect& r, Color top, Color bottom) override { both([&](Canvas& cv) { cv.gradient_v(r, top, bottom); }); }
    void line(int x0, int y0, int x1, int y1, Color c) override { both([&](Canvas& cv) { cv.line(x0, y0, x1, y1, c); }); }
    void fill_polygon(const PointF* pts, int n, Color c) override { both([&](Canvas& cv) { cv.fill_polygon(pts, n, c); }); }
    bool set_font(const FontSpec& spec) override {
        bool r = false;
        both([&](Canvas& cv) { r = cv.set_font(spec); });
        return r;
    }
    void draw_text(std::string_view text, const Rect& r, unsigned flags, Color c) override {
        both([&](Canvas& cv) { cv.draw_text(text, r, flags, c); });
    }
    int text_width(std::string_view text) override { return m_canvas[0]->text_width(text); }
    int text_height(std::string_view text, int w, unsigned flags) override { return m_canvas[0]->text_height(text, w, flags); }
    bool text_coverage(std::string_view text, const Rect& r, unsigned flags, const Rect& area, std::vector<uint8_t>& mask) override {
        return m_canvas[0]->text_coverage(text, r, flags, area, mask);
    }
    void blend_argb(const Rect& dst, const uint32_t* px, int stride) override { both([&](Canvas& cv) { cv.blend_argb(dst, px, stride); }); }
    void draw_image(const Image& img, const RectF& dst, const RectF& src, int alpha, bool flip_v, Interp interp) override {
        both([&](Canvas& cv) { cv.draw_image(img, dst, src, alpha, flip_v, interp); });
    }
    ImagePtr snapshot(const Rect& r) override { return m_canvas[0]->snapshot(r); }
    void push_clip(const Rect& r) override { both([&](Canvas& cv) { cv.push_clip(r); }); }
    void pop_clip() override { both([](Canvas& cv) { cv.pop_clip(); }); }

private:
    template <typename F>
    void both(F&& f) {
        f(*m_canvas[0]);
        f(*m_canvas[1]);
    }
    Pixels& m_px;
    HDC m_dc[2] = {};
    HBITMAP m_bmp[2] = {};
    HGDIOBJ m_old[2] = {};
    uint32_t* m_bits[2] = {};
    std::unique_ptr<GdiCanvas> m_canvas[2];
};

}

bool image_pixels(const Image& img, Pixels& out) {
    if (auto* d = dynamic_cast<const DibImage*>(&img)) {
        out.w = d->pixel_width();
        out.h = d->pixel_height();
        out.pargb.assign(d->bits(), d->bits() + (size_t)out.w * out.h);
        for (uint32_t& p : out.pargb) p |= 0xFF000000u;
        return true;
    }
    auto* g = dynamic_cast<const GdipImage*>(&img);
    if (!g) return false;
    ensure_gdiplus();
    Gdiplus::Bitmap* b = g->bitmap();
    const int w = (int)b->GetWidth(), h = (int)b->GetHeight();
    if (w <= 0 || h <= 0) return false;
    out.w = w;
    out.h = h;
    out.pargb.assign((size_t)w * h, 0);
    Gdiplus::BitmapData bd = {};
    bd.Width = (UINT)w; bd.Height = (UINT)h; bd.Stride = w * 4; bd.PixelFormat = PixelFormat32bppPARGB; bd.Scan0 = out.pargb.data();
    Gdiplus::Rect all(0, 0, w, h);
    if (b->LockBits(&all, Gdiplus::ImageLockModeRead | Gdiplus::ImageLockModeUserInputBuf, PixelFormat32bppPARGB, &bd) != Gdiplus::Ok)
        return false;
    b->UnlockBits(&bd);
    return true;
}

ImagePtr image_from_pixels(const Pixels& px) {
    if (px.w <= 0 || px.h <= 0 || px.pargb.size() < (size_t)px.w * px.h) return nullptr;
    ensure_gdiplus();
    auto bmp = std::make_unique<Gdiplus::Bitmap>(px.w, px.h, PixelFormat32bppPARGB);
    if (bmp->GetLastStatus() != Gdiplus::Ok) return nullptr;
    Gdiplus::BitmapData bd = {};
    bd.Width = (UINT)px.w; bd.Height = (UINT)px.h; bd.Stride = px.w * 4; bd.PixelFormat = PixelFormat32bppPARGB;
    bd.Scan0 = const_cast<uint32_t*>(px.pargb.data());
    Gdiplus::Rect all(0, 0, px.w, px.h);
    if (bmp->LockBits(&all, Gdiplus::ImageLockModeWrite | Gdiplus::ImageLockModeUserInputBuf, PixelFormat32bppPARGB, &bd) != Gdiplus::Ok)
        return nullptr;
    bmp->UnlockBits(&bd);
    return std::make_shared<GdipImage>(std::move(bmp));
}

std::unique_ptr<Canvas> pixels_canvas(Pixels& px, double scale) {
    if (px.w <= 0 || px.h <= 0 || px.pargb.size() < (size_t)px.w * px.h) return nullptr;
    auto c = std::make_unique<PixelsCanvas>(px, scale > 0.01 ? scale : 1.0);
    if (!c->ok()) return nullptr;
    return c;
}

ImagePtr resample_image(const Image& img, int pw, int ph) {
    ensure_gdiplus();
    Gdiplus::Bitmap* src = nullptr;
    if (auto* g = dynamic_cast<const GdipImage*>(&img)) src = g->bitmap();
    if (!src || pw <= 0 || ph <= 0) return nullptr;
    auto out = std::make_unique<Gdiplus::Bitmap>(pw, ph, PixelFormat32bppPARGB);
    if (out->GetLastStatus() != Gdiplus::Ok) return nullptr;
    {
        Gdiplus::Graphics g(out.get());
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::ImageAttributes ia;
        ia.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        g.DrawImage(src, Gdiplus::Rect(0, 0, pw, ph), 0, 0, (INT)src->GetWidth(), (INT)src->GetHeight(),
                    Gdiplus::UnitPixel, &ia);
    }
    return std::make_shared<GdipImage>(std::move(out));
}

bool encode_png_file(const Image& img, const std::string& utf8_path, int maxWidth) {
    ensure_gdiplus();
    std::unique_ptr<Gdiplus::Bitmap> tmp;
    Gdiplus::Bitmap* src = nullptr;
    if (auto* g = dynamic_cast<const GdipImage*>(&img)) src = g->bitmap();
    else if (auto* d = dynamic_cast<const DibImage*>(&img)) {
        tmp = std::make_unique<Gdiplus::Bitmap>(d->pixel_width(), d->pixel_height(), d->pixel_width() * 4,
                                                PixelFormat32bppRGB, (BYTE*)d->bits());
        src = tmp.get();
    }
    if (!src || src->GetWidth() == 0 || src->GetHeight() == 0) return false;
    const int sw = (int)src->GetWidth(), sh = (int)src->GetHeight();
    const int tw = std::min(sw, std::max(1, maxWidth)), th = std::max(1, sh * tw / sw);
    Gdiplus::Bitmap out(tw, th, PixelFormat32bppRGB);
    {
        Gdiplus::Graphics g(&out);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(src, Gdiplus::Rect(0, 0, tw, th), 0, 0, sw, sh, Gdiplus::UnitPixel);
    }
    static const CLSID kPng = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
    return out.Save(widen(utf8_path).c_str(), &kPng, nullptr) == Gdiplus::Ok;
}

ImagePtr decode_image_file(const std::string& utf8_path) {
    ensure_gdiplus();
    auto bmp = std::make_unique<Gdiplus::Bitmap>(widen(utf8_path).c_str());
    if (bmp->GetLastStatus() != Gdiplus::Ok) return nullptr;
    return std::make_shared<GdipImage>(std::move(bmp));
}

ImagePtr decode_image_memory(const void* data, size_t size) {
    ensure_gdiplus();
    ImagePtr out;
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!hg) return nullptr;
    if (void* p = GlobalLock(hg)) { memcpy(p, data, size); GlobalUnlock(hg); }
    IStream* stream = nullptr;
    if (CreateStreamOnHGlobal(hg, TRUE, &stream) == S_OK) {
        auto b = std::make_unique<Gdiplus::Bitmap>(stream);
        if (b->GetLastStatus() == Gdiplus::Ok) out = std::make_shared<GdipImage>(std::move(b));
        stream->Release();
    } else {
        GlobalFree(hg);
    }
    return out;
}

void platform_images_shutdown() {
    std::lock_guard<std::mutex> lk(g_gdipMx);
    if (g_gdipStarted) { Gdiplus::GdiplusShutdown(g_gdipToken); g_gdipStarted = false; }
}

void gdi_fonts_shutdown() {
    std::lock_guard<std::mutex> lk(g_fontMx);
    for (auto& kv : g_fonts) if (kv.second) DeleteObject(kv.second);
    g_fonts.clear();
    for (HFONT f : g_retiredFonts) DeleteObject(f);
    g_retiredFonts.clear();
}

void register_font_alias(const std::string&, const std::string&) {}

void fonts_changed() {
    std::lock_guard<std::mutex> lk(g_fontMx);
    for (auto& kv : g_fonts) if (kv.second) g_retiredFonts.push_back(kv.second);
    g_fonts.clear();
}

GdiCanvas::GdiCanvas(HDC dc, int w, int h, double scale) : m_dc(dc) {
    m_dpi = 96;
    m_scale = scale > 0.01 ? scale : 1.0;
    m_lw = (int)std::ceil(w / m_scale);
    m_lh = (int)std::ceil(h / m_scale);
    SetBkMode(m_dc, TRANSPARENT);
    if (m_scale != 1.0) {
        m_oldMode = SetGraphicsMode(m_dc, GM_ADVANCED);
        GetWorldTransform(m_dc, &m_oldXform);
        XFORM x = { (FLOAT)m_scale, 0, 0, (FLOAT)m_scale, 0, 0 };
        SetWorldTransform(m_dc, &x);
    }
}

GdiCanvas::~GdiCanvas() {
    if (m_oldFont) SelectObject(m_dc, m_oldFont);
    if (m_scale != 1.0) {
        SetWorldTransform(m_dc, &m_oldXform);
        if (m_oldMode) SetGraphicsMode(m_dc, m_oldMode);
    }
}

void GdiCanvas::push_clip(const Rect& r) {
    SaveDC(m_dc);
    IntersectClipRect(m_dc, r.x, r.y, r.right(), r.bottom());
}

void GdiCanvas::pop_clip() {
    RestoreDC(m_dc, -1);
    if (m_font) SelectObject(m_dc, m_font);
}

void GdiCanvas::fill_rect(const Rect& r, Color c) {
    if (r.empty()) return;
    RECT rc = to_rect(r);
    HBRUSH b = CreateSolidBrush(to_colorref(c)); FillRect(m_dc, &rc, b); DeleteObject(b);
}

void GdiCanvas::fill_rect_alpha(const Rect& r, Color c, int alpha) {
    if (r.empty() || alpha <= 0) return;
    if (alpha >= 255) { fill_rect(r, c); return; }
    HDC md = CreateCompatibleDC(m_dc);
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = 1; bi.bmiHeader.biHeight = 1; bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(md, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bits) { unsigned char* px = (unsigned char*)bits; px[0] = c.b; px[1] = c.g; px[2] = c.r; px[3] = 255; }
    HGDIOBJ ob = SelectObject(md, bmp);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, 0 };
    AlphaBlend(m_dc, r.x, r.y, r.w, r.h, md, 0, 0, 1, 1, bf);
    SelectObject(md, ob); DeleteObject(bmp); DeleteDC(md);
}

void GdiCanvas::frame_rect(const Rect& r, Color c) {
    RECT rc = to_rect(r);
    HBRUSH b = CreateSolidBrush(to_colorref(c)); FrameRect(m_dc, &rc, b); DeleteObject(b);
}

void GdiCanvas::fill_round_rect(const Rect& r, int rx, int ry, Color c) {
    HBRUSH b = CreateSolidBrush(to_colorref(c)); HPEN pen = CreatePen(PS_SOLID, 1, to_colorref(c));
    HGDIOBJ ob = SelectObject(m_dc, b), op = SelectObject(m_dc, pen);
    RoundRect(m_dc, r.x, r.y, r.x + r.w, r.y + r.h, rx, ry);
    SelectObject(m_dc, ob); SelectObject(m_dc, op); DeleteObject(b); DeleteObject(pen);
}

void GdiCanvas::gradient_v(const Rect& r, Color c1, Color c2) {
    if (r.empty()) return;
    TRIVERTEX v[2] = {
        { r.x,       r.y,       (COLOR16)(c1.r << 8), (COLOR16)(c1.g << 8), (COLOR16)(c1.b << 8), 0 },
        { r.right(), r.bottom(), (COLOR16)(c2.r << 8), (COLOR16)(c2.g << 8), (COLOR16)(c2.b << 8), 0 },
    };
    GRADIENT_RECT gr = { 0, 1 };
    GradientFill(m_dc, v, 2, &gr, 1, GRADIENT_FILL_RECT_V);
}

void GdiCanvas::line(int x0, int y0, int x1, int y1, Color c) {
    HPEN pen = CreatePen(PS_SOLID, 1, to_colorref(c));
    HGDIOBJ op = SelectObject(m_dc, pen);
    MoveToEx(m_dc, x0, y0, nullptr); LineTo(m_dc, x1, y1);
    SelectObject(m_dc, op); DeleteObject(pen);
}

void GdiCanvas::fill_polygon(const PointF* pts, int n, Color c) {
    if (n < 3) return;
    std::vector<POINT> q(n);
    for (int i = 0; i < n; ++i) q[i] = POINT{ (LONG)pts[i].x, (LONG)pts[i].y };
    HBRUSH b = CreateSolidBrush(to_colorref(c)); HGDIOBJ ob = SelectObject(m_dc, b);
    HGDIOBJ op = SelectObject(m_dc, GetStockObject(NULL_PEN));
    Polygon(m_dc, q.data(), n);
    SelectObject(m_dc, ob); SelectObject(m_dc, op); DeleteObject(b);
}

std::wstring installed_face(const std::string& face) { return usable_face(widen(face)); }

bool GdiCanvas::set_font(const FontSpec& spec) {
    int h = spec.points ? -MulDiv((int)(spec.size + 0.5f), m_dpi, 72) : -(int)(spec.size + 0.5f);
    const std::wstring want = widen(spec.face);
    const std::wstring face = usable_face(want);
    m_symbols = face != want ? symbol_font(spec.face) : SymbolFont::None;
    HFONT f = cached_font(face, h, spec.bold, spec.italic, spec.underline);
    if (!f) return false;
    HGDIOBJ old = SelectObject(m_dc, f);
    if (!m_oldFont) m_oldFont = old;
    m_font = f;
    if (want.empty()) return true;
    wchar_t got[LF_FACESIZE]; got[0] = 0;
    GetTextFaceW(m_dc, LF_FACESIZE, got);
    return same_face(got, want);
}

void GdiCanvas::draw_text(std::string_view text, const Rect& r, unsigned flags, Color c) {
    std::wstring w = widen(symbol_text(text, m_symbols));
    RECT rc = to_rect(r);
    SetTextColor(m_dc, to_colorref(c));
    DrawTextW(m_dc, w.c_str(), (int)w.size(), &rc, dt_flags(flags));
}

int GdiCanvas::text_width(std::string_view text) {
    std::wstring w = widen(symbol_text(text, m_symbols));
    SIZE sz{}; GetTextExtentPoint32W(m_dc, w.c_str(), (int)w.size(), &sz);
    return sz.cx;
}

int GdiCanvas::text_height(std::string_view text, int w, unsigned flags) {
    std::wstring ws = widen(symbol_text(text, m_symbols));
    if (ws.empty()) ws = L" ";
    RECT rc = { 0, 0, w, 0 };
    DrawTextW(m_dc, ws.c_str(), (int)ws.size(), &rc, dt_flags(flags) | DT_CALCRECT);
    return rc.bottom - rc.top;
}

bool GdiCanvas::text_coverage(std::string_view text, const Rect& r, unsigned flags,
                              const Rect& area, std::vector<uint8_t>& mask) {
    const int W = area.w, H = area.h;
    if (W <= 0 || H <= 0 || !m_font) return false;
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    HDC md = CreateCompatibleDC(m_dc);
    void* mbits = nullptr;
    HBITMAP mb = CreateDIBSection(md, &bi, DIB_RGB_COLORS, &mbits, nullptr, 0);
    if (!mb) { DeleteDC(md); return false; }
    HGDIOBJ omb = SelectObject(md, mb);
    memset(mbits, 0, (size_t)W * H * 4);
    HGDIOBJ of = SelectObject(md, m_font);
    SetBkMode(md, TRANSPARENT); SetTextColor(md, RGB(255, 255, 255));
    RECT tr = { r.x - area.x, r.y - area.y, r.right() - area.x, r.bottom() - area.y };
    std::wstring w = widen(symbol_text(text, m_symbols));
    DrawTextW(md, w.c_str(), (int)w.size(), &tr, dt_flags(flags));
    SelectObject(md, of);
    const uint32_t* px = (const uint32_t*)mbits;
    mask.assign((size_t)W * H, 0);
    for (size_t i = 0; i < mask.size(); ++i) {
        uint32_t c = px[i];
        mask[i] = (uint8_t)std::max({ (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF });
    }
    SelectObject(md, omb); DeleteObject(mb); DeleteDC(md);
    return true;
}

void GdiCanvas::blend_argb(const Rect& dst, const uint32_t* src, int stride) {
    if (dst.empty()) return;
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = dst.w; bi.bmiHeader.biHeight = -dst.h; bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    HDC md = CreateCompatibleDC(m_dc);
    void* bits = nullptr;
    HBITMAP mb = CreateDIBSection(md, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!mb) { DeleteDC(md); return; }
    for (int y = 0; y < dst.h; ++y)
        memcpy((uint32_t*)bits + (size_t)y * dst.w, src + (size_t)y * stride, (size_t)dst.w * 4);
    HGDIOBJ omb = SelectObject(md, mb);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    AlphaBlend(m_dc, dst.x, dst.y, dst.w, dst.h, md, 0, 0, dst.w, dst.h, bf);
    SelectObject(md, omb); DeleteObject(mb); DeleteDC(md);
}

void GdiCanvas::draw_image(const Image& img, const RectF& dst, const RectF& srcIn,
                           int alpha, bool flip_v, Interp interp) {
    if (dst.w <= 0 || dst.h <= 0 || alpha <= 0) return;
    RectF src = srcIn;
    if (src.w <= 0 || src.h <= 0) src = RectF{ 0, 0, (float)img.width(), (float)img.height() };

    std::unique_ptr<Gdiplus::Bitmap> tmp;
    Gdiplus::Bitmap* bmp = nullptr;
    if (auto* g = dynamic_cast<const GdipImage*>(&img)) {
        bmp = g->bitmap();
        const int iw = img.width(), ih = img.height();
        const long dx = std::lround(dst.x * m_scale), dy = std::lround(dst.y * m_scale);
        if (!flip_v && src.x == 0 && src.y == 0 && (int)src.w == iw && (int)src.h == ih &&
            std::lround(dst.w * m_scale) == iw && std::lround(dst.h * m_scale) == ih) {
            if (HBITMAP dib = g->dib()) {
                HDC mem = CreateCompatibleDC(m_dc);
                HGDIOBJ old = SelectObject(mem, dib);
                if (m_scale != 1.0) ModifyWorldTransform(m_dc, nullptr, MWT_IDENTITY);
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, AC_SRC_ALPHA };
                AlphaBlend(m_dc, (int)dx, (int)dy, iw, ih, mem, 0, 0, iw, ih, bf);
                if (m_scale != 1.0) {
                    XFORM x = { (FLOAT)m_scale, 0, 0, (FLOAT)m_scale, 0, 0 };
                    SetWorldTransform(m_dc, &x);
                }
                SelectObject(mem, old);
                DeleteDC(mem);
                return;
            }
        }
    } else if (auto* d = dynamic_cast<const DibImage*>(&img)) {
        const double ds = d->scale();
        src = RectF{ (float)(src.x * ds), (float)(src.y * ds), (float)(src.w * ds), (float)(src.h * ds) };
        if (alpha >= 255 && !flip_v) {
            int sy = std::clamp((int)std::lround(src.y), 0, d->pixel_height());
            int sh = std::min((int)std::lround(src.h), d->pixel_height() - sy);
            if (sh <= 0) return;
            BITMAPINFO bi = d->info();
            bi.bmiHeader.biHeight = -sh;
            SetStretchBltMode(m_dc, COLORONCOLOR);
            StretchDIBits(m_dc, (int)dst.x, (int)dst.y, (int)dst.w, (int)dst.h,
                          (int)std::lround(src.x), 0, (int)std::lround(src.w), sh,
                          d->bits() + (size_t)sy * d->pixel_width(), &bi, DIB_RGB_COLORS, SRCCOPY);
            return;
        }
        ensure_gdiplus();
        tmp = std::make_unique<Gdiplus::Bitmap>(d->pixel_width(), d->pixel_height(), d->pixel_width() * 4,
                                                PixelFormat32bppRGB, (BYTE*)d->bits());
        bmp = tmp.get();
    }
    if (!bmp) return;

    if (m_scale != 1.0) ModifyWorldTransform(m_dc, nullptr, MWT_IDENTITY);
    draw_image_gdip(*bmp, dst, src, alpha, flip_v, interp);
    if (m_scale != 1.0) {
        XFORM x = { (FLOAT)m_scale, 0, 0, (FLOAT)m_scale, 0, 0 };
        SetWorldTransform(m_dc, &x);
    }
}

void GdiCanvas::draw_image_gdip(Gdiplus::Bitmap& bmpRef, const RectF& dst, const RectF& src,
                                int alpha, bool flip_v, Interp interp) {
    Gdiplus::Bitmap* bmp = &bmpRef;
    Gdiplus::Graphics g(m_dc);
    if (m_scale != 1.0) g.ScaleTransform((Gdiplus::REAL)m_scale, (Gdiplus::REAL)m_scale);
    Gdiplus::ImageAttributes ia; Gdiplus::ImageAttributes* pia = nullptr;
    if (interp == Interp::High) {
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    } else {
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        ia.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        pia = &ia;
    }
    if (alpha < 255) {
        Gdiplus::ColorMatrix cm = {};
        cm.m[0][0] = cm.m[1][1] = cm.m[2][2] = 1.0f; cm.m[4][4] = 1.0f;
        cm.m[3][3] = alpha / 255.0f;
        ia.SetColorMatrix(&cm); pia = &ia;
    }
    Gdiplus::PointF p[3];
    if (flip_v) {
        p[0] = Gdiplus::PointF(dst.x, dst.y + dst.h);
        p[1] = Gdiplus::PointF(dst.x + dst.w, dst.y + dst.h);
        p[2] = Gdiplus::PointF(dst.x, dst.y);
    } else {
        p[0] = Gdiplus::PointF(dst.x, dst.y);
        p[1] = Gdiplus::PointF(dst.x + dst.w, dst.y);
        p[2] = Gdiplus::PointF(dst.x, dst.y + dst.h);
    }
    g.DrawImage(bmp, p, 3, src.x, src.y, src.w, src.h, Gdiplus::UnitPixel, pia);
}

ImagePtr GdiCanvas::snapshot(const Rect& r) {
    if (r.empty()) return nullptr;
    const int px = (int)std::lround(r.x * m_scale), py = (int)std::lround(r.y * m_scale);
    const int pw = std::max(1, (int)std::lround(r.w * m_scale)), ph = std::max(1, (int)std::lround(r.h * m_scale));
    auto img = std::make_shared<DibImage>(r.w, r.h, pw, ph, m_scale);
    BITMAPINFO bi = img->info();
    HDC md = CreateCompatibleDC(m_dc);
    void* bits = nullptr;
    HBITMAP mb = CreateDIBSection(md, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!mb) { DeleteDC(md); return nullptr; }
    HGDIOBJ omb = SelectObject(md, mb);
    if (m_scale != 1.0) ModifyWorldTransform(m_dc, nullptr, MWT_IDENTITY);
    BitBlt(md, 0, 0, pw, ph, m_dc, px, py, SRCCOPY);
    if (m_scale != 1.0) {
        XFORM x = { (FLOAT)m_scale, 0, 0, (FLOAT)m_scale, 0, 0 };
        SetWorldTransform(m_dc, &x);
    }
    GdiFlush();
    memcpy(img->bits(), bits, (size_t)pw * ph * 4);
    SelectObject(md, omb); DeleteObject(mb); DeleteDC(md);
    return img;
}

}
