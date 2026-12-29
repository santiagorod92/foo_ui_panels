# AI assistants (MCP)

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
