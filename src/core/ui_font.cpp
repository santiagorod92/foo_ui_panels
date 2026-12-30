#include "ui_font.h"
#include "../gfx/font_fallback.h"
#include "log.h"
#include "prefs_model.h"
#include "ui_logic.h"

namespace pui {

void refresh_ui_font(const PvarMap& pvars) {
    static bool have = false;
    static PlatformFont platform;
    if (!have) {
        platform = platform_ui_font();
        have = true;
    }
    auto get = [&](const char* k) {
        auto it = pvars.find(k);
        return it == pvars.end() ? std::string() : it->second;
    };
    const UiFontChoice before = ui_font_choice();
    const UiFontChoice c = resolve_ui_font(platform.face, platform.pt, get(PrefsModel::kFontFaceKey), get(PrefsModel::kFontSizeKey));
    set_ui_font_choice(c);
    gfx::set_default_face(c.face);
    if (c.face != before.face || c.pt != before.pt)
        log::info("ui", "default font " + (c.face.empty() ? std::string("(system)") : c.face) + ", " + std::to_string((int)(c.pt + 0.5f)) + " pt");
}

}
