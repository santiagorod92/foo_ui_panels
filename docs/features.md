# What Panels UI supports

The full list of what the engine implements: script functions, panels, actions and settings.

## What's implemented

- **UI in 8 languages** (English, Español, Português, 中文, 日本語, Français, Deutsch, Русский): menus, Preferences, the native panels' menus and messages, the
  welcome screen and the layout wizard follow the system language (Windows: the display
  language; macOS: the first preferred language), or pick one in **Preferences › Display ›
  Panels UI (reborn) › General › Language** and restart foobar2000. Skins draw their own text,
  so a skin stays in the language it was written in. Log lines, *Copy Diagnostics* and the
  skin linter's findings stay in English, since they go into bug reports.
- A log (`foo_ui_panels.log`, verbose on request) and **Copy Diagnostics** in Preferences, for
  bug reports — see [Reporting a problem](../README.md#reporting-a-problem).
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
  [Works with foo_navidrome](js-panel-and-navidrome.md#works-with-foo_navidrome)); the mouse wheel scrolls it. Colours:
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
  [Skin configuration](skin-configuration.md#skin-configuration)). With a Playlist Manager in the layout, this panel and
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
  `SKIN:IMPORT_FCL[:<path>]` (see [Importing a Columns UI layout](js-panel-and-navidrome.md#importing-a-columns-ui-layout)),
  `SKIN:IMPORT_FOOAVA[:<installer or folder>]` (see [Setting up fooAvA](skins.md#setting-up-fooava)) and
  `SKIN:IMPORT_PUI[:<file.pui>]` (see [Setting up another Panels UI skin](skins.md#setting-up-another-panels-ui-skin-pui)).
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
  instead (see [Skin configuration](skin-configuration.md#skin-configuration)).
