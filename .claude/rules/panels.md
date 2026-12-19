---
paths:
  - "src/panels/**"
---

# Native panels

- `src/panels/` — native panels, one `ui::View` each: `track_display`, `seekbar`, `volume`,
  `playlist_view`, `spectrum` and `peak_meter` (painted on the host's render thread,
  `render_fps`), `album_art` (now-playing cover, "Album Art"), `popup`
  (settings popup), `album_list` ("Graphical Browser"/"Album list"/"Chronflow" — no stock DUI
  element; Media Library + Navidrome albums, grid or cover flow), `lyrics_panel` ("Lyric Show":
  LRC sync, tags → sidecar → cache → `navidrome_lyrics_api` (navidrome:// tracks, always on, worker
  thread, result cached as LRC via `lyrics_text`) → lrclib.net; `lyr.*` pvars), `quick_search` (+ the
  server's search through v4, appended to *Search results*), `library_tree`
  ("Playlist switcher"/"Library Filter", self-drawn tree, tracks from v3 `list_tracks` after the albums),
  `biography` ("Biography", v3 `artist_info` + the photo over `http_get`), `playlist_manager`
  ("Playlist manager", the native manager's list and toolbar; GUID-tracked rename, per-playlist
  duration/size cache, toolbar menus through `ui::popup_menu_above`), `cover_menu` (now-playing cover right-click menu +
  full-size viewer, shared by album_art/track_display).
