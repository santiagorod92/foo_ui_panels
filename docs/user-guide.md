# Panels UI user guide

Installing Panels UI, its first run and the layout wizard, updates, and what to do when something goes wrong.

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

1. Download `foo_ui_panels_<version>.fb2k-component` from the [Releases](https://github.com/santiagorod92/foo_ui_panels/releases) page.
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
lyrics, spectrum) — each with a screenshot of it. With [JS Panel](js-panel-and-navidrome.md#works-with-js-panel) installed it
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

## Reporting a problem

Bugs go to [GitHub issues](https://github.com/santiagorod92/foo_ui_panels/issues/new/choose) — the bug report form walks you through it.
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
