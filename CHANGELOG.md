# Changelog

All notable changes to foo_ui_panels (Panels UI, reborn). Versions are the `v*` git tags; the
GitHub release of each version has the downloadable `.fb2k-component`.

## [1.39.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.38.0...v1.39.0) (2026-12-30)

### Added
- Preferences › Display › Panels UI (reborn) shows the installed version (`Version: X.Y.Z`) under the author line, above
  the GitHub link, on Windows and macOS.

## [1.38.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.37.0...v1.38.0) (2026-12-30)

### Added
- The font and size of Preferences › Display › Panels UI (reborn) › Overrides now apply to the
  built-in panels (playlists, library, album grid, search, biography, lyrics) and to every `$font`
  that names no face; left blank they're foobar2000's default font (Segoe UI 9 pt on Windows, the
  system font on macOS). A skin can write `$font(,12)` or `font.<kind> = , 13` for the default font.

### Fixed
- A font that isn't installed no longer draws in an odd fallback: text uses the default font, and
  icon faces such as Segoe UI Symbol or Segoe Fluent Icons use an installed symbol font, so the
  transport icons no longer show as boxes on Linux with Wine.

### Changed
- The built-in skins, templates and imported skins use the default font instead of naming Segoe UI.

## [1.37.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.36.3...v1.37.0) (2026-12-29)

### Highlights
- **Updates install themselves.** Once a day, shortly after foobar2000 starts, the component
  looks for new releases of Panels UI, JS Panel and Navidrome (the ones you have installed),
  shows what changed and, if you say yes, downloads them, checks their SHA-256 checksum and has
  foobar2000 install them when it restarts, on Windows and macOS. *View › Panels UI › Check for
  updates...*, or the button of the same name in the Diagnostics tab of Preferences › Display ›
  Panels UI (reborn), checks right away; *Check for updates automatically* turns the daily check
  off.

## [1.36.3](https://github.com/santiagorod92/foo_ui_panels/compare/v1.36.2...v1.36.3) (2026-12-27)

### Changed
- The drawing code shared with JS Panel now picks up fonts installed while foobar2000 is running,
  and on macOS finds a font by the family name Windows gives it, for JS Panel 1.23.0. Panels UI
  itself works as before.

## [1.36.2](https://github.com/santiagorod92/foo_ui_panels/compare/v1.36.1...v1.36.2) (2026-12-24)

### Fixed
- **The strip at the top of the window no longer comes back on focus changes** (Windows): with
  the title bar hidden, switching to another window and back redrew the top of the frame over
  the skin until the window was resized
  ([#40](https://github.com/santiagorod92/foo_ui_panels/issues/40)).

## [1.36.1](https://github.com/santiagorod92/foo_ui_panels/compare/v1.36.0...v1.36.1) (2026-12-24)

### Fixed
- **No strip along the top of the window when a skin hides the title bar** (Windows): with
  `$windowstyle(hidetitlebar)` and no menu bar, Windows drew the top of the resize frame as a
  thin strip the skin couldn't paint over. The skin now reaches the top edge, which still resizes
  the window ([#40](https://github.com/santiagorod92/foo_ui_panels/issues/40)).
- **`pvar.once.menubar = 0` hides the menu bar on the skin's first load**: the window applied the
  `menubar` variable before the skin's `pvar.once` values were set, so the menu bar stayed until
  the next start.

## [1.36.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.35.0...v1.36.0) (2026-12-21)

### Added
- **Light and dark palettes in one skin**: any `color.*` key in the skin's `foo_ui_panels.ini`
  can have a `.light` variant (`color.playlist.background.light = 246 246 246`) used in light
  mode. On macOS it follows the system's (or foobar2000's) appearance, on Windows foobar2000's
  dark mode setting, and the window repaints as soon as it changes. Scripts can check
  `%pui_dark%`.
- **Playlist header fonts**: `font.playlist_groups` sizes the album group headers and
  `font.playlist_columns` the column header, separately from the rows (`font.playlists`). Same
  format, 12 is the normal size.
- **Flat playlists**: `playlist.flat = 1` draws the Playlist and Table Playlist panels with flat
  fills, no striping and no shading, to match foobar2000's own lists.
- **More playlist colours**: `color.playlist.selection` (selected rows), `color.playlist.playing`
  (the playing row) and `color.playlist.header_background` (the column header).

### Fixed
- **Playlist rows are vertically centred**: with a larger `font.playlists` the grouped
  playlist's row text sat at the top of the row.
- **Copy Diagnostics names panel types as skins write them**: `Album list` and
  `Playlist switcher` instead of `Album List` and `Playlist Switcher`, which don't pick the native
  panels (`Album List` hosts foobar2000's own Album List element).

Thanks to @c856450 for the reports and the patch these are based on.

## [1.35.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.34.0...v1.35.0) (2026-12-19)

### Added
- **Playlist font and size**: `font.playlists = Segoe UI, 16` in the skin's `foo_ui_panels.ini`
  (or `font.<panel>.playlists` for one panel) sets the face and size of the Playlist and Table
  Playlist panels without zooming the rest of the window. Rows, group headers, the cover thumbnail
  and the column header grow with it. Without the key the playlists look as before. Changes apply
  without restarting. Thanks to @c856450 for the request.

## [1.34.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.33.0...v1.34.0) (2026-12-19)

### Added
- **`panel.<name>.follow_selection`**: set it to `0` in the skin's `foo_ui_panels.ini` and that
  Playlist or Table Playlist panel always shows the active playlist instead of the one selected in
  the Playlist manager. Changes to it apply without restarting. Thanks to @leoric for the
  contribution.

### Changed
- **The grouped Playlist panel follows the Playlist manager too**: like the Table Playlist, it
  shows the playlist selected in the manager without activating it (unless its
  `follow_selection` is `0`).

### Fixed
- **File and Edit commands act on the playlist you see**: while a panel that follows the Playlist
  manager is on screen, paste, undo, sort, add files and the other File and Edit commands first
  make the shown playlist the active one, so they no longer change a playlist you can't see. This
  covers skin buttons, the menu bar and Ctrl/Cmd shortcuts with that panel focused; on macOS,
  opening any menu bar menu does it. Thanks to @leoric for the contribution.

## [1.33.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.32.1...v1.33.0) (2026-12-17)

### Changed
- **The Table Playlist follows the Playlist manager without switching playlists**: with a
  Playlist manager in the layout, clicking a playlist there shows it in the table without making
  it the active one. Activating a playlist (double-click or Space in the manager, Search or the
  Album Browser) still selects it in the manager and shows it in the table. Thanks to @leoric for the contribution.

## [1.32.1](https://github.com/santiagorod92/foo_ui_panels/compare/v1.32.0...v1.32.1) (2026-12-16)

### Fixed
- **No duplicate Navidrome albums with the server in the Media Library** (foobar2000 2.26.4 or newer,
  foo_navidrome 1.50 or newer): when the Media Library has a `navidrome://` folder, the
  album browser, the playlist switcher panel and quick search take the server's songs from the
  Media Library only instead of also adding the server's own list, which showed every artist,
  album and song twice. Biography, lyrics and ratings keep asking the server.

## [1.32.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.31.0...v1.32.0) (2026-12-15)

### Highlights
- A **Playlist manager** panel (`$panel(<n>,Playlist manager,…)`): foobar2000's own playlist
  manager drawn in your skin, with *Name*, *Items*, *Duration* and *Total Size* columns and the
  active playlist in bold. Click selects and double-click or Space activates. Rename happens in
  place with F2, or Enter on macOS. The **+** button makes a new playlist or a new autoplaylist,
  **−** removes the selected one, and **…** or right-click has Rename, Remove, Restore, Save and
  Load. Drag a separator in its header to resize a column, and right-click the header to show or
  hide *Items*, *Duration* and *Total Size*; both are remembered per panel. Thanks to @leoric for
  the contribution.

## [1.31.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.30.0...v1.31.0) (2026-12-11)

### Highlights
- A **Table Playlist** panel (`$panel(<n>,Table Playlist,…)`): the playlist as a table with a header
  you can customize. Right-click the header to show or hide columns (including foobar2000's own,
  such as Play Count and Last Played), drag a header to move its column and drag a separator to
  resize it; the layout is saved per panel. Thanks to @leoric for the contribution.

### Added
- `$has_albumart()`: true when the playing track has a cover, the same one the Album Art panel
  shows, so a skin can lay itself out differently for tracks without art.
- `Playback/Now playing` and `View/Show now playing` button actions select the playing track and
  scroll the playlist to it. A button's action can now run several actions separated by `;`.
- Double-clicking a group header in the playlist plays the group's first track.
- Panel types `spectrum-analyzer` and `album-art-extended` (from the JendaT macOS component suite)
  host the matching UI elements.

## [1.30.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.29.0...v1.30.0) (2026-12-10)

### Added
- *Preferences › Display › Panels UI (reborn)* has an **MCP** tab: turn the server on or off, see its
  address, the token masked with an eye button to show it and *New token*, and **Copy command** for
  Claude Code, Codex, Gemini CLI, Cursor, VS Code or Claude Desktop with the token filled in. *Copy
  client setup* now includes Codex and Gemini CLI too.

## [1.29.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.28.0...v1.29.0) (2026-12-08)

### Highlights
- AI assistants can build and maintain your skins: Panels UI has a built-in MCP server (*View › Panels
  UI › MCP server*), so Claude, Cursor, VS Code and other MCP clients can read and edit the skin's
  files, see the window, press its buttons and check it for problems, in the running foobar2000.

### Added
- MCP server, off by default: local connections only, a token on every request, *Copy client setup*
  for Claude Code, Claude Desktop, Cursor and VS Code, and *New token*. Tools: `get_skin`,
  `list_files`, `read_file`, `search_files`, `edit_file`, `write_file`, `screenshot_window`, `click`,
  `run_action`, `get_variables`, `set_variable`, `eval_titleformat`, `lint_skin`, `reload_skin`,
  `set_active_skin`, `get_script_reference`, `read_log`, `get_diagnostics`.

## [1.28.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.27.3...v1.28.0) (2026-11-26)

### Highlights
- **Skins made for the original Panels UI**: *View › Panels UI › Import Panels UI configuration
  (.pui)…* turns a `.pui` file and the folder it's in (images, `.pp` popups) into a skin and
  switches to it, on Windows and macOS. Tested with fooAvA's and with *basic*, the sample that came
  with Panels UI 0.13.7.
- **More from your Navidrome server** (with foo_navidrome 1.38 or newer): the playlist switcher
  lists each album's tracks, quick search adds the server's matching songs to *Search results*, and
  a new **Biography** panel shows the playing artist's photo and biography.

### Added
- Playlist switcher: artists › albums › tracks, for Media Library and Navidrome albums alike;
  double-click or Enter plays a track from where it sits in its album, right-click adds it to the
  current playlist.
- Quick search: after the Media Library and playlist matches, the songs your Navidrome server
  finds for the same words (needs foo_navidrome 1.40 or newer).
- Biography panel (`$panel(<name>,Biography,…)`, also the old *Biography View*): photo, biography
  and a Last.fm link for the playing artist, from your Navidrome server; colours
  `color.biography.*`.
- `panel.<name>.fallback` in a skin's `foo_ui_panels.ini`: a JS Panel script for a panel whose UI
  element isn't installed (on macOS, most Windows-only elements).
- JS Panel scripts hear `on_panelsui_panel_changed(name, visible, x, y, w, h)` when a skin panel
  is shown, hidden or moved (JS Panel 1.11.0).
- For old skins: `$fontexists(face)`, `%_trackinfo_notrack%`, `$glass(…)` (ignored; `%glass%` is
  false), the *Library Filter* panel (shown as the playlist switcher) and `drawrect.zero_fills`
  (a `$drawrect` size of 0 reaches the panel's edge, as in the original; `.pui` imports set it).
- `make pui-skin PUI=<file.pui> SKIN=<folder>` and `skin_lint --import-pui` from a source
  checkout; `skin-lint` reports a missing `panel.<name>.script` or `fallback` file.

## [1.27.3](https://github.com/santiagorod92/foo_ui_panels/compare/v1.27.2...v1.27.3) (2026-11-24)

### Fixed
- Windows: dragging tracks onto a windowless JS Panel works: the drop was refused whenever the
  drag entered the window somewhere else first (between two panels, for instance), because the
  dragged data only reached the panel on that first contact. JS Panel 1.10.0 is the matching
  release.
- macOS: the "more" (⋯) and the minimize / maximize / close window-button icons of Segoe Fluent
  Icons and Segoe MDL2 Assets draw as symbols instead of question marks (the Cadence JScript
  Panel 3 theme's caption buttons).

## [1.27.2](https://github.com/santiagorod92/foo_ui_panels/compare/v1.27.1...v1.27.2) (2026-11-24)

### Fixed
- Windows: scrolling a windowless JS Panel with a touchpad or a smooth-scroll mouse wheel works:
  their small wheel movements were each rounded down to no step at all, so lists didn't move or
  stopped after a few lines. They now add up to whole steps, as a mouse wheel notch does
  ([foo_js_panel#5](https://github.com/santiagorod92/foo_js_panel/issues/5)).

## [1.27.1](https://github.com/santiagorod92/foo_ui_panels/compare/v1.27.0...v1.27.1) (2026-11-17)

### Fixed
- Windows: dragging the empty part of the menu bar moves the window, like the title bar (with a
  skin that hides the title bar there was nowhere up there to drag it from); a click there no
  longer puts the menu bar in menu mode ([#32](https://github.com/santiagorod92/foo_ui_panels/issues/32)).

## [1.27.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.26.0...v1.27.0) (2026-11-16)

### Highlights
- **fooAvA without Python**: *View › Panels UI › Import fooAvA installer…* reads the fooAvA 1.05
  installer from the author's DeviantArt page (without running it), writes the skin to
  `foo_ui_panels-skins/fooAvA` in the profile and switches to it, on Windows and macOS. The skin is
  the same one `tools/setup_fooava.py` made, which is gone.

### Changed
- The README says which way to get a skin: the layout wizard, the Columns UI import (Eole,
  CaTRoX…), the fooAvA import, or a skin folder of your own.

## [1.26.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.25.0...v1.26.0) (2026-11-16)

### Highlights
- **Drag and drop onto windowless JS Panels**: tracks and files dragged over a
  `panel.<name>.windowless = 1` JS Panel reach its script (JS Panel 1.9.0); drops anywhere else in
  the window still add the files to the playlist.

### Added
- macOS: Segoe Fluent Icons and Segoe MDL2 Assets draw the icons scripts use most (playback,
  rating, hearts, check boxes, chevrons, menu, volume, repeat and shuffle) as symbols.

## [1.25.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.24.0...v1.25.0) (2026-11-16)

### Highlights
- **CaTRoX imports whole**: *Import Columns UI layout…* now lays out Panel Stack Splitter
  children the way the stack does when they aren't placed by its script (one after another, fixed
  sizes and shares of the rest), so CaTRoX's menu bar, top panel and controls show up instead of a
  black window. `$showpanel`/`$movepanel` by index work too.
- **Theme fonts come along**: the theme's `fonts` folder is copied to `foo_js_panel/fonts` in the
  profile, where JS Panel 1.8.0 loads them without installing them in the system.

### Added
- WSH Panel Mod panels (JScript) in a Columns UI layout become JS Panels with their scripts and
  properties.
- macOS: Marlett, the Windows caption-button font, draws its minimize, maximize, restore, close,
  arrow and check glyphs as symbols.

### Fixed
- An imported Panel Stack Splitter child is no longer hidden when its stack lays it out (Eole's
  lyrics title now gets the height Columns UI gave it).

## [1.24.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.23.0...v1.24.0) (2026-11-15)

### Highlights
- **JS Panels drawn into the skin**: `panel.<name>.windowless = 1` in a skin's `foo_ui_panels.ini`
  draws that JS Panel into Panels UI's own window instead of a window of its own. Whatever the
  skin draws after it lands on top, and with `transparent = 1` the panel sees the skin beneath it
  as it is right now. Mouse, wheel and keys still reach the panel (a skin button over it wins).
  Needs JS Panel 1.7.0; an older one gets a window as before.
- **Spider Monkey Panel 1.6 themes import**: *Import Columns UI layout…* now reads the panels of
  Spider Monkey Panel 1.6 layouts (in-memory scripts, script files and packages, with their
  properties and panel names) and installs the theme's `packages` folder into the profile.

### Fixed
- An imported layout's `$init_ps_global(...)` sets its value instead of being drawn as an unknown
  function.

## [1.23.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.22.0...v1.23.0) (2026-11-09)

### Highlights
- **Your own playlist columns**: `playlist.column.<n> = Label|titleformat|width|align` in a skin's
  `foo_ui_panels.ini` adds columns to the playlist, for example codec, bitrate, sample rate and bit
  depth (`Rate|%samplerate%|56|right`). The column header sorts by them too
  ([#31](https://github.com/santiagorod92/foo_ui_panels/issues/31)).
- **Sorting in your language's order**: the playlist, the playlist switcher and the album browser
  sort the way your system does: Chinese titles by Pinyin on a Chinese system, Japanese in
  Japanese order, numbers by value (*Track 9* before *Track 10*).

### Added
- `playlist.row_format`: the titleformat for the playlist row's text.

### Fixed
- Tracks without a track number no longer show `00.` before the title in the playlist.

## [1.22.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.21.0...v1.22.0) (2026-11-07)

### Highlights
- **See-through JS Panels**: `panel.<name>.transparent = 1` in a skin's `foo_ui_panels.ini` draws
  that [JS Panel](https://github.com/santiagorod92/foo_js_panel) over what is beneath it (the
  skin's background, a Now playing panel, the album cover) instead of its own background, like a
  pseudo-transparent panel in Columns UI. Its script sees `window.IsTransparent`.
- **JS Panel scripts follow the skin**: inside Panels UI, `window.GetColourDUI`/`GetFontDUI` (and
  the CUI ones) return the skin's colours and fonts: the `color.<panel>.<role>` keys the native
  panels already use, and new `font.<panel>.<kind>` / `font.<kind>` keys (`Segoe UI, 13, bold`).
- **New layout in the wizard: Cover + JS** (with JS Panel installed): a large album cover with a
  see-through JS overlay (title, artist, progress); click it to hide the playlist and widen the
  cover.

### Added
- **Hide, show and move panels**: button actions `PANEL:HIDE:<name>`, `PANEL:SHOW:<name>`,
  `PANEL:TOGGLE:<name>`, `PANEL:MOVE:<name>:<x>,<y>,<w>,<h>` and `PANEL:RESET:<name>` (back to
  where the skin's script puts it). Overrides last until the skin reloads. JS Panel scripts get
  them as `panelsui.ShowPanel`, `TogglePanel`, `MovePanel`, `ResetPanel` and `GetPanelRect`.
- **Values from scripts**: a JS Panel script publishes a value with `panelsui.SetValue(name,
  value)` and the skin reads it with the new `$getvalue(name)`. Nothing is saved, and the skin
  repaints only when the value changes.
- **More skin state for scripts**: `panelsui.Eval(expr)` runs titleformat the way the skin does;
  new fields `%pui_mini_mode%` and `%pui_zoom%` (for skins too); scripts hear
  `on_panelsui_mini_mode(on)` and `on_panelsui_zoom(percent)`.
- **Copy Diagnostics** lists each panel's script, which panels are transparent and any `PANEL:`
  hide or move in effect.

### Fixed
- A JS Panel script's own top-level code now sees its panel name (`panelsui.PanelName`) right
  away, so the panel's skin colours, fonts and transparency apply from the first paint.

Needs JS Panel 1.5 or later for the JS side; without it skins work as before.

## [1.21.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.20.0...v1.21.0) (2026-11-06)

### Added
- **Skins talk to JS Panel scripts**: a button with the action `JSPANEL:<name>[:<info>]` reaches
  every [JS Panel](https://github.com/santiagorod92/foo_js_panel) script as
  `on_notify_data(name, info)` (`info` parsed as JSON when it is), and every change of a skin
  variable (a `PVAR:` button, a setting) reaches them as `on_panelsui_variable_changed`. Needs
  JS Panel 1.4 or later; without it the action does nothing.

## [1.20.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.19.0...v1.20.0) (2026-11-05)

### Highlights
- **Import a Columns UI layout from the menu**: *View › Panels UI › Import Columns UI layout…*
  turns a theme's layout export (`.fcl`) into a Panels UI skin and switches to it. No Python or
  command line needed. Pick the `.fcl` inside the unzipped theme (Eole:
  `themes/eole/columnsUI_eole.fcl`): the theme's `themes` folder is copied into the foobar2000
  profile folder and its `wsh-data` too, without overwriting settings you already have.
  Splitters, tab stacks and Panel Stack Splitter containers (with their layout scripts) are
  converted, each Spider Monkey Panel becomes a JS Panel with its script and properties, and
  ESLyric/OpenLyrics and Shpeck become Panels UI's *Lyric Show* and *Spectrum*. A panel with no
  Panels UI equivalent is placed by its name, and the import lists those.

### Added
- **Button actions** `SKIN:IMPORT_FCL[:<path>]` (the import, with or without the file dialog) and
  `WINDOWSTYLE:hidetitlebar` / `WINDOWSTYLE:showtitlebar` (as `$windowstyle()`). JS Panel uses the
  latter for `UIHacks.FrameStyle`, so Eole hides the system title bar and draws its own, as on
  Columns UI.
- **Skin script**: `%pui_profile_folder%` (the foobar2000 profile folder) and `$findfile(pattern)`
  (the first file matching `*`/`?` in its name, as Panel Stack Splitter's).
- **Windows fonts on macOS** without aliases: Segoe UI (Light, Semilight, Semibold, Bold, Black,
  Italic), Tahoma, Verdana, Calibri and Bahnschrift draw with the system font at that weight,
  Consolas and Cascadia with the system's monospaced font.
- Clipping for JS Panel's JScript Panel 3 layer (`PushLayer`/`PopLayer`), on Windows and macOS.
- `make fcl-skin FCL=… SKIN=… [PRESET=…] [OUTLINE=1]` writes the same skin from a source checkout.
- The new menu command and messages are translated into every language Panels UI ships.

### Fixed
- **Crash when a JS Panel switched the skin**: a script that ran a skin action (such as the
  import) was destroyed while it was still running, and foobar2000 crashed on Windows. Actions
  that replace the skin (`SKIN:…`, `WIZARD:…`, `MENU`) now run right after the script's call
  returns.

### Changed
- **GitHub release notes are this changelog's section** for the version, in full, instead of the
  commit titles.

## [1.19.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.18.0...v1.19.0) (2026-10-31)

### Added
- **JS Panel scripts can drive the skin**: Panels UI publishes a small service that
  [JS Panel](https://github.com/santiagorod92/foo_js_panel) 1.1 exposes as its `panelsui` object.
  A script reads and writes the skin's persistent variables (what `$getpvar` / `$setpvar` use; the
  skin repaints) and runs button actions such as `MINIMODE:TOGGLE`. JS Panel's conversion of the
  Eole theme switches its Library, Playlists, Now playing and mini player views this way.
- Off-screen images for JS Panel: the shared canvas can now read an image's pixels, build an image
  from pixels and draw into a pixel buffer, on Windows (GDI, with the alpha recovered from a black
  and a white pass) and macOS (CoreGraphics). JS Panel uses it for `gdi.CreateImage`,
  `GetGraphics`, masks, blurs and translucent drawing.
- foo_navidrome's library contract gains version 3 (every track of the server, artist info);
  Panels UI keeps its copy of the header in step.

## [1.18.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.17.0...v1.18.0) (2026-10-29)

### Added
- **A skin can set the window's size**: `window.size = W H` in the skin's `foo_ui_panels.ini` sizes
  the window's client area when you switch to that skin (or change the value). You can still
  resize the window afterwards, and your size is kept when foobar2000 restarts
  ([#28](https://github.com/santiagorod92/foo_ui_panels/issues/28)).
- The README now documents the `WINDOWSIZE:<w>:<h>[:<anchor>]` button action, which resizes the
  window from a skin button.

## [1.17.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.16.0...v1.17.0) (2026-10-27)

### Highlights
- **Works with JS Panel**: skins can host [JS Panel](https://github.com/santiagorod92/foo_js_panel)
  (JavaScript panels for foobar2000 on Windows and macOS) and give each one its own script, and the
  layout wizard offers three layouts built on it when it's installed.

### Added
- **JS Panel in skins**: `$panel(<name>,JS Panel,x,y,w,h)` places a JS Panel, and
  `panel.<name>.script = js/<file>.js` in the skin's `foo_ui_panels.ini` picks the script that panel
  runs (relative to the skin folder), so each JS Panel in a skin runs its own file.
- **Three JS layouts in the layout wizard**, offered only when JS Panel is installed and marked
  **JS**. Each is written out with its scripts in the skin's `js/` folder, ready to edit
  (right-click a JS panel › *Edit script…*):
  - *Albums + JS*: the album browser with a now-playing bar (album cover, title, artist and album,
    progress; click to play/pause, wheel for next/previous) instead of the status bar.
  - *Playlist + JS*: the playlist with that bar.
  - *Library + Navidrome*: your Media Library as artists › albums and your Navidrome artists, in two
    panels left of the playlist. Double-click or Enter plays, Ctrl+double-click or Ctrl+Enter adds,
    the arrows, Page Up/Down and Home/End move, ←/→ fold and unfold an artist.
- The session line in `foo_ui_panels.log` says whether JS Panel is installed (`js_panel=yes`).

### Changed
- **Layout wizard cards fit the window**: they size to both its width and its height and stay
  centred; in a short window a card shows just its preview and name, with the description in the
  tooltip. Descriptions now have room for three lines, and a German layout name was shortened
  ("Playlist und Cover") so it fits.

### Fixed
- **Windows: foobar2000 could crash on exit** right after starting, while the Navidrome album
  list was still loading: a cover released after GDI+ had shut down. Found on Windows 11 ARM.

### For contributors
- `src/core/js_panel_api.h` is the contract with JS Panel (its element GUID, and how a host hands
  it a script: the element's config data on Windows, the `script` key on macOS), vendored
  byte-identical from foo_js_panel. The JS of the wizard's JS layouts lives in
  `skin_templates.cpp` as raw strings that foo_js_panel's tests extract and run.
- A unit test checks that every layout's name and description fit the narrowest wizard card in
  every language; new goldens cover the wizard with 8 cards at two window sizes.
- `scripts/wizard-previews.sh` builds again (it lacked the i18n sources). The JS layouts' previews
  are composites made with JS Panel's renderer over the demo library, not captures from the script.

## [1.16.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.15.0...v1.16.0) (2026-10-26)

### Highlights
- **Panels UI in 8 languages**: Português, 中文, 日本語, Français, Deutsch and Русский join
  English and Spanish.

### Added
- **Six more UI languages**: **Português** (Brazilian), **中文** (Simplified Chinese),
  **日本語**, **Français**, **Deutsch** and **Русский**. The menus, Preferences, the native
  panels' menus and messages (album browser, library tree, lyrics, playlist, quick search), the
  welcome screen and the layout wizard are translated. By default Panels UI follows the system
  language (Windows: the display language; macOS: the first preferred language); to pick one,
  use **Preferences › Display › Panels UI (reborn) › General › Language**, where each language is
  listed by its own name, and restart foobar2000. Any Chinese locale gets Simplified Chinese
  (Traditional included) and any Portuguese locale gets Brazilian Portuguese. Skins draw their
  own text, so a skin's labels stay as the skin wrote them. Logs and Copy Diagnostics stay in
  English. The new translations are a first pass: corrections from native speakers are welcome
  in an issue.

### For contributors
- **One translation table for every language**: `src/core/i18n_spanish.cpp` is replaced by
  `src/core/i18n_table.cpp`, where each row is the English text followed by one string per
  language, in the order of `kLanguages` (`src/core/i18n.h`), the single list of languages that
  also feeds the Language setting and the system-language detection. Adding a language is a
  `Language` value, a `kLanguages` entry and one more string per row. `make i18n-check` fails on
  any missing cell, `make i18n-missing ARGS=<code>` lists one language's gaps, and the unit tests
  check that every cell is filled and keeps the key's `{n}` placeholders.

## [1.15.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.14.0...v1.15.0) (2026-10-23)

### Added
- **macOS: updates through foo_component_updater_mac**:
  [foo_component_updater_mac](https://github.com/alies-dev/foo_component_updater_mac) can update
  Panels UI straight from its GitHub releases. The component now names its release source in its
  `Info.plist`, which the updater trusts over the foobar2000.org catalog; foobar2000 itself
  ignores it. Requested in [#24](https://github.com/santiagorod92/foo_ui_panels/issues/24).

## [1.14.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.13.4...v1.14.0) (2026-10-20)

### Added
- **Spanish UI**: the menus, Preferences, the native panels' menus and messages, the welcome
  screen and the layout wizard follow the system language, or pick one in **Preferences ›
  Display › Panels UI (reborn) › General › Language** and restart foobar2000.

## [1.13.4](https://github.com/santiagorod92/foo_ui_panels/compare/v1.13.3...v1.13.4) (2026-10-19)

### Highlights
- **Dark Mode now covers the whole main window on Windows**: title bar, menu bar and menus.

### Fixed
- **Windows: the main window stayed light in Dark Mode**: only the Preferences page followed
  foobar2000's Dark Mode, so the title bar, the menu bar (File, Edit, View…) and its menus, and
  the right-click menus stayed light. They now follow it too, including the switch when Windows'
  app theme changes while foobar2000 is running (Dark Mode on *Auto*). Reported in
  [#18](https://github.com/santiagorod92/foo_ui_panels/issues/18).

### For contributors
- **Every Windows build runs in the Windows 11 ARM VM**: ARM64EC natively, x64 in the same ARM
  foobar2000, x86 in a portable 32-bit foobar2000 at `C:\fb2k-x86`
  (`make win11-arm-provision ARCH=x86` once, then `make win11-arm-deploy ARCH=x86`).

## [1.13.3](https://github.com/santiagorod92/foo_ui_panels/compare/v1.13.2...v1.13.3) (2026-10-18)

### Fixed
- **Album browser: Recently added didn't sort Navidrome albums**: they had no date and stayed in
  artist order. With foo_navidrome 1.31 or later they now sort by the date they were added to the
  server, mixed with local albums. Reported in
  [#21](https://github.com/santiagorod92/foo_ui_panels/issues/21).

## [1.13.2](https://github.com/santiagorod92/foo_ui_panels/compare/v1.13.1...v1.13.2) (2026-10-18)

### Highlights
- **Smooth scrolling in the album browser with large cover art**.

### Fixed
- **Album browser / cover flow: scrolling lagged with high-resolution covers**: every cover that
  scrolled back into view was decoded again at full size, which stalled the window while it
  scrolled. The album browser, cover flow and the playlist's group headers now load covers in the
  background and keep a small copy, so scrolling stays smooth and a cover is only read once
  (the Album Art panel and the full-size viewer still use the original). Reported in
  [#18](https://github.com/santiagorod92/foo_ui_panels/issues/18).

## [1.13.1](https://github.com/santiagorod92/foo_ui_panels/compare/v1.13.0...v1.13.1) (2026-10-18)

### Highlights
- **The album browser no longer keeps reloading its covers**: with large cover art foobar2000
  stayed busy after start-up and clicks and keys lagged. Fixed.

### Fixed
- **Album browser / cover flow with high-resolution covers** (embedded art or `cover.jpg` of
  ~2000 px and up): the covers on screen kept disappearing and coming back, one CPU core stayed
  busy and the rest of the window (playlist, buttons) reacted late or not at all, as if a folder
  scan never ended. Covers that are on screen now stay loaded, so the grid loads once and
  foobar2000 goes idle. Reported in
  [#18](https://github.com/santiagorod92/foo_ui_panels/issues/18).

## [1.13.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.12.0...v1.13.0) (2026-10-18)

### Highlights
- **Panels UI works on Windows on ARM again**: the native ARM64 build never loaded on ARM PCs
  (Snapdragon / Copilot+), so foobar2000 fell back to its Default UI. Fixed.
- **Sort the album browser by decade**.

### New
- **Album browser / cover flow: *Sort by › Decade (newest first)***: albums grouped by decade,
  the newest first, and by artist inside each decade (albums without a year go last). It works
  for Media Library and Navidrome albums alike, and is remembered like the other sort orders
  (right-click empty space in the grid). Asked for in
  [foo_navidrome#37](https://github.com/santiagorod92/foo_navidrome/issues/37).

### Fixed
- **Windows on ARM**: foobar2000 for ARM showed *Failed to load component ... A dynamic link
  library (DLL) initialization routine failed* for `foo_ui_panels.dll` and started the Default UI
  instead, since the ARM64 build was introduced in 1.9.0. The ARM64 build now uses the C runtime
  that foobar2000 for ARM ships with, and loads. Nothing to do but update; on ARM PCs pick
  **Panels UI (reborn)** again under *Preferences › Display* if foobar2000 switched away from it.

## [1.12.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.11.1...v1.12.0) (2026-10-15)

### Highlights
- **Lyrics from your Navidrome server**: with [foo_navidrome](https://github.com/santiagorod92/foo_navidrome)
  installed, the lyrics panel shows a Navidrome track's lyrics straight from the server, synced
  ones scrolling and highlighting the current line.
- **fooAvA looks right again**: no column header over its playlist, the lyrics view inside the
  CD case, no stray copy of the case behind it, and a working settings window.

### New
- **Navidrome lyrics in the lyrics panel**: for a `navidrome://` track the panel asks
  foo_navidrome for the lyrics as soon as the track plays — no need to turn on online search, it
  is your own server. Synced lyrics scroll, highlight the current line and work with the karaoke
  highlight, timing offsets and *Sync lyrics by tapping*; they are kept in the lyrics cache like
  lrclib.net results. When the server has none, lrclib.net is tried if online search is on, or
  from the panel's *Search online* link. While looking them up the panel says *Searching
  Navidrome...*. Works on Windows and macOS; without foo_navidrome nothing changes.

### Changed
- **Playlist column header is now off by default**: the sortable Album / Title / Rating / Length
  header added in 1.11.0 showed up on every skin, on top of designs that never had it (fooAvA's
  playlist). Skins turn it on with `playlist.header = 1` in their `foo_ui_panels.ini`; layouts
  made by the layout wizard do. A layout made with the wizard before this version needs that
  line added (or the layout made again) to keep the header.
- **fooAvA's lyrics view inside the CD case** (`tools/setup_fooava.py`): the left column's **L**
  view now shows the CD case like the main view, with the lyrics over the cover inside it,
  instead of lyrics across the whole column. Run the setup again to get it in an existing
  fooAvA folder.

### Fixed
- **A copy of a button's image at the panel's top-left corner**: a skin button whose normal or
  hover image is a sized `$imageabs2(...)` (fooAvA's CD case is one) also drew that image at the
  panel's corner, which looked like a shadow of the CD case shifted up and to the left. Button
  images are now only drawn on the button. Fixed for every skin, on Windows and macOS.
- **fooAvA settings window** (`tools/setup_fooava.py`): its background was drawn over the
  options, washing them out, and *CHOOSE FONT* was cut off at the right edge. Run the setup
  again to get the fixed window.

### For contributors
- **`navidrome_lyrics_api`**: vendored GUID-matched contract (`src/core/navidrome_lyrics_api.h`),
  found with `service_enum_t` and called from a worker thread; the lines become LRC through the
  new SDK-free `lyrics_text()` (unit-tested).
- **`defer_button_images()`** (`script_util`, unit-tested): foobar2000 evaluates a hook
  function's arguments before calling it, so every skin-script compile now quotes the
  `$imageabs2` state images of `$button`/`$button2` into literal text. The synthetic skin has a
  button with sized state images and its golden output checks they land on the button.

## [1.11.1](https://github.com/santiagorod92/foo_ui_panels/compare/v1.11.0...v1.11.1) (2026-10-15)

### Fixed
- **Verbose log missed the start of every session**: with *Verbose logging* on, the INFO lines
  written before the log file opened (the main window being created, among others) were
  dropped. They are now kept until the file opens and written if verbose logging is on, so a
  log attached to an issue shows the whole startup.
- **macOS log**: the creation of the main window is logged on macOS too, like on Windows.
- **Playback in the log**: each new track now writes an INFO line (`playback  new track`, no
  file path), so a verbose log shows when playback started.

### For contributors
- **One UI test script for every platform**: `scripts/ui-test.sh <wine|win11|mac> <scenario>`
  replaces the Wine-only driver and the screenshot-only VM targets. The `smoke` scenario turns
  verbose logging on, deploys, relaunches and checks the session banner, the skin load, the
  main window and playback, then that there's no crash report or ERROR line, and saves a
  screenshot. `make ui-smoke`, `make win11-smoke`, `make mac-vm-smoke`.
- **Compare platforms**: `make ui-compare ARGS='smoke'` runs a scenario on Wine, the Windows 11
  VM and the macOS VM (`PARALLEL=1` at once) and prints a step matrix marking where they
  differ. Wine's `click`, `shot`, `pvars` and `restart` helpers are kept (`make ui ARGS=…`).

## [1.11.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.10.0...v1.11.0) (2026-10-12)

### Highlights
- **Seek bar, volume and skin buttons that feel like a modern player**: the time under the
  pointer, drag to scrub, the mouse wheel, the keyboard, and hover/press feedback on buttons.
- **Sortable playlist**: a column header to sort by album, title, rating or length.
- **fooAvA in one step**: `tools/setup_fooava.py` turns the original installer into a ready
  skin folder (in your Documents by default), and a skin there now loads cleanly from scratch.
- **Resizing the window under Wine** by dragging its edge now works, also on compositors such
  as Hyprland.

### New
- **Playlist column header** (Album, Title, Rating, Length): click a column to sort the
  playlist by it, click again to reverse; an arrow shows the column and direction. Rating
  starts with the best rated. Right-click the header for the same choices. The order before
  sorting is kept for foobar2000's undo. Sorting by anything but the album splits the album
  groups, as in any grouped view. Skins can hide it with `playlist.header = 0`.
- **Seek bar**:
  - Hover to see the time under the pointer (`1:23 / 4:56`) and a marker line.
  - Drag to scrub; the track seeks when you release (a plain click still seeks there).
  - Mouse wheel: 5 seconds per notch.
  - Keyboard, once focused with Tab: ←/→ seek 5 seconds (Shift: 30), Home restarts the track.
- **Volume**:
  - Mouse wheel and arrow keys change it in 2.5 dB steps, matching the bar.
  - Home mutes, End sets full volume, double-click toggles mute.
  - Hover shows the level (`-6.0 dB`, `Muted`).
- **Skin buttons**: a hand pointer over them; buttons with no hover art of their own light up
  under the pointer and darken while pressed. `button.feedback = 0` in the skin's
  `foo_ui_panels.ini` turns the highlight off.
- **`tools/setup_fooava.py`** (Python 3, any OS): unpacks the fooAvA 1.05 installer (without
  running it), copies its images, converts the layout and panel scripts, writes fooAvA's
  `foo_ui_panels.ini` and puts each popup window (settings, playlist, about) where the skin's
  buttons look for it. Output goes to `Documents/fooava` unless another folder is given; it
  never overwrites an existing skin. An already unpacked installer folder works too.
- New skin `foo_ui_panels.ini` keys: `playlist.header`, `button.feedback`.

### Changed
- **Choosing a skin folder on Windows** uses the standard folder dialog, with an address bar,
  Documents and other places, and a box to paste a path (it was a small folder tree that
  started at the drive root). It no longer starts inside the profile folder the layout wizard
  writes to.
- **Preferences › Browse…** (Windows and macOS) accepts either a skin's own folder or a folder
  with one skin per subfolder, like the welcome screen and the wizard already did.
- The **Active skin** list only shows subfolders that are skins (have a main script or a
  `foo_ui_panels.ini`), so a Documents folder doesn't list unrelated folders.
- The seek bar and the volume are now **Tab stops**, between the other panels that take keys.
- The **release asset** is labelled `foo_ui_panels <version> (macOS + Windows x86/x64/ARM64)`,
  the same format as foo_navidrome.

### Fixed
- Picking a skin's own folder with **Preferences › Browse…** made it the skins root: the list
  showed its `images` and `panels` subfolders and the skin didn't load.
- **fooAvA conversion**:
  - The `ChronTIM` panel script (cover-flow track info) was lost, leaving a red "!" marker; it
    is recovered.
  - Eleven stray `panels/*.txt` files with nonsense names (some invalid on Windows, such as
    `*Graphical Browser*.txt`) are no longer written; only scripts the skin uses are.
- **Wine**: dragging the window's edge didn't resize it on compositors that ignore Wine's
  resize request (Hyprland, for one). Panels UI now resizes the window itself under Wine.
- macOS: the README explains the one-time *"foobar2000 would like to access files in your
  Documents folder"* prompt; answering *Don't Allow* keeps a skin there from loading.

### For contributors
- foobar2000 SDK bumped to **SDK-2026-10-01** (pfc's ARM64EC `/alternatename` hooks fixed;
  `now_playing_album_art_notify` may pass null data, already handled).
- **Faster CI**: changes outside the component (docs, issue forms, local dev scripts) don't
  trigger builds; superseded PR runs are cancelled; the Windows architectures build in parallel
  with per-arch ccache; tests run in their own job without xwin. On a releasing push to main a
  dry-run stamps every build with the next version, and the Release workflow reuses those
  artifacts instead of rebuilding.
- `CLAUDE.md` gains a *Shared conventions* section kept identical with foo_navidrome (SDK, build,
  versioning, release asset naming, logging, test environments, troubleshooting).
- New SDK-free, unit-tested helpers: `list_logic` (playlist header columns, sort state, stable
  sort order), `ui_logic` (time/volume labels, seek and volume steps, fractional wheel
  accumulation, folder-picker start folder, edge-resize geometry), `PrefsModel` skin-list
  filtering, the `feedback` flag on script buttons.
- `src/platform/win/folder_picker.h`: the shared Windows folder picker (`IFileOpenDialog` with a
  `SHBrowseForFolder` fallback), used by the welcome screen, the wizard and Preferences.
- `tools/extract_fooava.py` only cuts per-panel records at names some `$panel()` uses, and
  reports how many records it skipped.

## [1.10.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.9.0...v1.10.0) (2026-10-11)

### Highlights
- **32-bit foobar2000**: Panels UI now also runs in the 32-bit (x86) build of foobar2000 v2.

### New
- A **32-bit Windows (x86) DLL** in the release component, at its root, where 32-bit
  foobar2000 v2 looks for it. Installing is unchanged: the same `.fb2k-component` works in
  32-bit, 64-bit and ARM64 foobar2000 on Windows, and on macOS.

### Changed
- The README no longer says foobar2000 v2 is 64-bit only.

### For contributors
- `WIN_ARCH=x86 ./build.sh` / `make build-x86` → `build-x86/foo_ui_panels.dll`, linked against
  `shared-Win32.lib`. xwin must be splatted with `--arch x86,x86_64,aarch64`.
- CI builds and uploads the x86 DLL; the release job packages it.

## [1.9.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.8.0...v1.9.0) (2026-10-10)

### Highlights
- **Windows on ARM**: Panels UI now runs natively on ARM64 Windows PCs (Snapdragon / Copilot+), not
  only under x64 emulation.
- **Component log and Diagnostics**: a log file, a new *Diagnostics* tab in Preferences and a
  one-click report to paste into a GitHub issue.
- **Issue forms** on GitHub for bug reports, feature requests and skin compatibility.

### New
- **Native ARM64 build (ARM64EC)** for Windows on ARM. The `.fb2k-component` is now multi-arch:
  `x64/` and `arm64ec/` DLLs plus the universal macOS bundle under `mac/`. foobar2000 v2 picks
  the right one by itself; nothing changes when installing.
- **Component log** `foo_ui_panels.log` in the foobar2000 profile folder
  (`%APPDATA%\foobar2000-v2\` / `~/Library/foobar2000-v2/`, or the portable `profile\`):
  - One line per session with the component and foobar2000 versions, OS, architecture and
    Wine version when running under Wine.
  - Warnings and errors always; with *Verbose logging* also the step-by-step detail (skin loads,
    panel creation, lyrics lookups, Navidrome album/tree loading, ratings, Preferences changes).
  - Rotates at 2 MB (the previous file is kept as `foo_ui_panels.log.1`).
  - Messages that also go to the foobar2000 console still appear there as `Panels UI: …`.
- **Preferences › Display › Panels UI (reborn) › Diagnostics** (Windows and macOS):
  - **Verbose logging (for bug reports)** checkbox.
  - **Copy Diagnostics**: copies a Markdown report ready to paste into an issue: component,
    foobar2000 and OS versions, build architecture, the active skin (folder, main script,
    `foo_ui_panels.ini`), player window / mini mode / wizard state, every panel with its
    kind, script problems, zoom and other settings, number of persistent variables, whether
    foo_navidrome is installed, the installed components and the recent log lines. Your home
    folder shows as `~` and your user name as `<user>`; variable values are never included,
    and nothing is sent anywhere.
  - **Open Log Folder** (Windows) / **Show Log in Finder** (macOS).
  - **Report an Issue…**: opens the bug report form on GitHub.
  - Shows the log file's location.
- **GitHub issue forms**: *Bug report* (walks through turning on verbose logging and pasting
  Copy Diagnostics), *Feature request* and *Skin compatibility* (for a legacy Panels UI skin
  that doesn't render or behave like it did).
- README: new *Reporting a problem* section.

### Changed
- Problems that used to be printed only to the foobar2000 console (script errors, missing skin
  files, hosted panels that can't be created) now also go to the component log.
- Release asset is labelled *multi-arch: Windows x64 + ARM64, macOS universal; foobar2000 v2*.

### For contributors
- Build for Windows on ARM with `WIN_ARCH=arm64ec ./build.sh` or `make build-arm64ec`
  (→ `build-arm64ec/`). xwin must now be splatted with `--arch x86_64,aarch64`. LLVM 22 is used
  in CI (installed from apt.llvm.org); ARM64EC needs a recent clang-cl.
- CI builds and uploads both Windows DLLs; the release job packages both.
- New SDK-free, unit-tested modules: `src/core/log` (logger: levels, rotation, ring buffer,
  console sink) and `src/core/diagnostics` (the report, home/user name redaction). Use
  `pui::log::info/warn/error/note` and `log::console(…)` instead of `console::print`.
- New platform services `ui::copy_to_clipboard`, `os_version`, `wine_version`, `home_dir`
  (Windows and macOS).
- Every script has a `usage()` help: `-h` / `--help` (`build.sh`, `deploy.sh`, `mac-build.sh`,
  `mac-vm-navidrome.sh`, `release-build.sh`, `ui-test.sh`, `version.sh`,
  `wizard-demo-library.sh`, `wizard-previews.sh`). `ui-test.sh` and `mac-vm-navidrome.sh` print it
  on a wrong command.
- Code style: the code carries no comments (sources, tests, scripts, tools, CMake, Makefile, CI);
  the reasons behind non-obvious code are in `CLAUDE.md` and the commit messages.
- Tests: 122 (new logger, diagnostics and Preferences model cases).

## [1.8.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.7.0...v1.8.0) (2026-10-09)

### Features
- **Screenshots in the layout wizard**: each built-in layout's card shows a real screenshot
  instead of a sketch of coloured boxes (the sketch stays as the fallback)
  ([#12](https://github.com/santiagorod92/foo_ui_panels/issues/12),
  [96e0cfc](https://github.com/santiagorod92/foo_ui_panels/commit/96e0cfc01993f96ecc4cb0fe077b1f804b3d34a1)).
  - Images under `res/` are built into the component; scripts draw them as `builtin:<path>`.
  - The previews are taken from a made-up demo library (`scripts/wizard-previews.sh`); no real
    music or cover art is in them.

### Bug Fixes
- Lyric Show finds `.lrc`/`.txt` sidecars of tracks with `file-relative://` paths (portable
  installs).

### Maintenance
- Build warnings and CI deprecation notices silenced; semantic-release 25
  ([#13](https://github.com/santiagorod92/foo_ui_panels/issues/13)).

## [1.7.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.6.0...v1.7.0) (2026-10-08)

### Features
- **Layout wizard** with five built-in layouts (*Playlist and cover*, *Library*, *Album browser*,
  *Playlist*, *Now playing*), like the Default UI's *Quick Setup*. Picking one writes it out as a
  normal skin folder under `foo_ui_panels-skins` in the profile and makes it the skin; *Use my own
  skin folder…* loads any other skin. Opens from *View › Panels UI › Layout wizard…*, the welcome
  screen and Preferences
  ([#11](https://github.com/santiagorod92/foo_ui_panels/issues/11),
  [151a1ee](https://github.com/santiagorod92/foo_ui_panels/commit/151a1ee8f253ced625df441ba7f4f9220451cc5f)).
- **First run**: with nothing set up, Panels UI applies the default layout and opens the wizard.

### Bug Fixes
- **Dark Mode on the Windows Preferences page**: follows foobar2000's Dark Mode, live; with
  Panels UI as the UI module, *Auto* follows Windows' theme changes.
- Preferences skin preview no longer cuts off the folder note.
- Choosing a skin folder never gets stuck: the folder is always saved, a warning explains when it
  has no main script (or several), and the skin starts as soon as one appears.
- Welcome screen is generic (no skin-specific wording).

### Code Refactoring
- Testable panel logic, shared host input and golden render tests
  ([#7](https://github.com/santiagorod92/foo_ui_panels/issues/7),
  [2177a78](https://github.com/santiagorod92/foo_ui_panels/commit/2177a78139540d7ecf45b85a73adc68bb4b1d3e5)).
  macOS now offers *(the component's own folder)* as a skin, and both Preferences pages show
  where the single skin is looked for.

### Maintenance
- The component version comes from the git tags; dev builds show e.g.
  `1.7.0-dev.2+ef96f46` in *Preferences › Components*
  ([#9](https://github.com/santiagorod92/foo_ui_panels/issues/9)).
- Author credit in Preferences; contributor docs and Windows 11 VM targets
  ([#10](https://github.com/santiagorod92/foo_ui_panels/issues/10)).

## [1.6.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.5.0...v1.6.0) (2026-10-06)

### New
- **Welcome screen** when no skin is set up: shows where it looked and offers *Choose a skin
  folder…* and *Preferences…*.
- **Skin previews in Preferences** (`preview` in `foo_ui_panels.ini`, a `preview.png` /
  `screenshot.png`, or one taken the first time the skin is shown).
- **Script problems on the skin**: a red **!** on a panel whose script is missing or doesn't
  compile; hover for details, click to edit. *View › Panels UI › Show script problems* turns it off.
- **Better code editor**: syntax colouring, cursor position, a quick check in a status line,
  **Revert**, Ctrl+S / ⌘S to apply.
- **Cover menu**: right-click the now-playing cover to view it full size, open the file, show it in
  its folder or search for it online.
- **Views remembered**: playlist scroll positions and the album last picked come back after a
  restart.
- **Keyboard & screen readers**: Tab / Shift+Tab between panels with a focus outline; panels have
  accessible names.
- macOS Preferences has the same four tabs as Windows.
- New skin actions `PREFERENCES`, `URL:<address>`, `SKIN:CHOOSE_FOLDER`; `$drawstring` takes `wrap`.

### Faster
- ~6× faster skin rendering (pre-scaled big images, faster same-size draws).

### Fixed
- `$getpvar(...)` inside `$eval(...)` is substituted.
- `$gp_draw_rectangle` with a fully transparent pen draws nothing instead of an error marker.

### For skin authors and contributors
- `skin_lint` (`make skin-lint LINT_DIR=<skin folder>`) checks a skin without foobar2000.
- [docs/SCRIPT_FUNCTIONS.md](https://github.com/santiagorod92/foo_ui_panels/blob/main/docs/SCRIPT_FUNCTIONS.md)
  lists every script function, generated from the engine.

Full change: [#6](https://github.com/santiagorod92/foo_ui_panels/pull/6).

## [1.5.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.4.0...v1.5.0) (2026-10-06)

### Features
- **lyrics:** karaoke highlight and tap-to-sync
  ([#5](https://github.com/santiagorod92/foo_ui_panels/issues/5),
  [150bb42](https://github.com/santiagorod92/foo_ui_panels/commit/150bb42c6e5342d1aebacacadb77f901a9395090))

## [1.4.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.3.0...v1.4.0) (2026-10-02)

### Features
- **album-art:** cross-fade to the new cover on a track change
  ([5a0f448](https://github.com/santiagorod92/foo_ui_panels/commit/5a0f4489a6351c4fd7e2f91df9a467a4286ca6a2))
- **album-browser:** type to search, sort, keyboard navigation
  ([4f99430](https://github.com/santiagorod92/foo_ui_panels/commit/4f99430afb59d33d7b80f22d5e89ef240d1ff4a1))
- zoom, View > Panels UI menu, mini mode and skin commands
  ([3765c66](https://github.com/santiagorod92/foo_ui_panels/commit/3765c669d3367f7731be9091fc5e09fc77e9a2a5))

## [1.3.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.2.0...v1.3.0) (2026-10-01)


### Features

* native peak meter and album art, tray icon, playlist keyboard and drag & drop, macOS preferences and Retina ([976811c](https://github.com/santiagorod92/foo_ui_panels/commit/976811cb55ed82239591fe1c7277a9b8a34709de))


### Documentation

* refresh DESIGN.md and FORMAT.md to the current engine ([ff1cabe](https://github.com/santiagorod92/foo_ui_panels/commit/ff1cabe8b775c02bea48854b152773574f89f8cd))

## [1.2.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.1.0...v1.2.0) (2026-10-01)


### Features

* skin-agnostic engine, hot reload, diagnostics, tooltips and performance work ([3b63f1e](https://github.com/santiagorod92/foo_ui_panels/commit/3b63f1ee972f57bf03415d84ec9723a871249a6d))

## [1.1.0](https://github.com/santiagorod92/foo_ui_panels/compare/v1.0.0...v1.1.0) (2026-09-30)


### Features

* macOS support and platform-free core ([#2](https://github.com/santiagorod92/foo_ui_panels/issues/2)) ([607e1ca](https://github.com/santiagorod92/foo_ui_panels/commit/607e1ca9525d4de9f7e0ace984b28ecb4b72afdf))

## 1.0.0 (2026-09-29)


### Features

* first public release ([9636221](https://github.com/santiagorod92/foo_ui_panels/commit/96362219a083d854f8e2c0b14ce2de6baa0f15f2))


### Documentation

* extractor emits per-panel scripts ([71b69e2](https://github.com/santiagorod92/foo_ui_panels/commit/71b69e264f42322fed1a770f2e6cc9fb3665fab7))
* main menu integration pattern and WM_INITMENUPOPUP TODO ([cb29b0f](https://github.com/santiagorod92/foo_ui_panels/commit/cb29b0fd1638f315144f2bb2bcf1aebed2f47884))
* PanelHost and win_sdk.h conventions ([b241e75](https://github.com/santiagorod92/foo_ui_panels/commit/b241e75ad41c55a642588ce038ab962696d8bf97))
* point to tools/extract_fooava.py ([d3ad818](https://github.com/santiagorod92/foo_ui_panels/commit/d3ad818d9b091809b1668bddec386bd901910a87))
* record local-iteration / push-at-end convention ([e842bdc](https://github.com/santiagorod92/foo_ui_panels/commit/e842bdc0b679a4c557f4e40268d86c2682a4ab79))
* record repo conventions in CLAUDE.md ([b1b0757](https://github.com/santiagorod92/foo_ui_panels/commit/b1b07576b7c150b4ce9df2e9a41a0b0b8481da6a))
* SkinEngine interpreter architecture ([2b4f41a](https://github.com/santiagorod92/foo_ui_panels/commit/2b4f41ab4c55479e84cf67d857ced0a044480518))
* splitter engine and raw-Win32 layout decision ([e333b69](https://github.com/santiagorod92/foo_ui_panels/commit/e333b69216bb8687d870e39231166d1ea0a6e714))
* wallpaper asset setup + backgroundd=1 to enable background ([3db0fa3](https://github.com/santiagorod92/foo_ui_panels/commit/3db0fa340ab36c0aa4c59e2ff0589b735ff07ae1))
* Wine deploy/test path and keyboard-forwarding note ([db77311](https://github.com/santiagorod92/foo_ui_panels/commit/db773113ee924cc58c6fe1a16bc146df8a172ca5))
