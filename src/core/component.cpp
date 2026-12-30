#include "../fb2k.h"
#include "diagnostics.h"

#if __has_include("version_generated.h")
#include "version_generated.h"
#endif
#ifndef PUI_VERSION
#define PUI_VERSION "0.0.0-dev"
#endif

const char* pui::component_version() { return PUI_VERSION; }

DECLARE_COMPONENT_VERSION(
    "Panels UI (reborn)",
    PUI_VERSION,
    "Reimplementation of the discontinued Panels UI (foo_ui_panels, by Terrestrial) for foobar2000 v2,\n"
    "revived to run the fooAvA skin by dawxxx666 again.\n"
    "https://github.com/santiagorod92/foo_ui_panels\n");
