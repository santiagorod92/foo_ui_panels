---
paths:
  - "src/mcp/**"
  - "src/core/mcp_server.cpp"
  - "scripts/mcp-check.sh"
  - "tests/test_mcp.cpp"
---

# MCP server

- **MCP server:** `src/core/mcp_server.cpp` over the shared `src/mcp/` (see Shared conventions › MCP servers):
  `get_skin` (from `SkinEngine::describe` + `panel_rect`), `screenshot_window` (`MainWindow::capture` →
  `image_pixels` → `mcp::png`), `click` (`press` + `handle_click` + `release_press`, as the hosts do),
  `run_action` (deferred with `inMainThread`, like `panels_ui_api::run_action`), pvars, `eval_text`,
  `lint_skin`, `set_active_skin`, `get_script_reference` (`script_functions_markdown()` + `docs/skin-configuration.md`,
  `docs/features.md` and `docs/js-panel-and-navidrome.md`, embedded by `cmake/embed_text.cmake`), and the shared file tools rooted
  at the active skin, the skins root and `<profile>/themes`: a write reloads the skin and answers with
  its script problems (a `.js` write is left to JS Panel's hot reload); the first original goes to
  `<profile>/foo_ui_panels-backups`. Settings `cfg_var.5A1E93C7-…` (on) / `cfg_var.C83B2D15-…` (token),
  menu *View › Panels UI › MCP server* (`main_menu.cpp`). `ui-test.sh <wine|mac> mcp` runs
  `scripts/mcp-check.sh` on `tests/skins/mcp`; on the Windows 11 ARM VM the same script runs through an
  ssh tunnel to the guest's port (the Host check ignores the port).
- `src/mcp/` — the MCP core shared with foo_js_panel (`json`, `mcp`, `mcp_files`; SDK-free, `tests/test_mcp.cpp`);
  `src/core/mcp_server.{h,cpp}` — Panels UI's tools and lifecycle.
