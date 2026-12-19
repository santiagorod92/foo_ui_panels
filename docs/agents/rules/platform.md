---
paths:
  - "src/platform/**"
---

# Platform hosts

- `src/platform/win/` — `main.cpp` (`user_interface`, main window = `ui::MainWindow`, menus,
  keyboard, `$settray` icon via `tray.h`), `win_view.cpp` (`WinViewHost` child HWNDs + every `ui::` service),
  `gdi_canvas.{h,cpp}` (GDI + GDI+), `panel_host` (hosts a DUI `ui_element` by name),
  `preferences.cpp` (Preferences page view, plain Win32 — no ATL/WTL in our toolchain; Dark Mode
  via `dark_mode.{h,cpp}`, since the SDK's hooks need ATL or real dialogs).
- `src/platform/mac/` — `mac_main.mm` (`ui_element_mac` "Panels UI", root canvas =
  `ui::MainWindow`; skins in `~/Library/foobar2000-v2/foo_ui_panels`), `mac_view.mm` (flipped
  NSView hosts + every `ui::` service), `mac_canvas.{h,mm}` (CoreGraphics/CoreText/ImageIO,
  1 canvas unit = 1 pt at backingScaleFactor px, dpi 96), `mac_preferences.mm` (same
  tabs as Windows, applies on every change).
- `GdipImage` never deletes its `Gdiplus::Bitmap` after `platform_images_shutdown()` (it leaks it at
  exit instead): a cover still held by a worker (an aborted Navidrome album load) used to be freed
  after `GdiplusShutdown` and crash foobar2000 on close (found 2026-10-27, ARM64EC).
- Text drawing on Windows: **always wide APIs** (GdiCanvas converts UTF-8). `DrawTextA`
  mojibakes non-ASCII foobar strings (titleformat output, tags).
