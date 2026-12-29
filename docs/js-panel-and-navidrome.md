# Panels UI with JS Panel and foo_navidrome

How Panels UI works together with its sister components [JS Panel](https://github.com/santiagorod92/foo_js_panel) and [foo_navidrome](https://github.com/santiagorod92/foo_navidrome).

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
[Skin configuration](skin-configuration.md#skin-configuration)), so a script follows the skin it's in without editing.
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
