---
paths:
  - "src/core/**"
  - "src/ui/**"
  - "src/gfx/**"
  - "src/fb2k.h"
  - "tests/**"
---

# Skin engine and core

- **Windowless JS Panels:** `ScriptRuntime::f_panel` calls `ScriptEnv::panel_placed` after
  flushing text, so `SkinEngine::paint_windowless` draws the panel at its place in the frame
  (snapshot under its rect → `paint` → `draw_image`). Every invalidate re-renders the whole skin.
  Input reaches it before the skin's own handling, except over a skin button; the Windows main
  window has `CS_DBLCLKS`, and `WM_LBUTTONDBLCLK` takes the skin's press path, as a second
  `WM_LBUTTONDOWN` did before. An old JS Panel without the service gets a window instead.
- `src/ui/view.h` — `ui::View` (panel logic: paint/input/timers), `ui::ViewHost` (platform child
  window), `ui::MainWindow` (what scripts do to the window), text field, menus, track context
  menu, colour picker, editor window, embedded foreign UI element. Key/mod codes: `src/ui/keys.h`
  (SDK-free). `src/ui/host_input.h` = what every platform host does with a view (start, paint +
  focus ring, press takes focus, key → view → Tab) — both hosts call it, don't re-implement.
- `src/core/script_runtime.{h,cpp}` — the `$functions` (SDK-free): ONE table (`script_functions()`)
  drives dispatch, skin diagnostics and the generated `docs/SCRIPT_FUNCTIONS.md` (`make docs`; a
  test fails if stale). Needs from fb2k/platform go through `ScriptEnv`; engine state is
  `ScriptState`. New function = table row + `f_<name>` + test (`tests/recording_canvas.h`).
  fb2k evaluates a hook function's params before calling it, so a sized `$imageabs2` used as a
  `$button`/`$button2` state image would draw at 0,0: every skin-script compile goes through
  `defer_button_images()` (script_util), which quotes those into literal button-state text.
- `src/core/skin_engine.{h,cpp}` — `SkinEngine`: panel registry/dispatch, mini mode, theme/assets,
  shared frames. Split by concern: `skin_hook.cpp` (titleformat hook = `ScriptEnv` impl, render,
  draw_script, diagnostics), `skin_actions.cpp` (button actions, clicks, rating, tray),
  `skin_files.cpp` (load, hot reload, panel scripts, pvar storage). Read the header first.
- SDK-free, unit-tested (`tests/`, `make test`): `script_util` (script/ini parsing, `$eval`,
  menu-action matching), `lyrics_parse` (LRC, lrclib JSON), `playlist_ops.h`, `meter_math.h`,
  `skin_config`, `ui_logic` (zoom steps/mapping, mini-mode plan, skin-command parsing, album search/sort),
  `list_logic` (native panels' geometry/scroll/keyboard nav: `GroupedRows`, `TreeRows`, `GridLayout`,
  `CoverFlow` — panels keep only fb2k + drawing calls), `prefs_model` (+ `prefs_text` wording,
  picker lists), `builtin_skin`, `skin_templates` (layout wizard + its built-in layouts), `script_runtime` (+ `pvars.h`), `skin_lint`. Panel type → kind is `panel_kind()` (script_util).
  `make test` compiles them WITHOUT the SDK include path — never `#include "../fb2k.h"` there;
  new pure logic goes in one of these (or a new SDK-free file added to `SRC` in
  `scripts/run-unit-tests.sh`, the one list every mode builds) with a test. The Windows modes
  (`make win-test`, `make win11-arm-test`) are the only ones that compile `fs_util.h`'s `_WIN32`
  paths; tests that read repo files (`tests/golden`, `docs/`, `res/wizard`) use repo-relative
  paths, so the guest run copies those folders next to the exe, and a test comparing a path
  built by the code expects `kPathSep`, not `/` (it failed only on Windows until 2026-10-18).
- Golden render tests (`tests/test_render_golden.cpp`): scripts run via `tests/mini_titleformat.h`
  (test-only titleformat subset) and every canvas op compared with `tests/golden/*.txt`;
  `UPDATE_GOLDEN=1 make test` regenerates. `tests/skins/synthetic` must call every script function
  (a test checks) and lint clean (CI). It's ours — `.gitignore` re-includes it past `skins/`.
- Logging/diagnostics: `src/core/log.{h,cpp}` (SDK-free, tested) — `pui::log::info/warn/error/note`
  to `foo_ui_panels.log` in the profile (INFO only with *Verbose logging*, 2 MB rotation to `.1`,
  session banner, 400-line ring kept for diagnostics even when not written); `log::console(level,…)`
  also prints "Panels UI: …" to the fb2k console — use it instead of `console::print`.
  `log::guarded(tag, what, fn)` logs exceptions. Lines written before `configure()` are kept
  pending, INFO ones too, and filtered by the verbose setting when the file opens: the UI module
  creates its window before `start_logging()`, and dropping INFO there lost `main window created`
  on every session. `src/core/diagnostics.{h,cpp}` (SDK-free, tested)
  builds the Copy Diagnostics report (home dir → `~`, user name → `<user>`);
  `diagnostics_collect.cpp` fills it (`SkinEngine::describe`, installed components) and starts the
  log (`start_logging()`, from `initquit` and the first `load_skin`, whichever runs first — the UI
  module initialises before `initquit`). Prefs › Diagnostics tab on both platforms; platform bits
  are `ui::copy_to_clipboard/os_version/wine_version/home_dir`. Issue forms in `.github/ISSUE_TEMPLATE/`.
- Zoom: engine/views always work in skin units. Windows hosts convert with `pui::win::zoom()`
  (`platform/win/zoom.h`) and `GdiCanvas` scales via a GDI world transform (GDI+ drawn with an
  identity DC transform + its own scale — Wine's GDI+ inherits the DC transform); macOS scales
  the root view's bounds (`set_root_zoom`).
- `src/core/builtin_images.h` — images built into the component: `res/**/*.png`, embedded at configure
  time (`cmake/embed_images.cmake`), drawn as `builtin:<path>` (the wizard's `res/wizard/<id>.png`,
  regenerated by `scripts/wizard-previews.sh` — demo library, never real music/art).
- `src/core/button.h`, `fs_util.h` (UTF-8 paths/files), vendored `navidrome_*_api.h` (GUIDs
  are C++17 `inline` variables — `FOOGUIDDECL` is Windows-only `selectany`) and `js_panel_api.h`
  (JS Panel's element GUID + how a host hands it a script; byte-identical to foo_js_panel's).
  `SkinEngine::panel_script()` reads `panel.<name>.script` and the embed passes it on
  (`create_embedded_ui_element(…, script)`).
- `src/core/panels_ui_api.h` + `panels_ui_service.cpp` — `panels_ui::panels_ui_api` (GUID
  `2f6a91c4-…`), Panels UI's own contract, published as a service: `is_active`, `get_variable` /
  `set_variable` (pvars, through `SkinEngine::live()`; set saves and repaints) and `run_action`
  (a button action string). JS Panel vendors it byte-identical as its `panelsui` object.
- Engine extras: script problems + "!" marker (`script_problems`, `draw_problem_marker`), per-panel
  view state in `_view.*` pvars (`view_state`, saved at shutdown), Tab traversal
  (`focus_next_panel`, `ViewOptions::on_tab`, hosts draw `draw_focus_ring`), welcome screen =
  `builtin_test_skin()` + actions `SKIN:CHOOSE_FOLDER`/`PREFERENCES`/`WIZARD:OPEN`; layout wizard =
  `layout_wizard_script(js_panel_installed())` (engine `m_wizard` mode, `SKIN:TEMPLATE:<id>` writes the layout to
  `layout_skins_dir()`), shown once on first run (`first_run_setup`). A template with
  `needs_js_panel` (`albums-js`, `playlist-js`, `cover-js`, `library-js`) is only listed when foo_js_panel is
  installed; its `files` (the JS, raw strings `R"JSNOW(`/`JSPAL`/`JSLIB`/`JSNDA`/`JSCOV` that foo_js_panel's
  tests extract and run) are written next to `main.txt`. Past 6 layouts the wizard uses 4 columns;
  cards fit both the width and the height, and below 180 px they drop the summary (still the
  tooltip). Names/summaries must fit the narrowest card (a test models their width per language).
  Don't use `$puts`/`$get` for that geometry: `$button2` state images are evaluated later, without
  the script's variables, so the card backgrounds vanished.
  Their previews are composites (see foo_js_panel's `tools/render_script.mm`), not
  `wizard-previews.sh` captures; `cover-js.png` is a macOS VM capture of the layout playing a
  generated demo album (WAVs with RIFF INFO tags and a drawn `cover.png`, no real music or art).
- Preferences logic: `src/core/prefs_model.{h,cpp}` (SDK-free, tested) — both pages are views
  over `PrefsModel`; storage + going live is `PrefsBackend` (`prefs_store.cpp`). A new setting
  goes in the model first. `ui::MainWindow::capture()` (window + panels) feeds the skin preview
  cache (`SkinEngine::save_preview`).
- Sorting names (playlist header, album browser, library tree) goes through `ui::collation_ranks`
  (Win `CompareStringEx` with the user locale, linguistic ignore-case + digits as numbers; Mac
  `localizedStandardCompare:`): one native compare pass over the unique keys, then SDK-free code
  sorts by rank (`sort_order`). Keys the platform calls equal share a rank (`AC/DC` = `ac/dc`), so
  the album browser's grouping breaks rank ties by bytes. macOS orders by the list sort order,
  which follows the primary language (`AppleLanguages`), not the region: a zh_CN region with an
  English UI still sorts Han by code point. foo_navidrome's browser does the same
  (`systemCollationRanks`).
