# Customizing Panels UI skins

A skin is a folder with a **script** (a `.txt` file) that lays out the window, and an optional
**`foo_ui_panels.ini`** with settings for the built-in panels. The script is foobar2000's
titleformat language (the one of playlist columns) plus drawing functions such as `$drawrect` and
`$panel`. It runs again on every repaint, so a saved change shows up at once.

Scripted panels inside a skin (Eole's, CaTRoX's, the JS layouts of the layout wizard) are JS
Panels: their guide is [JS Panel scripts](https://github.com/santiagorod92/foo_js_panel/blob/main/docs/js-panel-scripts.md).
The full list of `$functions` is [SCRIPT_FUNCTIONS.md](SCRIPT_FUNCTIONS.md), and every
`foo_ui_panels.ini` key is in the README's [Skin configuration](skin-configuration.md#skin-configuration).

## Where to edit

- **Preferences › Display › Panels UI (reborn) › General** shows the skins folder and the active
  skin (each skin is a subfolder). **Layout wizard…** makes a new skin you can then change.
- The **Script** tab edits the active skin's main script (**Apply** on Windows, **Save** or ⌘S on
  macOS). Any text editor works too: Panels UI notices the saved file.
- The **Overrides** tab sets the font, its size and the accent colour without touching the skin.
  Blank, the font is foobar2000's default (Segoe UI 9 pt on Windows, the system font on macOS).
  The size scales the built-in panels (playlists, library, album grid, search, biography,
  lyrics) and every `$font` that names no face; a skin's named faces keep their size.

## The basics

Coordinates are in pixels from the window's top-left corner. `%_width%` and `%_height%` are the
window's size, and `$eval(…)` does arithmetic, so a skin can follow the window as it's resized.
Colours are written `r-g-b` (`255-128-0`) in the script and `r g b` in the `.ini`.

| Line | What it does |
|---|---|
| `$drawrect(0,0,%_width%,40,brushcolor-36-38-46 pencolor-null)` | A rectangle 40 pixels high across the top, filled with that colour and with no outline (`pencolor-null`). |
| `$font(Segoe UI,12,bold)` | The font for the text that follows: face (empty for the default font), size, style (`bold`, `italic`, `underline`, or empty for regular). An optional fourth argument is the colour. |
| `$drawstring(%title%,12,318,256,22,235-238-245)` | Text in a box: what to write, then x, y, width, height and colour. Extra options: `center`, `right`, `vcenter`, `wrap`. |
| `$alignabs(20,120,400,24,left,top)Some text` | Another way to place text: the box, then the text right after the closing bracket. |
| `$imageabs2(0,0,0,0,0,0,12,8,logo.png)` | An image from the skin folder at x 12, y 8. The first two numbers are the size it's drawn at (0 = its own); the next four crop it (0 = the whole image). |
| `$panel(Cover,Album Art,12,52,256,256)` | A built-in panel: a name you choose, its type and its rectangle. |
| `$textbutton(6,4,32,32,⏮,,Previous,TOOLTIP,Previous)` | A clickable text button: rectangle, label, label under the mouse (empty: the same), action, then an optional tooltip. |
| `$if(%isplaying%,…,…)` | The first part while something plays, the second otherwise. `%ispaused%` works the same. |
| `$getpvar(my.compact)` / `PVAR:TOGGLE:my.compact` | A variable the skin keeps between sessions, and a button action that switches it between 0 and 1. Test it with `$strcmp($getpvar(my.compact),1)`: `$if` alone treats a variable that was never set as true. |

Panel types: `Single Column Playlist` (the playlist), `Album Art`, `Seekbar`, `Volume`,
`Spectrum`, `Peakmeter`, `Lyric Show`, `Album list` (the cover browser), `Playlist switcher`
(artists › albums › tracks), `Playlist manager` (the list of playlists), `Quick Search`,
`Track Display`, `Biography`, and `JS Panel` for a scripted panel.

Button actions: `Play` (play/pause), `Previous`, `Next`, `Stop`, `MENU` (the main menu),
`PREFERENCES`, `MINIMODE:TOGGLE`, `ONTOP:TOGGLE`, `ZOOM:IN` / `ZOOM:OUT`, `PVAR:SET:<name>:<value>`,
`PVAR:TOGGLE:<name>`, and any main menu command by its path (`View/Console`).

## Example: a player with a cover you can hide

A top bar with transport buttons, seek and volume bars, the cover with the title and artist on the
left, the playlist on the right, and a button that hides the cover so the playlist takes the whole
width. Create a folder in the skins folder (for example `my-skin`) with these two files and pick it
as the active skin.

**main.txt**

```
$drawrect(0,0,%_width%,%_height%,brushcolor-24-25-30 pencolor-null)
$drawrect(0,0,%_width%,40,brushcolor-36-38-46 pencolor-null)
$font(Segoe UI Symbol,13,,225-228-235)
$textbutton(6,4,32,32,⏮,,Previous,TOOLTIP,Previous)
$textbutton(38,4,32,32,$if(%isplaying%,$if(%ispaused%,▶,⏸),▶),,Play,TOOLTIP,Play / pause)
$textbutton(70,4,32,32,⏭,,Next,TOOLTIP,Next)
$drawrect(120,18,$eval(%_width% - 240),4,brushcolor-52-55-64 pencolor-null)
$if(%isplaying%,$ifgreater(%length_seconds%,0,$drawrect(120,18,$eval({%_width% - 240} * %playback_time_seconds% / %length_seconds%),4,brushcolor-230-120-60 pencolor-null),))
$panel(Seekbar,Seekbar,120,12,$eval(%_width% - 240),16)
$drawrect($eval(%_width% - 110),18,90,4,brushcolor-52-55-64 pencolor-null)
$drawrect($eval(%_width% - 110),18,$eval(90 * %panel_volume% / 1000),4,brushcolor-160-165-175 pencolor-null)
$panel(Volume,Volume,$eval(%_width% - 110),12,90,16)
$if($strcmp($getpvar(my.compact),1),,$panel(Cover,Album Art,12,52,256,256))
$font(Segoe UI,12,bold)
$if($strcmp($getpvar(my.compact),1),,$drawstring($if(%isplaying%,%title%,Nothing playing),12,318,256,22,235-238-245))
$font(Segoe UI,10)
$if($strcmp($getpvar(my.compact),1),,$drawstring($if(%isplaying%,%artist%),12,340,256,18,160-165-175))
$font(Segoe UI,10,,225-228-235)
$textbutton(12,$eval(%_height% - 34),120,26,$if($strcmp($getpvar(my.compact),1),Show cover,Hide cover),,PVAR:TOGGLE:my.compact)
$panel(Playlist,Single Column Playlist,$if($strcmp($getpvar(my.compact),1),0,281),40,$if($strcmp($getpvar(my.compact),1),%_width%,$eval(%_width% - 281)),$eval(%_height% - 80))
```

| Line | Explanation |
|---|---|
| 1 | Paints the whole window dark grey: the background everything else is drawn on. |
| 2 | The top bar, a slightly lighter strip 40 pixels high. |
| 3 | The font for the buttons: Segoe UI Symbol has the ⏮ ▶ ⏸ ⏭ symbols. The empty third argument keeps the regular style; the fourth is the light grey colour. |
| 4–6 | The buttons, 32 pixels apart. The middle one shows ⏸ while playing and ▶ when paused or stopped. |
| 7–9 | The seek bar. The `Seekbar` panel only takes the clicks and drags, so the skin draws the bar itself: the track (line 7), then the played part in orange (line 8: the width is the bar's width × time played ÷ length; `$ifgreater` skips it for streams with no length). Its right end stays 120 pixels from the window's edge (`%_width% - 240` wide, starting at 120). |
| 10–12 | The volume, drawn the same way: the track, the level (`%panel_volume%` goes from 0 to 1000) and the `Volume` panel that takes the clicks and the wheel. |
| 13 | The cover, a 256-pixel square under the bar. `$strcmp($getpvar(my.compact),1)` is true when the variable is 1; the empty part between the commas means "nothing" then, so the panel isn't placed and Panels UI hides it. |
| 14–17 | The title in bold and the artist below it, under the cover, hidden the same way. |
| 18 | The font of the next button (regular, light grey). |
| 19 | The button that hides or shows the cover, 34 pixels above the bottom. `PVAR:TOGGLE:my.compact` switches the variable between 0 and 1, and the label follows it. |
| 20 | The playlist: right of the cover, or the whole width when `my.compact` is 1. |

**foo_ui_panels.ini**

```
script = main.txt
playlist.header = 1
playlist.column.1 = Bitrate|%bitrate% kbps|70|right
color.background = 24 25 30
color.text = 225 228 235
color.highlight = 230 120 60
```

| Line | Explanation |
|---|---|
| `script = main.txt` | The main script (needed only when the folder has more than one `.txt`). |
| `playlist.header = 1` | Shows the playlist's column header; click a column to sort by it. |
| `playlist.column.1 = Bitrate\|%bitrate% kbps\|70\|right` | An extra playlist column: label, titleformat, width, alignment. Add `playlist.column.2`… for more. |
| `color.background`, `color.text` | Colours of the built-in panels, so they match the skin. `color.playlist.background` sets just the playlist's. |
| `color.highlight` | The selection colour of the built-in panels (default: the skin's accent). |

## Changing an existing skin

- **Colours of the playlist, seek bar, browser…**: the `color.*` lines of `foo_ui_panels.ini`.
- **Fonts**: `font.default`, or `font.alias.<face>` to swap a font the skin names but you don't
  have.
- **Sizes and positions**: the numbers in the script's `$panel(…)` lines; `$eval` expressions keep
  a panel attached to the right or bottom edge.
- **Something the skin shows or hides with a variable**: its buttons usually set them with
  `PVAR:` actions; the **Variables** tab of the Preferences page lists them and lets you change
  them directly.
- Copy the skin's folder before big changes. If something doesn't show up, look in the log
  (`foo_ui_panels.log` in the profile folder; *Preferences › Diagnostics › Open Log Folder*), with
  verbose logging on for more detail.
