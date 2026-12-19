---
paths:
  - "src/core/*import*"
  - "tests/test_*import*"
---

# Skin imports (Columns UI, .pui, fooAvA)

- **Columns UI import:** `fcl_import.cpp` (SDK-free; `SKIN:IMPORT_FCL[:path]`, *View › Panels UI ›
  Import Columns UI layout…*, `skin_lint --import-fcl`, `make fcl-skin`). `.fcl` format from Columns
  UI's `fcl.cpp`/`splitter_*.cpp`: header GUID, panel list, datasets; the layout dataset's presets;
  flat splitters' items + per-item extra size/DPI; tab stacks. Panel Stack Splitter is closed, its
  blob was read from Eole's and CaTRoX's: 7 u32 ([1] 1 = vertical, [4] background), script, 24
  bytes, LOGFONT (92), u32, child count, then per child GUID, name, 72 bytes, x/y/w/h expression
  strings, 16 bytes, config blob. In the 72 bytes: +4 nonzero = a share (else a fixed size), +8
  nonzero = forced layout (placed by expressions/script), +16..32 the last RECT, +64 a double: px
  when fixed, the weight when a share. Non-forced children are split along the stack in order
  (`Converter::split`: fixed sizes first, the rest by weight, runtime `vis.*` respected; their
  expressions are ignored, as PSS does: Eole's `Title` says 50 px, PSS gave it 715 × 15/115 = 93).
  A child is visible unless forced with +4 = 0. Output is one `main.txt`: every box is
  `$puts(<id>.x/y/w/h)` from its parent's, PSS globals are `ps.*`, `$showpanel_c`/`$movepanel_c`
  (and `$showpanel`/`$movepanel` by child index) set `vis.*`/`mv.*` before the
  children are placed (names compared lowercased: Eole writes `shpeck` for `Shpeck`),
  `%ps_user_profile_path%` → `%pui_profile_folder%` (`%foobar_path%` is a `~` display path on
  macOS), a `pss.refresh` pvar toggle re-runs the layout for `RefreshPSS()`. SMP panels become JS
  Panels with their properties seeded into the script. SMP 1.6 panels are version 2 + a
  length-prefixed JSON (`scriptType` 1 script, 3 file by `locationType`, 4/5 package id →
  `include(utils.GetPackagePath(id) + 'main.js')`); WSH Panel Mod panels (GUID `75a7b642-…`, config
  versions 0x73–0x7b: the enum after `VERSION_0x79` counts on, so "0x80"/"0x81" are 0x7a/0x7b; props are
  key + VARTYPE + value) become JS Panels when their engine is JScript; its `panelId` is seeded as `window.Name` (the box
  keeps the PSS name, which the stack's script refers to), and a theme root's
  `packages/**/package.json` folders go to `<profile>/foo_spider_monkey_panel/packages/<id>` and its
  `fonts/*.ttf|otf|ttc` to `<profile>/foo_js_panel/fonts` (JS Panel registers them per process). An `.fcl` under an unzipped theme
  (`fcl_theme_root`: an ancestor with `themes/`) gets `themes/` copied over the profile's and
  `wsh-data/` without overwriting.
- `.pui` import: `src/core/pui_import.cpp` (SDK-free; `SKIN:IMPORT_PUI[:path]`, *View › Panels UI ›
  Import Panels UI configuration (.pui)…*, `skin_lint --import-pui`, `make pui-skin`, `PUI_SKIN=<file.pui>
  make test`). Format (Panels UI 0.13): u32 version (3; 4 = fooAvA, one more u32 at +4), header to 48
  (52), u32 pvar count + (len, name, len, value), length-prefixed globals, then the root panel's
  blob: LOGFONT etc., the length-prefixed main script, then child records `GUID(16) + len name + u32
  size + config`, nested in their parent's config. The parser keeps names some `$panel(name,` uses
  and takes the longest length-prefixed text before the next record as that panel's script. Its
  `pui_text` helpers are the ones fooAvA's import uses (moved, output unchanged); the generic path
  calls `preprocess(text, false)`: fooAvA's tail cut (≤ 8 chars after the last `)`) drops real text
  like `%title%` once the text is read exactly. A sample (*basic*) is in the Wayback Machine:
  `panels.fooblog2000.com/foo_ui_panels.zip` (2007), never committed.
- fooAvA import: `src/core/fooava_import.cpp` (SDK-free; `SKIN:IMPORT_FOOAVA[:path]`, *View › Panels
  UI › Import fooAvA installer…*, `skin_lint --import-fooava`, `make fooava-skin`; ported 2026-11-16
  from the old `tools/*fooava*.py`, output byte-identical). The ClickTeam SFX: signature
  `77 77 67 54 29 48`, then blocks (u16 id, u32 size): `0x143A` file list (v30 nodes: offset +6,
  unpacked size +18, path +68), `0x7F7F` file data; each entry is method byte + stored / raw deflate
  (`78` header skipped) / bzip2 (`BZh`) — the main `.pui` and six wallpapers are bzip2, so both
  `third_party/miniz` (tinfl) and `third_party/bzip2` (built as C, `BZ_NO_STDIO`; tests and
  `skin_lint` compile them as separate objects) are needed. The config (s8.bin) → `main.txt` +
  `panels/*.txt`, with the paren-balancing/pvar-seeding fb2k titleformat needs to execute. Offset-based
  image mapping is exact; don't reintroduce the old size-collision heuristic (it mismapped same-size
  PNGs). `FOOAVA_INSTALLER=<exe> make test` also checks the real installer (counts, sizes). Per-panel
  records are cut only at names some `$panel(name,` uses: stray
  length-prefixed bytes inside a script (e.g. `\x02\0\0\0ts`) otherwise split it (lost `ChronTIM`).
  Left-column **L** view: the extractor swaps the full-column `Lyric Show` for `Display` and puts a
  `LyricsCD` Lyric Show in the case's cover rect (`lyrics_in_cd_case`, `$get(lyrcd)`).
  Settings popup (`tidy_settings_popup`): its background + frame block is moved first (drawn late
  it covers the options) and CHOOSE FONT is left-aligned (right-aligned at -45 it's cut off).
