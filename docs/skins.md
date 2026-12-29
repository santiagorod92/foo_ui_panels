# Setting up skins and themes

Step-by-step setup for fooAvA, other Panels UI (`.pui`) skins, and Eole or any other Columns UI theme.

## Setting up fooAvA

fooAvA is distributed by its author (link above) as a Windows installer for the old Panels UI.
Panels UI reads that installer and turns it into a skin; you don't run the installer itself (it
targets foobar2000 0.9). This works the same on Windows and macOS:

1. Install Panels UI: download `foo_ui_panels_<version>.fb2k-component` from the
   [Releases](https://github.com/santiagorod92/foo_ui_panels/releases) page, double-click it (or drag it onto foobar2000) and restart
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

## Setting up another Panels UI skin (.pui)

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

## Setting up Eole (or another Columns UI theme)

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
[Running the Eole theme](https://github.com/santiagorod92/foo_js_panel/blob/main/docs/themes.md#running-the-eole-theme);
what the import converts is in [Importing a Columns UI layout](js-panel-and-navidrome.md#importing-a-columns-ui-layout).
