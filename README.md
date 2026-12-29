# foo_ui_panels — Panels UI (reborn)

A [foobar2000](https://www.foobar2000.org/) v2 user interface component (Windows x64, ARM64 and
32-bit, macOS) that brings
back **Panels UI**: the scriptable, skinnable interface where the whole player window is a
titleformat-driven canvas and panels, buttons, images and text are placed wherever the skin
wants them.

The original Panels UI (`foo_ui_panels`) stopped at foobar2000 0.9.5.2 and was never released
as source. This is a from-scratch reimplementation for foobar2000 v2, built with one concrete
goal: making the **fooAvA** skin fully usable again on a current foobar2000.

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santirod)

## Start here

New to foobar2000 skins? This is the whole picture in plain words.

- **foobar2000** is the music player. What its window looks like is decided by a *user interface
  module*: the Default UI ships with it, and others can replace it.
- **Panels UI** (this component) is one of those modules. Instead of fixed lists and buttons, it
  draws whatever a **skin** says: a skin is a folder with a small script (where every image,
  button and text goes) plus its images. Change the skin and the whole player looks different.
- **[JS Panel](https://github.com/santiagorod92/foo_js_panel)** is a separate component, from a
  separate repository. It adds boxes whose contents are a little program written in JavaScript
  (the "JS" in its name). Many popular themes, such as Eole and CaTRoX, are built from those
  boxes, so they need JS Panel installed next to Panels UI. Old Panels UI skins like fooAvA
  don't.
- **[foo_navidrome](https://github.com/santiagorod92/foo_navidrome)** is optional: it plays the
  music on your own Navidrome (Subsonic) server, and Panels UI and JS Panel show it like local
  files.

Every piece is a `.fb2k-component` file: double-click it (or drag it onto foobar2000) and restart
foobar2000. Nothing else to install: no Python, no command line.

| I want to… | Install | Follow |
|---|---|---|
| Try Panels UI with a ready-made look | Panels UI | [Installation](#installation) (the layout wizard opens by itself) |
| Bring back **fooAvA**, the classic Panels UI skin | Panels UI | [Setting up fooAvA](#setting-up-fooava) |
| Use **Eole**, **CaTRoX** or another Columns UI + Spider Monkey Panel theme | Panels UI + JS Panel | [Setting up Eole (or another Columns UI theme)](#setting-up-eole-or-another-columns-ui-theme) |
| Use a skin folder someone gave me | Panels UI | Pick its folder in *Preferences › Display › Panels UI (reborn)* |
| Have an AI assistant (Claude, Cursor, VS Code…) build or change a skin | Panels UI (+ JS Panel for its scripted panels) | [AI assistants (MCP)](#ai-assistants-mcp) |

Guides written for the original Panels UI (foobar2000 0.9, such as old forum or wiki pages) don't
apply to this component.

## Why this exists

I've been a foobar2000 user since its early days. When Panels UI came out, people started
building incredible skins with it — and fooAvA by **dawxxx666** was the one that stuck with me.
Then foobar2000 moved on, Panels UI stayed behind at 0.9.5.2, and those skins stopped working.

As a foobar2000 user I love how far it lets you customize everything; that's exactly why it's
the player I use every day. So I decided to revive Panels UI and get fooAvA running again.

Before starting, I tried to reach the original author of Panels UI to ask whether the source
code could be made available, so the project could be continued without taking away their
authorship. I didn't get an answer, so this is a clean reimplementation instead: none of the
original code is used, the skin format was reverse-engineered from fooAvA's configuration.

## Thanks

- **Terrestrial** — author of the original Panels UI (`foo_ui_panels`). All the credit for the
  idea and the skin format is theirs; this project only exists to keep it alive.
- **dawxxx666** — author of the **fooAvA** skin, the reason this project exists. Thank you for
  such a beautiful skin.
  Get it from the author: [fooAvA 1.05 on DeviantArt](https://www.deviantart.com/dawxxx666/art/fooAvA-1.05-91986779)
  (licensed CC BY-NC-SA 3.0 by its author; it is **not** included in this repository or in the
  released component).
- The foobar2000 team, for the SDK and for keeping component development possible.

## Installation

One multi-arch `.fb2k-component` carries every build; foobar2000 loads the one matching it:

| Platform | Binary in the component |
|---|---|
| Windows x64 | `x64/foo_ui_panels.dll` |
| Windows on ARM (ARM64) | `arm64ec/foo_ui_panels.dll` — native ARM64EC, what foobar2000 v2 for ARM runs as (not emulated x64) |
| Windows 32-bit foobar2000 (x86) | `foo_ui_panels.dll` at the component's root |
| macOS 11+ (Apple silicon and Intel) | `mac/foo_ui_panels.component` — universal (arm64 + x86_64) |
| Linux | runs under Wine with the Windows x64 build |

Under Wine (Linux), drag the window's edge to resize it: Panels UI does the resizing itself, since
some compositors (Hyprland, for one) ignore Wine's request to start it.

foobar2000 v2 is still offered as a 32-bit build on Windows; the x86 DLL is for that one. Prefer
the 64-bit foobar2000 when you can.

1. Download `foo_ui_panels_<version>.fb2k-component` from the [Releases](../../releases) page.
2. Double-click it (or drag it onto foobar2000) and restart foobar2000.

**Windows**

3. Pick **Panels UI (reborn)** as the *User interface module* in **Preferences › Display**.
4. Point the component at a skin: **Preferences › Display › Panels UI (reborn)** → skin folder
   (and, if the folder has more than one `.txt` at its top level, which one is the main script).

**macOS**

3. Pick **Panels UI (reborn)** as the *User interface module* in **Preferences › Display** and
   restart foobar2000: it opens its own player window, where the layout wizard runs. To keep the
   Default UI instead, Panels UI is also a layout element: **View › Layout › Edit Layout** and
   add `foo_ui_panels` (or `Panels UI`) so it fills the window.
4. Put the skin (its main script, `panels/`, images and `foo_ui_panels.ini` if it has one) in
   `~/Library/foobar2000-v2/foo_ui_panels/` — or keep several skins in one folder (one subfolder
   each) and pick it, the active skin and its main script in **Preferences › Display › Panels UI
   (reborn)**. Changes there apply immediately.

The first time it runs with nothing set up, Panels UI writes its default layout — a dark,
Default-UI-like player: toolbar with transport, seek and volume, album art and what's playing
beside the playlist, a status bar — to `foo_ui_panels-skins` in the foobar2000 profile folder,
makes it the skin and opens the **layout wizard** over it. The wizard (also **View › Panels UI ›
Layout wizard…**, or the **Layout wizard…** button in Preferences › Display › Panels UI (reborn),
like the Default UI's *Quick Setup*) offers ready-made layouts — *Playlist and cover*, *Library* (playlists, playlist,
album art), *Album browser* (cover grid + playlist), *Playlist*, *Now playing* (large cover, synced
lyrics, spectrum) — each with a screenshot of it. With [JS Panel](#works-with-js-panel) installed it
also offers *Albums + JS*, *Playlist + JS*, *Cover + JS* and *Library + Navidrome* (marked **JS**). The wizard
fits its cards to the window; in a short window they show just the preview and the name (the
description is in the tooltip). Picking one writes it out as a skin folder of its own
(`main.txt` + `foo_ui_panels.ini`, plus `js/` for the JS Panel layout, a new folder each time, so
edits are never overwritten): it is an
ordinary skin from then on, to edit like any other. **Use my own skin folder…** loads any other skin
instead (fooAvA, see below).

Picking a skin folder is all it takes: it is saved and the skin loads. A folder
with nothing to run yet is kept all the same, with a warning saying why — no `.txt` main script at
its top level (the skin starts as soon as one appears there, no restart), or several `.txt` files
(Preferences opens to pick the main one). Until a folder has a main script, a welcome screen offers
the wizard, the folder chooser and the Preferences page.

### Updates

Once a day, shortly after foobar2000 starts, the component looks for new releases of Panels UI, JS
Panel and Navidrome (the ones you have installed) and shows what changed. **Yes** downloads each
release, checks it against the SHA-256 checksum GitHub publishes for it, and leaves it for
foobar2000 to install at its next start; then it offers to restart foobar2000. *Don't remind me
about these versions* skips those releases until a newer one comes out. *View › Panels UI › Check
for updates...*, or the **Check for updates...** button in the Diagnostics tab of Preferences ›
Display › Panels UI (reborn), checks right away, and *Check for updates automatically* in that menu
turns the daily check off (for all three components). It works on Windows (x86, x64, ARM64) and
macOS, for components installed from foobar2000's Components page; a development build doesn't
check by itself.

### Setting up fooAvA

fooAvA is distributed by its author (link above) as a Windows installer for the old Panels UI.
Panels UI reads that installer and turns it into a skin; you don't run the installer itself (it
targets foobar2000 0.9). This works the same on Windows and macOS:

1. Install Panels UI: download `foo_ui_panels_<version>.fb2k-component` from the
   [Releases](../../releases) page, double-click it (or drag it onto foobar2000) and restart
   foobar2000.
2. Make it the interface: *Preferences › Display › User interface module* → **Panels UI
   (reborn)**, then restart foobar2000. If the layout wizard opens, close it.
3. Download fooAvA 1.05 from the author's
   [DeviantArt page](https://www.deviantart.com/dawxxx666/art/fooAvA-1.05-91986779):
   `fooava_1_05_by_dawxxx666_*.exe`. Keep it anywhere; don't run it.
4. **View › Panels UI › Import fooAvA installer…** and pick that `.exe`. That's it: Panels UI
   switches to fooAvA.

What step 4 does: it unpacks the installer, copies its images, converts the layout and its panel
scripts into `main.txt` + `panels/`, writes fooAvA's `foo_ui_panels.ini` and converts each popup
window (settings, playlist, about) to where the skin's buttons look for it. The skin is written to
`foo_ui_panels-skins/fooAvA` in the foobar2000 profile folder. Importing again writes a new folder
(`fooAvA 2`…), so edits are never overwritten; pick any of them in Preferences.

fooAvA's fonts (Calibri, Swis721 Cn BT) are optional: without them it uses the stand-ins its
`foo_ui_panels.ini` names. Cover flow needed the long-gone foo_chronflow; the native one replaces it.
The left column's lyrics view (**L**) shows the lyrics inside the CD case, over the cover, instead
of across the whole column.

From a source checkout, `make fooava-skin FOOAVA=<installer .exe or unpacked folder> SKIN=<folder>`
writes the same skin without foobar2000, and `make skin-lint LINT_DIR=<folder>` lists anything
missing in it. The installer is unpacked with [miniz](https://github.com/richgel999/miniz) (MIT)
and [bzip2](https://sourceware.org/bzip2/) (BSD-style), both in `third_party/`.

### Setting up another Panels UI skin (.pui)

Other skins made for the original Panels UI (0.13.x, foobar2000 0.9) came as a `.pui` file in a
folder with its images, often with `.pp` popup layouts next to it. **View › Panels UI › Import
Panels UI configuration (.pui)…** and pick the `.pui`: Panels UI converts its variables, main
script and Track Display panels into `main.txt` + `panels/`, each popup into the file its `POPUP:`
buttons look for, copies the folder's images and switches to the new skin (written to
`foo_ui_panels-skins/<name>`; importing again writes `<name> 2`…). Single Column Playlist panels
become the native playlist (their own layout scripts aren't run), Library Filter the playlist
switcher. Panels placed inside a popup aren't shown yet (*basic*'s library popup has one). Tested with fooAvA's `.pui` and *basic*, the sample skin that came with Panels UI 0.13.7.
From a source checkout, `make pui-skin PUI=<file.pui> SKIN=<folder>` does the same without
foobar2000.

### Setting up Eole (or another Columns UI theme)

[Eole](https://github.com/Ottodix/Eole-foobar-theme), [CaTRoX](https://github.com/TheQwertiest/CaTRoX_QWR)
and many other themes were made for Columns UI + Spider Monkey Panel, two Windows-only
components. Panels UI rebuilds them as a skin, and JS Panel runs their JavaScript panels, so they
work on macOS too. On Windows or macOS:

1. Install Panels UI and [JS Panel](https://github.com/santiagorod92/foo_js_panel/releases/latest):
   double-click each `.fb2k-component` (or drag it onto foobar2000) and restart foobar2000.
   Columns UI and Spider Monkey Panel aren't needed.
2. Make Panels UI the interface: *Preferences › Display › User interface module* → **Panels UI
   (reborn)**, then restart foobar2000. If the layout wizard opens, close it.
3. Download the theme and unzip it anywhere. Eole: the green *Code* button › *Download ZIP* on
   its GitHub page.
4. **View › Panels UI › Import Columns UI layout…** and pick the theme's layout file, the one
   ending in `.fcl` (Eole: `themes/eole/columnsUI_eole.fcl`; CaTRoX: `layout/theme.fcl`). Panels UI
   builds the skin and switches to it.

The skin stays in `foo_ui_panels-skins/<theme name>` in the profile folder; pick it again any time
in *Preferences › Display › Panels UI (reborn)*. Eole's own settings (dark theme, title bar,
library filter, Navidrome) are in JS Panel's README,
[Running the Eole theme](https://github.com/santiagorod92/foo_js_panel#running-the-eole-theme);
what the import converts is in [Importing a Columns UI layout](#importing-a-columns-ui-layout).

### Skin configuration

New to skins? [Customizing Panels UI skins](docs/customizing-skins.md) walks through the basic
lines and a complete example skin, explained line by line.

The component is skin-agnostic: everything a particular skin needs beyond its scripts lives in
an optional `foo_ui_panels.ini` in the skin folder (`key = value` lines, `#` comments). Without
it, a skin gets neutral defaults. Edits are picked up live, like script edits.

| Key | Meaning (default) |
|---|---|
| `preview` | Image shown for the skin in Preferences (default: `preview.png`/`.jpg` or `screenshot.png`/`.jpg`, else a capture of the running skin). |
| `script` | Main script file. Default: the only `.txt` in the folder's top level. The Preferences page can override it. |
| `panels` | Folder of the per-panel scripts (`panels`). |
| `images` | Folder the native panels' art below is relative to (the skin folder). |
| `theme.accent_pvar` | Variable holding the accent colour, `r-g-b` (none: the Preferences accent override). |
| `theme.index_pvar`, `theme.index_default` | Variable holding the theme number used as `{theme}` in art names (`1`). |
| `font.face_pvar` | Variable holding the face when a script's `$font` names it through a variable. |
| `font.default` | Face used when none is named (`Tahoma`). |
| `font.alias.<face>` | Installed face to use when `<face>` isn't installed. |
| `font.<kind>`, `font.<panel>.<kind>` | Fonts a hosted [JS Panel](#works-with-js-panel) gets from `window.GetFontDUI`/`GetFontCUI`: `Face[, size in px][, bold][, italic][, underline]`, e.g. `Segoe UI, 13, bold`. Kinds: `default`, `tabs`, `lists`, `playlists`, `statusbar`, `console`; the panel-specific key wins, then `font.<kind>`, then `font.default`. No size: the system's. Unset: the system's fonts. The native playlists (Single Column Playlist, Table Playlist) also use `playlists`, e.g. `font.playlists = Segoe UI, 16` or `font.<panel>.playlists` for one panel: its face and size (in px, default 12; rows, group headers and the column header grow with it), without falling back to `font.default`. Unset: Segoe UI at the built-in size. `playlist_groups` sizes just the album group headers (text and cover) and `playlist_columns` just the column header, the same way (12 = the normal size), e.g. `font.playlist_groups = Segoe UI, 11`; unset, they follow `playlists`. |

On macOS the Windows UI faces need no alias: Segoe UI (with its Light, Semilight, Semibold, Bold, Black
and Italic variants), Tahoma, Verdana, Calibri and Bahnschrift draw with the system font at that weight,
Consolas and Cascadia with the system's monospaced font, Segoe Fluent Icons and Segoe MDL2 Assets draw
the icons scripts use most (playback, rating, hearts, check boxes, chevrons, menu, more, volume, repeat,
shuffle and the minimize / maximize / close window buttons) as the matching Unicode symbols, and Marlett (the Windows caption-button font)
draws its minimize, maximize, restore, close, arrow and check glyphs as the matching symbols.
| `background.image_pvar`, `background.enabled_pvar`, `background.alpha_pvar`, `background.alpha`, `background.top` | The wallpaper the main script draws (file relative to `images`, on/off variable, opacity, top offset), so native panels can show the same one. |
| `asset.bar_fill`, `asset.volume_knob` | Seek/volume bar art (`{theme}` allowed). |
| `asset.nocover`, `asset.cd_case`, `asset.cd_case_window` | Album browser: missing-cover art, case art and the cover's window inside it (`x y w h`, case pixels). |
| `playlist.header` | Show the playlist's sortable column header (`1`; default `0`, so classic skins keep their look — the layout wizard's layouts turn it on). |
| `playlist.flat` | `1` draws the playlists with flat fills: no gradients on the background and the playing row, no striping, no shading over the column header and no line under a selected row, to match a plain host list such as foobar2000's Album List (default `0`). |
| `playlist.row_format` | Titleformat for each playlist row's text (`[$num(%tracknumber%,2). ][%title%]`, so tracks without a track number show just the title). |
| `playlist.column.<n>` | Extra playlist columns, `1`, `2`, … in order: `Label\|titleformat\|width\|align`, e.g. `Bitrate\|%bitrate% kbps\|70\|right` (width in px, default `60`; align `left` or `right`, default `left`). They sit between the title and the rating, and the column header sorts by them. Columns that don't fit the panel's width are left out. |
| `table.columns` | Where a **Table Playlist** panel (`$panel(<n>,Table Playlist,…)`) takes its default columns from. Unset: Playing, Item index, Rating, Track no, Title, Album, Artist, Duration, Play Count, Last Played. `default_ui`: the columns enabled in the Default UI playlist (macOS, Preferences › Display › Playlist View), in its order and widths, when every one of them is recognised. `ini`: the `table.column.<n>` lines. |
| `table.column.<n>` | Extra columns (or, with `table.columns = ini`, the default ones) for the Table Playlist: `Label\|titleformat\|width\|align`; width `*` is the one flexible column; a titleformat of `@stars` shows the rating as stars (click to rate), `@index` the row number, `@playing` a marker on the playing row. Right-click the header to show or hide any column of the catalog (these lines, the columns foobar2000 and its components offer, and the built-in Default UI ones such as Artist, Title or File size) or reset to the default set and widths. Drag a header to move it, drag a separator to resize, click a header to sort. The choice is remembered. |
| `drawrect.zero_fills` | `1`: a `$drawrect` width or height of 0 reaches the panel's edge, as in the original Panels UI (`.pui` imports set it). Default `0`: a 0 draws nothing. |
| `button.feedback` | Light up buttons with no hover art under the pointer and darken them while pressed (`1`; `0` turns it off). |
| `asset.rating_stars` | Playlist rating-star art, `{n}` = 0–5 stars. Without it the playlist shows no stars. |
| `spectrum.mirror_below`, `spectrum.grow`, `spectrum.raise` | Spectrum strips shorter than N px draw the reflection; grow/raise them by N px. |
| `popup.size`, `popup.size.<file>` | Size of a `POPUP:` window, `W H` (`400 500`). |
| `window.size` | Client size `W H` the window takes when you switch to this skin (or the value changes); you can resize it afterwards, and your size is kept across restarts. Unset: the window keeps its size. |
| `mini.size`, `mini.anchor` | The skin's compact layout for **View › Panels UI › Mini mode**: client size `W H`, and the corner that stays put (`RIGHT TOP`, …; default top-left). Unset: no mini mode. |
| `mini.saved_w_pvar`, `mini.saved_h_pvar` | Variables that remember the full size while in mini mode — name the skin's own if its restore button reads them (default: reserved ones). |
| `command.<label>` | A skin command listed under **View › Panels UI › Skin commands** (so it can get a keyboard shortcut): one button action, or several separated by `;`. |
| `cover.pvar`, `cover.pattern` | Set this variable to the track folder's cover (`*folder*.*`) before each panel script runs. |
| `panel.remap.<name>` | Replace a `$panel()`: `<new name>` or `<new name>\|<new type>`. |
| `panel.<name>.script` | Script for a hosted [JS Panel](#works-with-js-panel) `$panel(<name>,JS Panel,…)`, relative to the skin folder (e.g. `js/now_playing.js`). Unset: JS Panel's own script. |
| `panel.<name>.fallback` | A JS Panel script for a panel that hosts a foobar2000 UI element by name, used when no installed element has that name (on macOS most Windows-only elements; needs JS Panel). `skin-lint` reports a missing file. |
| `panel.<name>.transparent` | `1`: that hosted JS Panel is drawn over the skin beneath it instead of its own background (its script sees `window.IsTransparent`). |
| `panel.<name>.follow_selection` | `0`: this Playlist or Table Playlist panel always shows the active playlist; by default (`1`) it shows the playlist selected in a Playlist Manager, if the layout has one. |
| `panel.<name>.windowless` | `1`: that JS Panel has no window of its own: Panels UI draws it into the skin at its `$panel` call, so whatever the script draws later lands on top of it and, with `transparent = 1`, it sees the skin beneath it as it is right now. Mouse, wheel and keys reach it from the skin's window (a skin button over it still wins; a touchpad's small wheel movements add up to whole steps). Tracks and files dragged over it reach the script too (drops elsewhere in the window still go to the playlist), and the script's pseudo-caption drags the window. Needs a JS Panel that supports it (otherwise it gets a window as before; drag and drop needs JS Panel 1.9). |
| `action.remap.<action>` | Run another button action instead. |
| `onboarding.pvars` | First-run flags set to 1 when a popup opens: names, `prefix*`, `!exclusion`. |
| `pvar.once.<name>` | Set this variable once, then leave it to the user. |
| `color.<role>`, `color.<panel>.<role>` | Native panels' colours (`r g b`, `r-g-b` or `#rrggbb`); the panel-specific key wins. Each key can have a `.light` variant (`color.playlist.background.light = 246 246 246`) used while foobar2000 is in light mode (macOS: the system's or the app's appearance; Windows: foobar2000's dark mode setting), so one skin carries both palettes and follows the switch without a reload. Panels: `playlist`, `album_list`, `quick_search`, `lyrics`, `seekbar`, `volume`. Roles: `background`, `overlay` (dimming over the wallpaper), `text`, `text_secondary`, `text_dim`, `highlight` (selection; default: the theme accent), `separator`, `row_text`, `row_text_selected`, `selection` (selected rows), `playing` (the playing row), `header_background` (column header; set, the header isn't shaded) (playlist; `selection` and `playing` default to `highlight`), `hover`, `placeholder` (album browser), `frame` (quick search). Unset: the built-in dark look. A hosted [JS Panel](#works-with-js-panel) gets them from `window.GetColourDUI`/`GetColourCUI` (panel = its `$panel` name): `text`, `background`, `highlight`, `selection` (else `highlight`), `selection_text` (else `row_text_selected`), `inactive_selection`; `highlight` and `selection` default to the theme accent, the rest to the system's colours. |

## What's implemented

- **UI in 8 languages** (English, Español, Português, 中文, 日本語, Français, Deutsch, Русский): menus, Preferences, the native panels' menus and messages, the
  welcome screen and the layout wizard follow the system language (Windows: the display
  language; macOS: the first preferred language), or pick one in **Preferences › Display ›
  Panels UI (reborn) › General › Language** and restart foobar2000. Skins draw their own text,
  so a skin stays in the language it was written in. Log lines, *Copy Diagnostics* and the
  skin linter's findings stay in English, since they go into bug reports.
- A log (`foo_ui_panels.log`, verbose on request) and **Copy Diagnostics** in Preferences, for
  bug reports — see [Reporting a problem](#reporting-a-problem).
- Full foobar2000 UI replacement on Windows (`user_interface` service, same slot as the Default
  UI or Columns UI); a full-window layout element on macOS.
- The Panels UI script engine: titleformat-driven canvas with `$panel`, `$button`/`$button2`,
  `$imageabs2`, `$drawrect`, `$font` (incl. glow), `$alignabs`, persistent `$setpvar`/`$getpvar`
  variables and the skin's button actions (transport, playback order, window size, popups…).
  Skins can also read `%pui_skin_folder%`, `%pui_profile_folder%` (the foobar2000 profile folder),
  `%pui_mini_mode%` (`1` in mini mode, false for `$if` otherwise), `%pui_dark%` (`1` in dark mode,
  the same appearance the `.light` colours follow) and `%pui_zoom%` (percent)
  and look files up with `$findfile(pattern)` (Panel Stack Splitter's, `*`/`?` in the file name).
  `$has_albumart()` is true while the playing track has cover art (not counting the skin's
  `nocover` image), for `$if`.
  From Panels UI 0.13: `$fontexists(face)` (true when the font is installed, for `$if`) and
  `%_trackinfo_notrack%` (true while nothing plays); `$glass(…)` (Windows Vista glass) is
  ignored and `%glass%` is always false, so skins take their non-glass look.
- Native versions of the panels fooAvA uses: track display (CD case, rating stars), seek bar,
  volume, grouped playlist, spectrum analyser, peak meter, album art, album browser + cover
  flow, playlist switcher (also for the old *Library Filter*), quick search and a synced-lyrics
  panel — all drawn by the component itself, so they work the same on macOS.
- **Playlist switcher**: artists › albums › tracks; double-click or Enter plays a track from
  where it sits in its album, right-click adds it to the current playlist.
- **Playlist manager** (`$panel(<name>,Playlist manager,…)`): foobar2000's own playlist manager
  rebuilt as a panel, with *Name*, *Items*, *Duration* and *Total Size* columns and the active
  playlist in bold. Drag a column separator in the header to resize that column (the Name column
  takes the rest; the widths are remembered per panel). Right-click the header to show or hide the
  *Items*, *Duration* and *Total Size* columns. Click and the arrow keys only select; double-click
  or Space activates. Enter renames on macOS (F2 everywhere; Enter activates on Windows), Delete
  removes (Backspace too on macOS). Renaming happens in the name cell with the text selected, and
  stays tied to the playlist you started on even if the list changes underneath. The **+** button
  asks whether to make a *New Playlist* or a *New Autoplaylist…* (the autoplaylist starts with an
  empty query and opens foobar2000's own autoplaylist editor straight away); **−** removes the
  selected playlist; **…** and right-click (which acts on the clicked row without moving the
  selection) open *Rename*, *Remove*, *New Playlist*, *New Autoplaylist…*, *Restore* (closed
  playlists), *Save All…*, *Save…* and *Load…*. Autoplaylists also get *Edit Autoplaylist…*. Font:
  the skin's `lists` font. Colours: `color.playlist_manager.background`, `text`, `text_secondary`,
  `lines`, `header`, `selection`, `button`, `button_hover`, `edit_background`.
- **Biography panel** (`$panel(<name>,Biography,…)`, also the old *Biography View*): the playing
  artist's photo, biography and Last.fm link, from your Navidrome server (see
  [Works with foo_navidrome](#works-with-foo_navidrome)); the mouse wheel scrolls it. Colours:
  `color.biography.background`, `text`, `text_secondary`, `link`.
- Grouped playlist: keyboard navigation (arrows, Page Up/Down, Home/End with Shift to extend
  the selection, Enter to play, type a few letters to jump to a title or album artist), drag
  selected tracks to reorder them, and drop files or folders from Explorer / Finder onto it
  (dropped anywhere else in the window, they're added to the end of the active playlist).
  Double-clicking an album's group header plays its first track.
- **Table Playlist** (`$panel(<name>,Table Playlist,…)`): a flat playlist with one row per track
  and columns, like the Default UI's. Right-click the header to show or hide columns or reset them,
  drag a header to move it, drag a separator to resize, click a header to sort; the choice is
  remembered. The columns come from `table.columns` / `table.column.<n>` (see
  [Skin configuration](#skin-configuration)). With a Playlist Manager in the layout, this panel and
  the grouped Playlist show the playlist selected there, without activating it
  (`panel.<name>.follow_selection = 0` makes a panel always show the active one); activating a
  playlist (also from Search or the Album Browser) selects the active one in the Playlist Manager
  and shows it in the table. While a panel that follows the selection is on screen, File and Edit
  menu commands (paste, undo, sort, add files...) first make the shown playlist active, so they act
  on what the panel shows: from skin buttons, the menu bar (on macOS, opening any menu bar menu
  does it) and, with such a panel focused, Ctrl/Cmd shortcuts. Global hotkeys, and shortcuts with
  another panel focused, still act on the active playlist.
- Buttons with the action `Playback/Now playing` (or `View/Show now playing`) select the playing
  track in its playlist, switching to that playlist if needed, and scroll the playlist to it. A
  button action can run several actions separated by `;`, as `command.<label>` does.
- Panel types `spectrum-analyzer` and `album-art-extended` host the foobar2000 UI elements
  *Spectrum* and *Album Art (Extended)* (e.g. from macOS component suites that provide them)
  instead of Panels UI's own spectrum and album art.
- Playlist **column header**: click **Album**, **Title**, **Rating**, **Length** or one of the
  skin's own columns (`playlist.column.<n>`, e.g. codec, bitrate, sample rate, bit depth) to sort
  the playlist by it, click again to reverse (an arrow shows which way); right-click it for the
  same choices. Sorting by anything but the album splits the
  album groups, as in any grouped view. Off unless the skin turns it on (`playlist.header = 1`; the layout wizard's layouts do).
- Sorting follows your system's language order (Windows: the regional format; macOS: the list
  sort order, which follows the primary language), in the playlist, the playlist switcher's tree
  and the album browser: Chinese titles sort by Pinyin on a Chinese system, case doesn't matter,
  and numbers sort by value (*Track 9* before *Track 10*).
- Playlist rows show the track number only when the track has one; skins change the row text
  with `playlist.row_format`.
- Seek bar: hover to see the time under the pointer (and a marker), drag to scrub and release to
  seek, the mouse wheel jumps 5 seconds, and with the bar focused (Tab) ←/→ seek 5 seconds
  (Shift: 30), Home restarts the track.
- Volume: the mouse wheel and the arrow keys change it in 2.5 dB steps, Home/End mute or set it
  to full, double-click toggles mute, and hovering shows the level in dB.
- The skin's buttons show a hand pointer, and the ones with no hover art of their own light up
  under the pointer and darken while pressed (`button.feedback = 0` in the skin's ini turns that
  off).
- Lyrics panel: a timing correction per track on top of the global one, "Search online again"
  to replace wrong lyrics (even ones from tags or a sidecar file), and lrclib.net's
  instrumental tracks shown as such. Synced lyrics found anywhere (tags, sidecar `.lrc`, cache)
  win over plain ones.
- **Karaoke highlight**: with word-timed lyrics (enhanced LRC, `<mm:ss.xx>` before each word or
  syllable) the current line fills in word by word as it's sung. Right-click › **Karaoke
  highlight** can also estimate it for ordinary line-timed lyrics, or turn it off.
- **Sync lyrics by tapping**: right-click › **Sync these lyrics by tapping** turns plain (or
  badly timed) lyrics into LRC. The track restarts, and you press Space or click as each line
  starts (Backspace undoes the last one and jumps back a little, Esc cancels). Then right-click
  to save it as a `.lrc` next to the track (local files) or in the lyrics cache. Lyrics in the
  file's own tags still come first on later plays.
- Right-click **Edit code…** on a panel to edit its script, applied live with **Apply** or
  Ctrl+S (⌘S on macOS): the syntax is coloured, a status line shows the cursor position and a
  quick check (unknown functions, missing arguments, unbalanced parentheses), and **Revert** goes
  back to the script as it was when opened. Or edit the skin's scripts or `foo_ui_panels.ini` in
  any editor: saved changes are picked up within a second.
- Skin diagnostics in **View › Console**: functions the skin uses that aren't supported (yet),
  missing skin images, and panels no installed element can host.
- Script problems on the skin itself: a panel whose script is missing or doesn't compile gets a
  small red **!** in its corner — hover for the details, click to edit the code (the main
  script's shows at the bottom right of the window). **View › Panels UI › Show script problems**
  turns the markers off.
- The player window reopens where you left it, at the same size — and so do its views: each
  playlist's scroll position and the album last picked in the album browser / cover flow.
- **Zoom**: the whole skin scales with the display (automatic: Windows display scaling; old
  skins were drawn for 96 dpi and look tiny on a high-DPI screen otherwise), or by hand from
  **View › Panels UI › Zoom in / Zoom out / Reset zoom** or the Preferences page — 75% to 300%,
  sharp text and art at any size. The window keeps the skin's size in skin pixels.
- **View › Panels UI** menu — every entry can get a keyboard shortcut (Preferences › Keyboard
  Shortcuts): **Mini mode** (the skin's compact player, for skins that declare one —
  `mini.size`), zoom, **Reload skin**, **Layout wizard…**, **Skin ›** (switch between the skins in your skins
  folder, applied right away) and **Skin commands ›** (the skin's own `command.<label>` actions).
- Keyboard and screen readers: **Tab** / **Shift+Tab** move between the panels that take keys
  (playlist, seek bar, volume, album browser, playlist switcher, search, lyrics), the focused one outlined; each
  panel has a name screen readers announce ("Playlist", "Album browser"…).
- The system's media controls (Windows' media overlay / SMTC, macOS Now Playing) are run by
  foobar2000 itself for whichever UI owns the main window; Panels UI hands the core its window
  the same way the Default UI does, so nothing extra is needed.
- foobar2000's **View › Always on Top** (Alt+A) keeps the Panels UI window on top; also on the
  Preferences page.
- Skins can use these from their own buttons too: `ONTOP:TOGGLE`, `ZOOM:IN`/`ZOOM:OUT`/
  `ZOOM:RESET`, `MINIMODE:TOGGLE`, `PVAR:TOGGLE:<variable>` (flips a 0/1 variable),
  `JSPANEL:<name>[:<info>]` (every [JS Panel](https://github.com/santiagorod92/foo_js_panel) script
  gets `on_notify_data(name, info)`, `info` parsed as JSON when it is; JS Panel scripts also hear
  about every skin variable a button or setting changes),
  `WINDOWSIZE:<w>:<h>[:<LEFT|CENTER|RIGHT>:<TOP|CENTER|BOTTOM>]` (resizes the window's client area,
  keeping that corner in place; default top-left),
  `PANEL:HIDE:<name>`/`PANEL:SHOW:<name>`/`PANEL:TOGGLE:<name>` (hides or shows a `$panel`),
  `PANEL:MOVE:<name>:<x>,<y>,<w>,<h>` (places it there instead of where the script puts it) and
  `PANEL:RESET:<name>` (back to the script's place; every override is dropped when the skin reloads),
  `WINDOWSTYLE:hidetitlebar`/`WINDOWSTYLE:showtitlebar` (as `$windowstyle()`),
  `PREFERENCES` (this component's Preferences page), `URL:<address>`, `SKIN:CHOOSE_FOLDER` and
  `SKIN:IMPORT_FCL[:<path>]` (see [Importing a Columns UI layout](#importing-a-columns-ui-layout)),
  `SKIN:IMPORT_FOOAVA[:<installer or folder>]` (see [Setting up fooAvA](#setting-up-fooava)) and
  `SKIN:IMPORT_PUI[:<file.pui>]` (see [Setting up another Panels UI skin](#setting-up-another-panels-ui-skin-pui)).
- Switching skin or main script in Preferences applies immediately (no restart). The skin picker
  shows a preview of the skin: its own (`preview` in `foo_ui_panels.ini`, else a `preview.png` /
  `screenshot.png` in its folder), else a picture the component takes of it the first time it is
  shown (kept in the profile's `foo_ui_panels-previews` folder).
- The Preferences page and the main window's title bar, menu bar and menus follow foobar2000's
  **Dark Mode** (Preferences › Display › Default User Interface; on *Auto* it tracks Windows' app
  theme live, also with Panels UI as the UI module).
- Windows: the empty part of the menu bar works like the title bar: drag it to move the window
  (handy with skins that hide the title bar), double-click it to maximize.
- Windows: a skin that hides the title bar (and the menu bar) gets no frame strip along the top
  of the window; that edge and its corners still resize it.
- Album browser / cover flow: type to search by artist or album (Backspace edits, Esc clears),
  right-click empty space to sort by artist, album, year, decade or recently added (remembered), arrow
  keys / Page Up/Down / Home/End move through the grid.
- The Album Art panel cross-fades to the new cover on a track change.
- Right-click the now-playing cover (the Album Art panel, or the panel a skin draws its cover
  in): **View cover** at full size, **Open cover file**, **Show in folder**, or **Search for the
  cover online**.
- Button tooltips and the skin's own window title (`$settitle`, e.g. "artist - title" while
  playing).
- The skin's tray icon (`$settray`): on Windows a notification-area icon — click to show/hide the
  player, right-click for play/pause, stop, previous/next, show/hide and exit — and minimising
  sends the player to the tray; on macOS the same menu from a menu-bar icon.
- GDI+-style outlines (`$gp_set_pen` + `$gp_draw_rectangle`) next to the existing brush fills.
- **macOS support**: the same engine and panels run on macOS (Cocoa + CoreGraphics/CoreText),
  shipped in the same `.fb2k-component` as the Windows build, with the same Preferences page
  (General, Script, Variables and Overrides tabs, same wording and choices — including "the
  component's own folder" as a skin) and full-resolution Retina rendering.
  Panels that host foobar2000's own UI elements only work if a Mac element of the same name
  exists; `panel.<name>.fallback` in the skin's ini gives such a panel a JS Panel script to run
  instead (see [Skin configuration](#skin-configuration)).

## Works with foo_navidrome

[foo_navidrome](https://github.com/santiagorod92/foo_navidrome) — browse and stream a
Navidrome / Subsonic server inside foobar2000 — is written by the same author, and the two
components cooperate when both are installed (nothing to configure, and each works fine on its
own):

- **Ratings**: the skin's rating stars (now-playing panel and playlist) work on Navidrome tracks
  too — the rating is saved on the server through foo_navidrome, so it shows up in Navidrome's
  web UI and every other client.
- **Album browser / cover flow**: your Navidrome albums appear next to the Media Library ones,
  with their cover art; clicking one plays it. *Recently added* orders them by the date the server
  added them (needs foo_navidrome 1.31 or newer; older versions don't send that date).
- **Playlist switcher panel**: browse Navidrome artists, albums and their tracks and play them
  straight from the skin (the tracks need foo_navidrome 1.38 or newer; older versions list the
  albums only).
- **Quick search**: after the Media Library and playlist matches, the server's search adds its
  matching songs to the *Search results* playlist (needs foo_navidrome 1.40 or newer).
- **Biography panel**: the playing artist's photo and biography from the server (Last.fm's
  through Navidrome), for any track whose artist the server knows (needs foo_navidrome 1.38 or
  newer).
- **Lyrics panel**: a Navidrome track's lyrics come from your server (synced ones scroll and
  highlight like a local `.lrc`), looked up as soon as the track plays — no need to turn on
  online search. When the server has none, lrclib.net is tried if online search is on, or from
  the panel's "Search online" link.
- **Server in the Media Library (foobar2000 2.26.4 or newer)**: when the Media Library has a
  `navidrome://` folder (added with foo_navidrome 1.50 or newer through the Media Library's
  network location dialog), the server's songs are already library tracks, so the album browser,
  the playlist switcher panel and quick search take them from the Media Library only and stop
  adding the server's own list: one source, no duplicates. Biography, lyrics and ratings keep
  asking the server. A view opened before the library finished loading catches up with F5.

## AI assistants (MCP)

Panels UI has a built-in [Model Context Protocol](https://modelcontextprotocol.io) server, so an AI
assistant can build and maintain skins in your running foobar2000: read and edit the skin's files,
see the window, press its buttons, change its variables and check it for problems. Same on Windows
and macOS, nothing else to install. [JS Panel](https://github.com/santiagorod92/foo_js_panel) has its
own server for the JavaScript inside a skin's JS Panels; with both connected, the assistant can work
on a whole theme like Eole.

1. **Preferences › Display › Panels UI (reborn) › MCP** (or *View › Panels UI › MCP server › Enabled*):
   turn on *MCP server for AI assistants*. The server listens on `http://127.0.0.1:41760/mcp` (the
   next free port up to 41769 if that one is taken), only on this computer.
2. In the same tab, pick your client and press **Copy command**: it copies the whole command or
   configuration, token included, for **Claude Code** (`claude mcp add --transport http foo_ui_panels …
   --header "Authorization: Bearer <token>"`), **Codex** (a `[mcp_servers.foo_ui_panels]` block for
   `~/.codex/config.toml`), **Gemini CLI** (`gemini mcp add --transport http …`), **Cursor**
   (`~/.cursor/mcp.json`), **VS Code** (`mcp.json`) and **Claude Desktop** (through
   [`mcp-remote`](https://www.npmjs.com/package/mcp-remote), needs Node.js). The token is shown masked
   until you press the eye button, and the preview under the list masks it too; **New token** replaces
   it. *View › Panels UI › MCP server › Copy client setup* still copies all of them at once.
3. Ask, for example: *"Move the cover to the right, make the title bigger and add a button that
   toggles the playlist."*

| Tool | What it does |
|---|---|
| `get_skin` | the active skin: folder, main script, the other skins, window size, every panel with its rect, script problems |
| `list_files` / `read_file` / `search_files` | the skin's files (and the other skins', and `<profile>/themes`) |
| `edit_file` / `write_file` | change a file (a unique piece of text replaced, or the whole file): the skin reloads and the answer lists its script problems |
| `screenshot_window` | the player window as a PNG |
| `click` | press at a point, as a user would (runs the skin button there) |
| `run_action` / `set_variable` / `get_variables` / `eval_titleformat` | a button action (`PANEL:`, `SKIN:`, playback…), the skin's variables, an expression with the skin's functions |
| `lint_skin` / `reload_skin` / `set_active_skin` | an offline check of a skin folder; reload; switch skins (a new skin is a folder written under the skins root) |
| `get_script_reference` | every `$function`, the `foo_ui_panels.ini` keys, how JS Panels are hosted |
| `read_log` / `get_diagnostics` | `foo_ui_panels.log` and the *Copy Diagnostics* report |

**Security.** The server can change files and run commands, so it is off until you turn it on,
accepts connections from this computer only, requires the token on every request and refuses
requests from web pages (Host and Origin checks). *MCP server › New token* replaces the token. Files
can only be touched in the skins folder and `<profile>/themes`, and the first time a file is
overwritten its original is kept in `<profile>/foo_ui_panels-backups/`.

## Works with JS Panel

[JS Panel](https://github.com/santiagorod92/foo_js_panel) (`foo_js_panel`, same author) draws panels
with JavaScript, on Windows and macOS. A skin places one like any other UI element,
`$panel(<name>,JS Panel,x,y,w,h)`, and `panel.<name>.script` in `foo_ui_panels.ini` picks the
script it runs, so each JS Panel in a skin runs its own file. With JS Panel installed the layout
wizard offers four layouts that use it, scripts included in the skin's `js/` folder (right-click
any of them › *Edit script…*):
- *Albums + JS*: the Album browser with a now-playing bar (album cover, title, artist, progress)
  instead of the status bar.
- *Playlist + JS*: the playlist with that bar.
- *Cover + JS*: a large album cover with a see-through JS Panel over its bottom (title, artist,
  progress, in the skin's `font.Overlay.*` / `color.Overlay.*`); clicking it publishes
  `cover.full`, and the skin's script reads it with `$getvalue` to drop the playlist and widen
  the cover.
- *Library + Navidrome*: the Media Library as artists › albums and the Navidrome artists, in two
  JS Panels left of the playlist, plus the bar. Click one of them, then double-click or Enter plays
  and Ctrl+double-click / Ctrl+Enter adds; arrows, Page Up/Down and Home/End move, ←/→ fold and
  unfold an artist in the library tree. Each component works without the other: without JS Panel such a panel stays
empty and the skin's problem list says why.

A JS Panel script can also drive the skin: JS Panel's `panelsui` object reads and writes the skin's
persistent variables (`$getpvar`, `$setpvar`; the skin repaints) and runs button actions such as
`MINIMODE:TOGGLE`. That's how an imported Eole switches its views. It can also hide, show and move
the skin's panels (`panelsui.ShowPanel`, `MovePanel`…, the `PANEL:` actions) and read where they are
(`panelsui.GetPanelRect`). With `panel.<name>.transparent = 1` in `foo_ui_panels.ini` a JS Panel is
drawn over the skin beneath it (background image, gradient, the cover of a Now playing panel),
like a pseudo-transparent panel in Columns UI; `panel.<name>.windowless = 1` goes further and draws
it into the skin itself, so the skin can draw over it too. A JS Panel's `window.GetColourDUI`/`GetFontDUI` (and
the CUI ones) return the skin's colours and fonts (`color.*`, `font.*` in
[Skin configuration](#skin-configuration)), so a script follows the skin it's in without editing.
`panelsui.Eval(expr)` runs titleformat the way the skin does (`$getpvar`, `%_width%`,
`%pui_mini_mode%`…), and scripts hear `on_panelsui_mini_mode(on)` and `on_panelsui_zoom(percent)`
when the window enters or leaves mini mode or the zoom changes, and
`on_panelsui_panel_changed(name, visible, x, y, w, h)` when a skin panel is shown, hidden or moved. For state the skin should show but
not keep (a hovered item, a loading flag) a script calls `panelsui.SetValue(name, value)` and the
skin reads it with `$getvalue(name)`: nothing is saved, the skin repaints only when the value
changes, and every value is dropped when the skin reloads. Actions that replace the skin
(`SKIN:…`, `WIZARD:…`, `MENU`) run right after the script's call returns, since they replace the
panel that asked.

### Importing a Columns UI layout

Themes made for Columns UI + Spider Monkey Panel (Eole and the like) ship a layout export, a
`.fcl` file. **View › Panels UI › Import Columns UI layout…** turns one into a Panels UI skin and
switches to it, no tools needed:

1. Download the theme and unzip it anywhere (for Eole, the folder that has `themes` and
   `wsh-data` in it; for a Spider Monkey Panel 1.6 theme like CaTRoX, the one with `packages`).
2. Install JS Panel if you don't have it (the theme's panels are JavaScript).
3. **View › Panels UI › Import Columns UI layout…** and pick the theme's `.fcl` (Eole:
   `themes/eole/columnsUI_eole.fcl`).

The theme's `themes` folder is copied into the foobar2000 profile folder (replacing an older copy)
and its `wsh-data` too, without overwriting settings you already have. Spider Monkey Panel 1.6
packages in its `packages` folder (each folder with a `package.json`) are installed into
`foo_spider_monkey_panel/packages/<id>` in the profile, where JS Panel finds them, and the fonts
in its `fonts` folder go to `foo_js_panel/fonts`, where JS Panel (1.8.0 or later) loads them for
foobar2000 alone, so its icon fonts work without installing them. The skin is written to
`foo_ui_panels-skins/<theme name>` and stays there: pick it again in Preferences like any other.
Splitters, tab stacks and Panel Stack Splitter containers (with their layout scripts) become the
skin's `main.txt`. A Panel Stack Splitter child placed by its stack's script or position fields
(*forced layout*) keeps that placement; the others are laid out the way the stack does, one after
another down or across it, each with its fixed size or its share of what's left (CaTRoX is built
that way). `$showpanel`/`$movepanel` by index work like the `_c` ones by name. Each Spider Monkey
Panel, and each WSH Panel Mod panel written in JScript, becomes a JS Panel running its script, with its
properties (both the 1.x settings and 1.6's: an in-memory script, a script file or a package, and
the panel name, which the script sees as `window.Name`); ESLyric/OpenLyrics and Shpeck/spectrum panels become Panels UI's own *Lyric Show* and
*Spectrum*, playlist/library/album art panels their Panels UI equivalents. A panel with no known
equivalent is placed by its name, and the import tells you which ones those are. A script that sets
`UIHacks.FrameStyle` (Eole does) hides the window's title bar, as on Columns UI.

From a source checkout, `make fcl-skin FCL=theme.fcl SKIN=<folder> [PRESET=name] [OUTLINE=1]`
writes the same skin without foobar2000 (`OUTLINE=1` draws each panel's box and name instead).

## Reporting a problem

Bugs go to [GitHub issues](../../issues/new/choose) — the bug report form walks you through it.
The component keeps a log and can put everything a report needs on the clipboard:

1. **Preferences › Display › Panels UI (reborn) › Diagnostics**: tick **Verbose logging (for bug
   reports)** and click **Apply** (macOS applies it right away).
2. Make the problem happen again.
3. Click **Copy Diagnostics** and paste it into the issue. It has the component, foobar2000 and
   OS versions (and the build: x64, ARM64EC, x86 or macOS), the skin folder and main script, its
   panels (with each hosted script, which ones are transparent and any `PANEL:` hide/move in
   effect), the script problems the engine found, the installed components and the recent log.
   Your user name is replaced in paths and your persistent variables' values are left out; read
   it before posting anyway.

**Report an Issue…** on the same tab opens the bug report form. If foobar2000 crashed or the
player window doesn't come up, **Open Log Folder** (**Show Log in Finder** on macOS) shows
`foo_ui_panels.log` in your foobar2000 profile folder — attach that file instead. Without verbose
logging the log only keeps warnings and errors (plus one line per session with the versions); it
rotates at 2 MB to `foo_ui_panels.log.1`. Warnings and errors also show in **View › Console** as
`Panels UI:` lines.

## Roadmap

- More Panels UI skins from the 0.9.x days: fooAvA and *basic* are tested; other `.pui` skins
  import the same way, but may use functions or panels not covered yet (see Contributing).

## Contributing

Everyone is welcome to contribute — bug reports, fixes and new features alike.

**Other old Panels UI skins.** This project was built around fooAvA, but the goal is to run any
Panels UI skin from the foobar2000 0.9.x days. If you try another skin and something renders
wrong, a function isn't supported, or a panel is missing, just
[open an issue](../../issues) — it will be looked into. Helpful details:

- the skin's name and where to get it (link to the original download);
- the output of **Copy Diagnostics** (see [Reporting a problem](#reporting-a-problem)): versions,
  the skin's panels and the script problems the engine found;
- a screenshot of what you see (and, if you can, of how it should look);
- the script of the affected panel (right-click › **Edit code…**) or the titleformat function
  that fails;
- the `Panels UI:` lines from **View › Console** — they list what the skin uses that isn't
  supported — or, with a source checkout, the output of `make skin-lint LINT_DIR=<skin folder>`,
  which checks a skin folder without foobar2000 (functions, images, panel scripts, `asset.*` art).

The script functions the engine implements are listed in
[docs/SCRIPT_FUNCTIONS.md](docs/SCRIPT_FUNCTIONS.md).

**Pull requests.** Fixes and new features are welcome. The tools and versions you need are
listed under [Development environment](#development-environment). A few conventions keep
things smooth:

- **Every change is cross-platform.** Logic lives in platform-free C++ (`src/core`,
  `src/panels`); anything that needs the OS goes through `src/gfx/canvas.h` / `src/ui/view.h`
  and is implemented for both `src/platform/win` and `src/platform/mac`. `make check-portable`
  (also run in CI) verifies the core compiles without Windows headers.
- Both builds should pass: `./build.sh` (Windows) and `./scripts/mac-build.sh` (macOS) — CI
  checks both on every PR.
- `make test` runs the unit tests (`tests/`, host compiler, under ASan/UBSan — also in CI on
  Linux and macOS). `make win-test` (Linux, wine) and `make win11-arm-test` (Mac, Windows 11 ARM
  VM) build the same suite for Windows, which is where the `_WIN32` file-access paths run. They
  cover the parts of the engine that don't need foobar2000: the script functions themselves
  (against a recording canvas), script/config parsing, `$eval`, menu action matching, LRC/lrclib
  parsing, playlist reordering, the native panels' layout/scrolling/keyboard logic
  (`src/core/list_logic`), the Preferences model, the skin linter. Add a case when you touch
  those. Whole scripts are covered by *golden* render tests: the welcome screen and
  `tests/skins/synthetic` (a test skin that calls every script function and places every panel
  kind) are run and each canvas call compared with `tests/golden/*.txt` — when a change in what
  they draw is intended, `UPDATE_GOLDEN=1 make test` regenerates them; review the diff. A new
  script function is a row in the table in `src/core/script_runtime.cpp` plus a call in
  `tests/skins/synthetic/synthetic.txt` (a test checks); run `make docs` after.
- UI text goes through `tr("English text")` / `trf("… {0} …", { args })` / `N_()` (for a
  constant used later), `src/core/i18n.h`: the English text is the key and
  each row of `src/core/i18n_table.cpp` holds its text in every other language, in the order of
  `kLanguages` (`src/core/i18n.h`). `make test` first runs `make i18n-check`
  (`scripts/i18n-check.py`), which fails on a string missing in any language;
  `make i18n-missing` lists them (`ARGS=ja` for one language). Adding a language = a
  `Language` value, a `kLanguages` entry and one more string in every row.
- Use [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, …): they
  drive the automated releases (see [Releases](#releases)).
- Update this README when you add or change a feature (e.g. *What's implemented*, *Roadmap*),
  so the docs stay in sync with the code.
- No comments in the code (sources, scripts, CMake, Makefile, workflows): name things so they
  read on their own, and put the *why* of anything surprising in the commit message.

Not sure where to start, or want to discuss an idea first? Open an issue.

## Building from source

### Development environment

No Windows PC or Visual Studio needed: the Windows DLL is cross-compiled on Linux, and the macOS
bundle builds either on a Mac or cross-compiled on Linux. CI builds both on every PR. For
reference, this is what the project is developed and tested with today:

| | Used for development | Minimum / notes |
|---|---|---|
| **Dev OS** | Linux ([Omarchy](https://omarchy.org), Arch-based) | any Linux with LLVM ≥ 19 (CI: Ubuntu 24.04), or a Mac for the macOS build |
| **foobar2000** | v2.26 for Windows (x64, under Wine 11 Staging) and v2 for Mac (latest) | foobar2000 v2.x |
| **foobar2000 SDK** | `SDK-2026-12-03-v2` from [reupen/foobar2000-sdk-unmodified](https://github.com/reupen/foobar2000-sdk-unmodified) (`build.sh` and CI fetch the latest tag) | a foobar2000 v2 SDK; only `SDK-2026-09-16` and newer are tested |
| **C++ standard** | C++20 | |
| **Windows compiler** | clang-cl / lld-link (LLVM 23) + CMake 4 + Ninja | LLVM **19+** for x64 (the MSVC STL headers reject older Clang), **22** for ARM64EC; CMake 3.21+; Visual Studio/MSVC isn't used or tested |
| **Windows SDK / CRT** | Windows SDK 10.0.26100 + MSVC CRT, fetched by [xwin](https://github.com/Jake-Shadle/xwin) (x86_64 + aarch64) | |
| **Windows targets** | x64, ARM64EC and x86, all cross-compiled with the same clang-cl toolchain | ARM64EC needs a recent LLVM: built and tested with 22 (CI pins it) |
| **macOS toolchain** | Linux cross-build with `clang` + `ld64.lld` against the macOS 14.5 SDK (from Xcode 15.4); CI uses the `macos-latest` runner's Xcode | Xcode command line tools + CMake + Ninja on a Mac; deployment target **macOS 11.0**, universal (arm64 + x86_64) |
| **Runtime testing** | Wine (fast loop), a Windows 11 VM ([dockur/windows](https://github.com/dockur/windows)) and a macOS 14 Sonoma VM ([dockur/macos](https://github.com/dockur/macos)) | any Windows 10/11 or macOS 11+ machine with foobar2000 v2 |
| **Build tooling** | GNU Make, bash, git | |

The unit tests (`make test`) and the skin linter use the host compiler and need neither the SDK
nor foobar2000.

Run `make hooks` once after cloning: it installs the git hooks that run
`scripts/conventions-check.py` (no code comments, one final newline, Conventional Commits, no AI
attribution, CHANGELOG entry for a release), the same check CI's *Conventions* workflow runs on
every PR. `make conventions-check` runs it by hand.

### Happy path: build it and try it live

`make help` lists every target.

**Linux (Windows build, running under Wine)**, the main dev loop:

```sh
sudo pacman -S --needed clang lld llvm cmake ninja          # once (Arch shown)
cargo install xwin && xwin --accept-license --arch x86,x86_64,aarch64 splat --output ~/.xwin
make test        # unit tests + golden render tests (host compiler, ASan/UBSan)
make run         # build.sh (fetches the SDK if missing), install into Wine foobar2000, relaunch
```

Pick **Panels UI (reborn)** as the *User interface module* in *Preferences › Display* and
point it at a skin folder (see [Installation](#installation) and
[Skin configuration](#skin-configuration)). After each code change
run `make run` again. `make launch` restarts foobar2000 without rebuilding, and
`make skin-lint LINT_DIR=<skin folder>` checks a skin without running foobar2000.

**macOS** (Apple Silicon or Intel; Xcode's command line tools are enough):

```sh
brew install cmake ninja llvm lld xwin                       # once; llvm/lld/xwin only for the Windows builds
make test        # unit tests (host clang, ASan/UBSan)
make mac-build   # build-mac/foo_ui_panels.component (universal)
make build       # the Windows DLL too (make build-arm64ec for Windows on ARM)
```

`scripts/toolchain.sh` finds the inputs every build and test script uses: the SDK next to the
checkout or, failing that, the copy foo_navidrome keeps in `~/.local/share/foo_navidrome-sdk`;
xwin in `~/.xwin` or `~/.local/share/xwin/sdk`; Homebrew's clang-cl and lld-link on macOS. Run
it on its own to see what it picked.

With foobar2000 quit, copy the bundle to
`~/Library/foobar2000-v2/user-components/foo_ui_panels/foo_ui_panels.component`, start
foobar2000 and add the **Panels UI** layout element (see [Installation](#installation)).
A bundle copied from another machine has to be re-signed ad hoc
(`codesign --sign - --force --deep <bundle>`), or macOS kills it on load.

### Cross-platform testing in VMs (Docker)

Most development happens on Linux, so both real platforms run as VMs in containers on the
same box, driven by helper scripts from the maintainer's sibling repos (`../macos-devbox`
→ `mvm`, `../windows-devbox` → `wvm`; point at other copies with `MVM=` / `WVM=`). On a Mac, the macOS VM is
[terminal-mac](https://github.com/govijr/terminal-mac) instead, driven by foo_navidrome's
`scripts/terminal-mac.sh` (the same commands as `mvm`; the `mac-vm-*` targets and `ui-test.sh mac`
pick it there):

| VM | Based on | Used for |
|---|---|---|
| **Windows 11** | [dockur/windows](https://github.com/dockur/windows), unattended install | what Wine fakes or lacks: Dark Mode, DPI scaling, native theming, GDI+ text rendering |
| **macOS 14 Sonoma** | [dockur/macos](https://github.com/dockur/macos) | the macOS bundle on a real Cocoa/CoreText stack |

```sh
# Windows 11
make win11                     # boot, open the VM screen (noVNC) in the browser, then win11-test
make win11-test                # build, deploy the DLL + skins/$SKIN into the VM, relaunch, screenshot
make win11-skin SKIN=fooava    # re-copy a skin (into the component folder, Panels UI's default)
make win11-theme ARGS=dark     # Windows app theme; win11-dpi ARGS=144 for 150% scaling

# macOS
make mac-vm                    # boot, open the VM screen (noVNC) in the browser, then mac-vm-test
make mac-vm-test               # mac-build, deploy the bundle into the VM, relaunch foobar2000, screenshot
make mac-vm-skin SKIN=fooava   # copy a skin from skins/ into the guest
make mac-vm-navidrome          # install foo_navidrome there (latest release) ...
make mac-vm-navidrome-config   # ... and copy its server settings from the local Wine profile
```

**Windows 11 ARM on an Apple Silicon Mac.** The VM foo_navidrome sets up (QEMU with Apple's
hypervisor, `../foo_navidrome/scripts/win11-arm.sh`; one-time install and provisioning in
foo_navidrome's README) runs this repo too, with the same target names:

```sh
make win11-arm                 # start the VM and open its screen in the browser
make win11-arm-test            # unit tests built for Windows, run in the guest
make win11-arm-deploy          # build ARM64EC, install it (+ skins/$SKIN) in the guest, restart, screenshot
make win11-arm-deploy ARCH=x64 # the x64 build instead (foobar2000 for ARM runs it emulated)
make win11-arm-provision ARCH=x86  # once: a portable 32-bit foobar2000 in C:\fb2k-x86 for the x86 build
make win11-arm-deploy ARCH=x86 # the x86 build, in that 32-bit foobar2000
make win11-arm-status          # any win11-arm.sh command: -down, -shot, -ssh, -fb2k ARGS='log 60 ERROR', ...
```

In the Windows guest, pick **Panels UI (reborn)** as the user interface module once and then
`make win11-snapshot`. `make win11-<cmd>` / `make mac-vm-<cmd>` pass through to `wvm` / `mvm`:
`win11-shot`, `mac-vm-click ARGS='x y'`, `mac-vm-snapshot ARGS=name`, and so on. Each disk sits
on a host bind mount with reflink snapshots, so a broken guest is one restore away. No VM? Any
real Windows or Mac machine with foobar2000 v2 works the same way.

### Driving the UI from scripts, and letting an LLM agent do it

`scripts/ui-test.sh <wine|win11|mac> <scenario>` drives the real foobar2000 with Panels UI on
every platform through the same scenarios, and checks `foo_ui_panels.log`, the process and crash
reports. Under Wine it doesn't touch your mouse or keyboard: `tools/wclick.c` runs inside Wine
and posts input straight to the window (Hyprland host, screenshots via `grim`); the VMs take
VNC input.

```sh
make ui-smoke                              # Wine: deploy, relaunch, skin + window + playback, log checks
make ui ARGS=solo                          # the same with foo_navidrome moved out of the profile (restored after)
SIBLING=foo_js_panel make ui ARGS=solo     # ... or without JS Panel
make ui-bridge / make mac-vm-bridge        # the Panels UI <-> JS Panel bridge, checked by tests/skins/bridge/js/probe.js
make win11-smoke / make mac-vm-smoke       # the same scenario on real Windows 11 / the macOS VM
make ui-mcp / make mac-vm-mcp              # the MCP server: every tool through scripts/mcp-check.sh (curl) on tests/skins/mcp
make ui-compare ARGS='smoke'               # all three, step matrix marking where they differ (PARALLEL=1: at once)
make ui ARGS='restart'                     # graceful close, install build/ DLL, relaunch + play
make ui ARGS='click X Y r'                 # also dbl, wheelN, key:VK, type:TEXT, bmclick, …
make ui ARGS='shot build/ui-test/after.png'
make ui ARGS='pvars key=value'             # edit persisted panel vars (foobar2000 stopped)
```

The layout wizard's previews (`res/wizard/*.png`, built into the component) are screenshots of
each template taken by `scripts/wizard-previews.sh`: it runs them in a throwaway portable
foobar2000 with its own Wine prefix and profile, playing a made-up library of synthesized tracks
and generated covers (`scripts/wizard-demo-library.sh`) — rerun it after changing a template.

Together with `make win11-test` / `win11-shot` and `make mac-vm-test` / `mac-vm-shot` in the VMs, a change can be checked
end to end with nothing but commands. A coding agent (the maintainer uses [Claude
Code](https://claude.com/claude-code)) runs the same loop: build, click through the skin,
take a screenshot and compare it with the expected render, on Wine, real Windows and macOS.
[`AGENTS.md`](AGENTS.md) holds the project rules for any such agent (Claude Code
reads it too). The golden render tests
(`make test`) catch drawing regressions without foobar2000 at all.

The skin engine and every panel are platform-free C++ (`src/core`, `src/panels`) drawing through
a small canvas/view interface (`src/gfx`, `src/ui`); each platform supplies that layer
(`src/platform/win`: Win32 + GDI/GDI+, `src/platform/mac`: Cocoa + CoreGraphics/CoreText).

**Windows** — cross-compiled on Linux with `clang-cl` + `lld-link` against the Windows SDK/CRT
from [xwin](https://github.com/Jake-Shadle/xwin) — no Visual Studio needed.

```sh
# prerequisites (Arch shown): clang, lld, llvm, cmake, ninja, and xwin
sudo pacman -S --needed clang lld llvm cmake ninja
cargo install xwin && xwin --accept-license --arch x86,x86_64,aarch64 splat --output ~/.xwin

./build.sh                    # -> build/foo_ui_panels.dll          (x64)
WIN_ARCH=arm64ec ./build.sh   # -> build-arm64ec/foo_ui_panels.dll  (Windows on ARM; make build-arm64ec)
WIN_ARCH=x86 ./build.sh       # -> build-x86/foo_ui_panels.dll      (32-bit foobar2000; make build-x86)
```

The ARM64 build is ARM64EC, the flavour foobar2000 v2 for Windows on ARM itself is built as, so
it runs natively there instead of through x64 emulation. clang-cl gets there with a few
adjustments, all in `CMakeLists.txt` and `cmake/clang-cl-win64.cmake` (the why is in `docs/agents/rules/build.md`): the
SDK's x86-only intrinsics are stubbed, and the C runtime is linked dynamically: xwin's ARM64 UCRT
has no ARM64EC objects, so `build.sh` generates an ARM64EC import library for it
([`scripts/ucrt-arm64ec-lib.sh`](scripts/ucrt-arm64ec-lib.sh)), and the runtime DLLs come from
foobar2000's own folder.

The foobar2000 SDK is **not** vendored. It's expected next to the checkout (the same layout
[foo_navidrome](https://github.com/santiagorod92/foo_navidrome) uses, so both can share one
copy), and `build.sh` fetches the latest
[official SDK](https://github.com/reupen/foobar2000-sdk-unmodified) there if it's missing:

```
<parent>/
  foobar2000/   SDK, foobar2000_component_client, shared, ...
  pfc/
  foo_ui_panels/   <- this repo
```

`make run` builds, installs into a local foobar2000 (Wine) and relaunches it —
see [`scripts/deploy.sh`](scripts/deploy.sh).

**macOS** — `./scripts/mac-build.sh` (or `make mac-build`) builds the universal
`build-mac/foo_ui_panels.component`: natively on a Mac (CMake + Ninja + Xcode command line
tools), or cross-compiled on Linux with `clang` + `ld64.lld` against a `MacOSX.sdk` extracted
from an Xcode `.xip` ([`scripts/extract-macos-sdk.py`](scripts/extract-macos-sdk.py), default
location `~/.macos-sdk/MacOSX.sdk`).

Maintainers can also runtime-test the macOS build without a Mac. `make mac-vm-test` deploys it
into a local macOS VM ([dockur/macos](https://github.com/dockur/macos) on Linux/KVM, driven by
an `mvm` helper script; set its path with `MVM=`) and relaunches foobar2000 there.
`make mac-vm-skin` copies a skin from `skins/` into that VM, `make mac-vm-navidrome` installs
[foo_navidrome](https://github.com/santiagorod92/foo_navidrome) there (latest release, or
`NAVIDROME=<tag or .fb2k-component>`) and `make mac-vm-navidrome-config` copies its settings
(server, login, custom headers) from the local Wine foobar2000.

## Releases

Releases are automated with [semantic-release](https://github.com/semantic-release/semantic-release)
from [Conventional Commits](https://www.conventionalcommits.org/): every push to `main` with a
`feat:`/`fix:`/`perf:`/`refactor:` commit cuts a new semver release: a `v<version>` tag and a
GitHub release whose notes are the changelog, with the multi-arch `.fb2k-component` attached
(Windows x64 + ARM64EC + x86, macOS universal), which is then
published to foobar2000.org. [`CHANGELOG.md`](CHANGELOG.md) has the full history, every version
in detail. Changes reach `main` through pull requests.

## Support

Panels UI is free and open source, and I build it in my spare time. If it's useful to you,
you can buy me a coffee on [Ko-fi](https://ko-fi.com/santirod): it helps me keep testing on every
platform, follow foobar2000 SDK updates and add what the community asks for.

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/santirod)

## License

The component's source code is released under the [MIT License](LICENSE). It includes
[miniz](https://github.com/richgel999/miniz) 3.1.2 (MIT, `third_party/miniz/LICENSE`) and
[bzip2](https://sourceware.org/bzip2/) 1.0.8 (BSD-style, `third_party/bzip2/LICENSE`).
fooAvA and its artwork belong to dawxxx666, who licenses them under CC BY-NC-SA 3.0.
