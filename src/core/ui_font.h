#pragma once
#include "pvars.h"
#include <string>

namespace pui {

struct PlatformFont {
    std::string face;
    float pt = 9;
};

PlatformFont platform_ui_font();
void refresh_ui_font(const PvarMap& pvars);

}
