# Skin configuration reference

Every key a skin's `foo_ui_panels.ini` understands. For a gentler introduction, see [Customizing a Panels UI skin](customizing-skins.md); for the script functions, see [SCRIPT_FUNCTIONS.md](SCRIPT_FUNCTIONS.md).

## Skin configuration

New to skins? [Customizing Panels UI skins](customizing-skins.md) walks through the basic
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
| `font.default` | Face used when none is named. Unset, or when the Overrides tab sets a font: that font, else foobar2000's default (Segoe UI on Windows, the system font on macOS). |
| `font.alias.<face>` | Installed face to use when `<face>` isn't installed. |
| `font.<kind>`, `font.<panel>.<kind>` | Fonts a hosted [JS Panel](js-panel-and-navidrome.md#works-with-js-panel) gets from `window.GetFontDUI`/`GetFontCUI`: `Face[, size in px][, bold][, italic][, underline]`, e.g. `Segoe UI, 13, bold`, or `, 13, bold` for the default font. Kinds: `default`, `tabs`, `lists`, `playlists`, `statusbar`, `console`; the panel-specific key wins, then `font.<kind>`, then `font.default`. No size: the system's. Unset: the system's fonts. The native playlists (Single Column Playlist, Table Playlist) also use `playlists`, e.g. `font.playlists = Segoe UI, 16` or `font.<panel>.playlists` for one panel: its face and size (in px, default 12; rows, group headers and the column header grow with it), without falling back to `font.default`. Unset: the default font at the built-in size. `playlist_groups` sizes just the album group headers (text and cover) and `playlist_columns` just the column header, the same way (12 = the normal size), e.g. `font.playlist_groups = Segoe UI, 11`; unset, they follow `playlists`. |

On macOS the Windows UI faces need no alias: Segoe UI (with its Light, Semilight, Semibold, Bold, Black
and Italic variants), Tahoma, Verdana, Calibri and Bahnschrift draw with the system font at that weight,
Consolas and Cascadia with the system's monospaced font, Segoe Fluent Icons and Segoe MDL2 Assets draw
the icons scripts use most (playback, rating, hearts, check boxes, chevrons, menu, more, volume, repeat,
shuffle and the minimize / maximize / close window buttons) as the matching Unicode symbols, and Marlett (the Windows caption-button font)
draws its minimize, maximize, restore, close, arrow and check glyphs as the matching symbols.

A face that isn't installed draws with the default font instead (an icon face with an installed
symbol font such as Segoe UI Symbol or DejaVu Sans, as under Wine), so a skin made on another
system still shows its text. `$font(,12)` names no face and uses the default font.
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
| `panel.<name>.script` | Script for a hosted [JS Panel](js-panel-and-navidrome.md#works-with-js-panel) `$panel(<name>,JS Panel,…)`, relative to the skin folder (e.g. `js/now_playing.js`). Unset: JS Panel's own script. |
| `panel.<name>.fallback` | A JS Panel script for a panel that hosts a foobar2000 UI element by name, used when no installed element has that name (on macOS most Windows-only elements; needs JS Panel). `skin-lint` reports a missing file. |
| `panel.<name>.transparent` | `1`: that hosted JS Panel is drawn over the skin beneath it instead of its own background (its script sees `window.IsTransparent`). |
| `panel.<name>.follow_selection` | `0`: this Playlist or Table Playlist panel always shows the active playlist; by default (`1`) it shows the playlist selected in a Playlist Manager, if the layout has one. |
| `panel.<name>.windowless` | `1`: that JS Panel has no window of its own: Panels UI draws it into the skin at its `$panel` call, so whatever the script draws later lands on top of it and, with `transparent = 1`, it sees the skin beneath it as it is right now. Mouse, wheel and keys reach it from the skin's window (a skin button over it still wins; a touchpad's small wheel movements add up to whole steps). Tracks and files dragged over it reach the script too (drops elsewhere in the window still go to the playlist), and the script's pseudo-caption drags the window. Needs a JS Panel that supports it (otherwise it gets a window as before; drag and drop needs JS Panel 1.9). |
| `action.remap.<action>` | Run another button action instead. |
| `onboarding.pvars` | First-run flags set to 1 when a popup opens: names, `prefix*`, `!exclusion`. |
| `pvar.once.<name>` | Set this variable once, then leave it to the user. |
| `color.<role>`, `color.<panel>.<role>` | Native panels' colours (`r g b`, `r-g-b` or `#rrggbb`); the panel-specific key wins. Each key can have a `.light` variant (`color.playlist.background.light = 246 246 246`) used while foobar2000 is in light mode (macOS: the system's or the app's appearance; Windows: foobar2000's dark mode setting), so one skin carries both palettes and follows the switch without a reload. Panels: `playlist`, `album_list`, `quick_search`, `lyrics`, `seekbar`, `volume`. Roles: `background`, `overlay` (dimming over the wallpaper), `text`, `text_secondary`, `text_dim`, `highlight` (selection; default: the theme accent), `separator`, `row_text`, `row_text_selected`, `selection` (selected rows), `playing` (the playing row), `header_background` (column header; set, the header isn't shaded) (playlist; `selection` and `playing` default to `highlight`), `hover`, `placeholder` (album browser), `frame` (quick search). Unset: the built-in dark look. A hosted [JS Panel](js-panel-and-navidrome.md#works-with-js-panel) gets them from `window.GetColourDUI`/`GetColourCUI` (panel = its `$panel` name): `text`, `background`, `highlight`, `selection` (else `highlight`), `selection_text` (else `row_text_selected`), `inactive_selection`; `highlight` and `selection` default to the theme accent, the rest to the system's colours. |
