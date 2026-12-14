# foo_ui_panels — reborn (foobar2000 v2)

Ground-up reimplementation of discontinued **Panels UI** (`foo_ui_panels`, ~fb2k 0.9.5.2)
for **foobar2000 v2 — Windows x64 + ARM64EC + x86, macOS (universal)**. Original closed-source — skin compatibility goal, not recompile.
See `DESIGN.md` for roadmap/facts, `FORMAT.md` for legacy type→DUI mapping.

## Working rule: every change is cross-platform
Port started 2026-09-29 (foo_navidrome's rule, its CLAUDE.md "Working rule"): every feature/fix
lands on BOTH platforms, all builds + CI legs green, release zip = `mac/` bundle + `x64/` +
`arm64ec/` DLLs + the x86 DLL at the zip root (fb2k's 32-bit slot).
- Logic (script engine, panels, models, actions) is platform-free C++ in `src/core` /
  `src/panels`, drawing via `gfx::Canvas` and windowing via `ui::View`/`ui::ViewHost`/
  `ui::MainWindow` + the `ui::` service functions. No `HWND`/`HDC`/Cocoa there — only
  `#include "../fb2k.h"`, never `win_sdk.h`. `make check-portable` (also in CI) enforces it.
- A new platform need = a new method/function in `src/gfx/canvas.h` or `src/ui/view.h`,
  implemented in BOTH `src/platform/win/` and `src/platform/mac/`.
- **Every change is verified on both platforms before it ships** — logic, panel or platform
  code alike: (1) `make test` + `make check-portable` (+ `make skin-lint
  LINT_DIR=tests/skins/synthetic`), with new pure logic covered by a unit/golden test;
  (2) both builds; (3) runtime on Windows in the local Wine foobar2000 (`make deploy`,
  `scripts/ui-test.sh` to click/type/screenshot); (4) runtime on macOS in the VM
  (`make mac-vm` / `make mac-vm-test`, `mvm click|key|shot`); real Windows 11 (`make win11-test`)
  when the change touches theming, DPI or native controls. On an Apple Silicon Mac host the same
  round is `make test`, `make mac-build`, `make build`, then `make win11-arm-test` (the unit
  tests on real Windows) and `make win11-arm-deploy` (`ARCH=x64`, `ARCH=x86` for the other builds) in the Windows 11 ARM VM. Exercise the changed feature
  itself, not just "it loads". Anything that couldn't be checked (and why) goes in the PR.
- macOS integration: a `user_interface` module ("Panels UI (reborn)", Preferences › Display —
  verified in the VM) owning its window, plus a `ui_element_mac` layout element ("Panels UI").
- macOS runtime testing: the local VM in sibling repo `../macos-devbox` (`mvm`, dockur/macos,
  Intel guest — bundle must keep its x86_64 slice). `make mac-vm-test` = mac-build → deploy →
  relaunch → screenshot; `make mac-vm` boots it and opens the noVNC tab only once macOS is up
  (input during OpenCore's picker cancels its auto-boot timeout; `VNC=0` = no tab); `make mac-vm-skin`, `make mac-vm-navidrome[-config]` (foo_navidrome + its Wine settings), `make mac-vm-<mvm cmd>`. Never `docker prune`/`rm`.
- Real Windows 11 runtime testing (Dark Mode, DPI, native theming — what Wine fakes): sibling
  `../windows-devbox` (`wvm`, dockur/windows). `make win11-test` = build → `wvm deploy` → copy
  skins/$SKIN into the component folder (Panels UI's default skin dir; `wvm deploy` recreates
  that folder, so the skin is re-copied every time) → relaunch → screenshot. `win11-skin` drops
  names Windows can't hold (stray `*`/`\` files a skin's scripts wrote under Wine) — scp aborts
  the whole copy on one. The guest needs Panels UI picked as UI module once (then
  `make win11-snapshot`). `make win11-<wvm cmd>`: `-theme ARGS=dark`, `-dpi ARGS=144`, `-shot`.

## Shared conventions (foo_ui_panels ⇄ foo_navidrome ⇄ foo_js_panel)

foo_ui_panels (Panels UI), foo_navidrome and foo_js_panel (JS Panel) are sister components,
sibling checkouts under one parent (`../foo_ui_panels`, `../foo_navidrome`, `../foo_js_panel`).
They're developed together, installed together and tested in the same foobar2000. **This section
is identical in all three repos' CLAUDE.md** and holds only what's true for more than one;
anything repo-specific stays in the repo's own sections.
- **Editing it:** change all three copies in the same round, keep the subsection order below, one
  terse bullet per fact (`**Topic:** fact`), no narrative or session logs. Check they match:
  `for r in foo_navidrome foo_js_panel; do diff <(awk '/^## Shared conventions/{f=1} /^## /&&!/^## Shared/{f=0} f' ../foo_ui_panels/CLAUDE.md) <(awk '/^## Shared conventions/{f=1} /^## /&&!/^## Shared/{f=0} f' ../$r/CLAUDE.md); done`.
- **What goes here:** a rule, tool, layout or gotcha that's useful in more than one repo (SDK,
  build layout, versioning, logging, release, test environments, troubleshooting). If it's useful
  in only one repo, it goes in that repo's own sections.

### How they work together
- **Contracts:** foo_navidrome publishes `service_base` interfaces, and foo_ui_panels vendors a
  GUID-matched copy of the contract header and finds it with `service_enum_t` at runtime. There's
  no build coupling, and the feature is a no-op when the other component is missing. foo_navidrome's
  "Cross-compatibility with other same-author components" section is the full list: each
  interface, its consumers and its vendored copies.
- **Current links:** `navidrome_rating_api` drives Panels UI's star ratings on `navidrome://`
  tracks, which also read the `NAVIDROME_RATING` field. `navidrome_library_api` feeds the
  Panels UI album grid (`album_list`), `library_tree` (its tracks too), `quick_search` (the
  server's search) and `biography` (`artist_info`), and JS Panel's `navidrome` script object.
  `navidrome_lyrics_api` feeds Panels UI's `lyrics_panel` and JS Panel's `navidrome.GetLyricsAsync`.
- **Shared source:** foo_js_panel compiles foo_ui_panels' `src/gfx/canvas.h` and its backends
  (`src/platform/win/gdi_canvas.*`, `src/platform/mac/mac_canvas.*`), `src/mcp/` and the Windows
  preferences page's dark mode (`src/platform/win/dark_mode.*`) from the sibling checkout (`PANELS_UI_SRC`); its CI checks foo_ui_panels out next to it. A change to those
  files is built in both repos in the same round, and foo_ui_panels is pushed first.
- **MCP servers:** foo_ui_panels (skins, port 41760+) and foo_js_panel (panel scripts, port 41750+)
  each serve MCP on 127.0.0.1, off by default, a Bearer token on every request, *View › <component>
  › MCP server* and the Preferences page's MCP tab (token masked behind an eye button, *Copy command*
  per client from `client_setups`: Claude Code, Codex, Gemini CLI, Cursor, VS Code, Claude Desktop).
  The SDK-free core is foo_ui_panels' `src/mcp/` (`pui::mcp`: JSON, HTTP, JSON-RPC,
  listener, PNG, `on_thread`, the file tools with per-component roots, check and after-write hooks),
  tested in foo_ui_panels' `tests/test_mcp.cpp`; each component only adds its tools and lifecycle.
  `scripts/mcp-check.sh` (curl) in each repo drives every tool in a real foobar2000.
- **Hosting:** Panels UI hosts JS Panel like any foreign UI element, by name
  (`$panel(<name>,JS Panel,…)`), and hands it the skin's `panel.<name>.script` through the
  `js_panel_api.h` contract (foo_js_panel's original, vendored byte-identical in foo_ui_panels):
  Windows = the element's `ui_element_config` data (UTF-8 path), macOS = the `instantiate()`
  dictionary key `script`. The wizard's `albums-js` layout needs it.
- **Skin → script:** the same header carries `js_panel_notify_api`, published by JS Panel: Panels
  UI calls `notify(name, info)` for a `JSPANEL:<name>[:<info>]` action and
  `variable_changed(name, value)` from `save_pvars` for each changed skin variable (not the `_`
  ones); JS Panel hands them to every panel as `on_notify_data` / `on_panelsui_variable_changed`.
  `js_panel_notify_api_v2::state_changed(name, value)` (`mini_mode`, `zoom`, `panel.<name>` =
  `x,y,w,h` or empty when hidden; sent after a render that changed them; a receiver ignores names it
  doesn't know, so a new state needs no new interface) becomes `on_panelsui_mini_mode` /
  `on_panelsui_zoom` / `on_panelsui_panel_changed`.
- **Windowless panels:** `js_panel_windowless_api` (same header, published by JS Panel) creates a
  JS Panel with no window of its own for a `panel.<name>.windowless = 1` skin panel. Panels UI
  calls `paint(pargb, w, h, scale)` at the `$panel` call's place in the frame, with the skin drawn
  so far in the caller's buffer, and puts the result back, so later skin drawing lands on top. It
  forwards mouse, wheel, focus and the native key event (`MSG*` / `NSEvent*`, so the VK mapping
  stays JS Panel's) and answers the panel through `js_panel_windowless_host` (invalidate, cursor,
  tooltip, `to_native` for menus). Drag and drop is `js_panel_windowless_v2::drag(kind, x, y,
  keys, effects, native)`: Panels UI's main window is the drop target (Windows: an OLE
  `IDropTarget` passing the `IDataObject*`, which hands drops outside a windowless panel on as
  `WM_DROPFILES`; macOS: the root view also registers `js_panel::drag_type_tracks` and passes the
  `NSDraggingInfo`) and JS Panel inserts the tracks.
- **Script → skin panels:** `panels_ui_api_v2` (queried from the v1 service) names a hosted JS
  Panel's slot from its native view (HWND / NSView), gives panel rects and, for a
  `panel.<name>.transparent = 1` panel, the skin pixels beneath it (`get_backdrop`, PARGB into the
  caller's buffer, so no allocation crosses the DLLs), the skin's colours and fonts for
  `window.GetColour*`/`GetFont*` (`get_colour`/`get_font`, Default UI kind numbers) and
  `eval` (titleformat through the skin's hook, drawing into a throwaway canvas), and
  `get_value`/`set_value` (unsaved values the skin reads with `$getvalue`; fb2k's own `$get` never
  reaches the hook). While Panels UI creates an embedded panel, `panel_name` answers with that
  panel's name, so a script's top-level code already sees `panelsui.PanelName`.
  `panelsui.ShowPanel`/`MovePanel`/… are `PANEL:` actions sent through `run_action`.
- **Changing a contract:** a change to a contract header (GUID, vtable order, sink signatures)
  lands in both repos in the same round, and the vendored copy stays byte-identical to the
  original. A new interface also gets a bullet in foo_navidrome's cross-compatibility list.
- **Runtime check:** test a feature that crosses the boundary with both DLLs installed (Wine,
  macOS VM). Also check that each side still works with the other component missing:
  `ui-test.sh <platform> solo` in either repo moves the other component out of the profile for
  the run (restored after) and runs that repo's smoke steps.

### SDK
- **Source:** `reupen/foobar2000-sdk-unmodified`, tags `SDK-YYYY-MM-DD`. Don't use the
  `marc2k3` or `razielanarki` mirrors: they're stale and missing `helpers-mac/`.
- **Location:** one checkout, shared by all three repos: `../foobar2000/{SDK,helpers,helpers-mac,
  shared,foobar2000_component_client}` + `../pfc`. A bump therefore affects every repo at once. CI
  checks out the tag pinned next to `repository: reupen/foobar2000-sdk-unmodified` (`ref:`).
- **In use: SDK-2026-12-03-v2.** foobar2000 v2.26; C++20 is required (since 2026-09-16).
- **Bump procedure:**
  1. Clone the tag into a scratch dir.
  2. Run `diff -rq` against the sibling SDK folders.
  3. Read foobar2000.org/changelog-sdk.
  4. `git grep` every repo for every symbol the diff touches.
  5. Copy the changed files into the siblings.
  6. Build every leg of every repo and run every test suite.
  7. Update the version in "In use" above (all copies), in each README's development table and in
     the CI `ref:` of every repo (Renovate's PR does the `ref:`).
- **Sync history:**
  - 2026-09-16: C++20 is required. pfc now redirects to `shared.dll` through
    `wrap_pfc_hooks.h`, and the ARM64EC link needed the hooks. `skipTrack.h` was added.
  - 2026-10-01: pfc's ARM64EC `/alternatename` is fixed (`#` names). `now_playing_album_art_notify`
    may now pass null data.
  - 2026-12-03 (v2): pfc's `cpuid.cpp` calls `_xgetbv`, which clang-cl lacks on ARM64EC: stubbed in
    `arm64ec_compat.h` (foo_ui_panels, foo_js_panel). `win32_op.cpp` moved from libPPUI to pfc.
- **Upstream breakage:** a sync can break a build with no change on our side (a renamed
  target, a new required integration step). Diff the live upstream files and read the SDK
  changelog before debugging our code.

### Build, version, release
- **Toolchain:** local Windows builds are done on Linux with clang-cl + lld-link + xwin (splat
  `--arch x86,x86_64,aarch64`), static `/MT` CRT, x64 + x86. Release builds also include ARM64EC:
  foo_ui_panels and foo_js_panel build it with clang-cl, foo_navidrome with MSBuild in CI. macOS ships as a
  universal bundle, and the x86_64 slice must stay (the VM guest is Intel).
- **macOS CI runner:** the release-path mac jobs (foo_js_panel/foo_ui_panels `build-mac` on push +
  `release-mac`, foo_navidrome's `build-mac`) run on the owner's MacBook, labels `[self-hosted, macOS,
  ARM64, mac-local]`: hosted macOS arm64 runners often went unassigned for 15 min and got cancelled.
  PRs stay on `macos-latest`, and fork PR workflows need approval for every external contributor, since
  a PR runs its own workflow and could target the Mac. foo_navidrome's `scripts/mac-runner.sh
  install|status|remove` sets it up: a hidden `ghrunner` user (no admin, so no `sudo` in a job; Xcode via
  `DEVELOPER_DIR`), one runner per repo as a LaunchDaemon. Jobs wipe the persistent workspace first. A
  job waits while the Mac is off or asleep.
- **Version:** `scripts/version.sh` is the same resolver in every repo: env override
  (`PUI_VERSION` / `NAVIDROME_VERSION` / `JSP_VERSION`) → `git describe` against `v*` → `version.txt`
  (`export-subst`). No version is kept by hand. CI checks out with `fetch-depth: 0`. Run
  `git fetch --tags` after each release.
- **Release:** semantic-release with Conventional Commits (`feat` = minor;
  `fix`/`perf`/`refactor` = patch; `chore`/`docs`/`ci`/`style`/`test` = no release). Releases
  are pushed straight to `main` (the owner bypasses the PR rule) and nothing is committed back.
  `notify-n8n` publishes to foobar2000.org. If the head commit is non-releasing, dispatch the
  workflow by hand.
- **Changelog = release notes:** `CHANGELOG.md` is kept by hand: the release commit adds
  `## [X.Y.Z](compare link) (date)` with `### Highlights`/`Added`/`Fixed`/`Changed`, written for
  users. `scripts/release-notes.sh X.Y.Z` (same file in every repo) prints that section with
  wrapped lines joined; it is the GitHub release body (`generateNotesCmd`) and therefore what
  foobar2000.org gets. `verifyReleaseCmd` runs it first, so a release whose version has no
  section fails before tagging: predict the next version from the commits and write it.
- **Release asset:** one `<component>_<version>.fb2k-component` per release, labelled
  `<component> <version> (macOS + Windows x86/x64/ARM64)`. Every place that uploads it
  (`.releaserc.json`, any `gh release upload --clobber` re-upload) uses that same label.
- **Commits:** author Santiago Rodriguez only, no AI trailers. Push only at the end of an
  iteration.
- **Renovate:** each repo's `renovate.json` extends foo_navidrome's `renovate/shared.json` (Mend
  Renovate GitHub app, weekly, `chore(deps)` commits so a merge never releases, no Dependency
  Dashboard issue). PRs: the SDK tag, GitHub Actions, runner images, semantic-release, LLVM, xwin,
  and the vendored `third_party/` libraries (QuickJS-ng, miniz, bzip2, Columns UI SDK), whose PR,
  labelled `vendored`, only bumps the recorded version: the new upstream files are committed onto
  that branch by hand. Not tracked: WTL (SourceForge), lodash 3 and smp_docs (frozen on purpose).
- **CI path filters:** files that aren't part of the component don't trigger CI builds:
  `**.md`, issue forms, `LICENSE`, `.gitignore`, and local-only dev/test scripts and tools. The
  `paths-ignore` lists live in foo_ui_panels' and foo_js_panel's `build.yml` (push + PR; a new
  PR push cancels the superseded run) and in foo_navidrome's `release.yml` (push). A new
  local-only script or tool is added to that list in the same change. Anything CI builds, tests or packages with stays off
  it. A release-worthy commit that only touches ignored paths doesn't release; dispatch the
  workflow by hand.

### Code style and working rules
- **Cross-platform:** every feature or fix lands on Windows and macOS. Logic goes in shared,
  SDK-free code covered by unit tests; only the wiring is per-platform.
- **No code comments:** none in `src/`, `tests/`, `scripts/`, `tools/`, the `Makefile` or the
  workflows. The *why* goes in CLAUDE.md or the commit message.
- **README:** every user-visible change updates the README in the same change.
- **Make targets:** a command run more than once, or with easy-to-forget flags, becomes a
  `make` target.

### Logging and diagnostics
- **Log file:** `<profile>/<component>.log` (`foo_ui_panels.log`, `foo_navidrome.log`,
  `foo_js_panel.log`). Shape:
  - WARN+ by default; INFO when the component's verbose toggle is on.
  - Rotates to `.1` past 2 MB.
  - Each session opens with an always-written NOTE banner (component, foobar2000, OS, arch,
    Wine versions).
  - Lines from before the log path is known are buffered.
- **Copy Diagnostics:** an in-memory ring of recent lines feeds the Copy Diagnostics report in
  Preferences (JS Panel: *View › JS Panel*), on both platforms. The text is pasted into public issues, so it is always
  redacted: home → `~`, user name, server host, auth/URLs (`scrubAuth`). Issue forms live in
  `.github/ISSUE_TEMPLATE/`.
- **Keep the logging matched:** a new logging or diagnostics feature (level, field, redaction,
  rotation) is mirrored in the other repos unless there's a stated reason not to.

### Test environments
- **Wine:** `~/.foobar2000` (fb2k v2.26 x64), with the components in
  `profile/user-components-x64/<name>/`. Each repo's `win-build`/`deploy` installs its own DLL,
  and the others stay as last installed. `tools/wclick.c` (originally from foo_ui_panels) posts
  clicks and keys without touching the host pointer.
- **macOS VM:** `../macos-devbox` (`mvm`, dockur/macos, Intel guest). **Windows 11 VM:**
  `../windows-devbox` (`wvm`, dockur/windows), for Dark Mode, DPI and native theming that Wine
  fakes. Never `docker prune`/`rm`/`rmi`.
- **macOS VM on a Mac (terminal-mac):** foo_navidrome's `scripts/terminal-mac.sh` over
  github.com/govijr/terminal-mac (VM `default`, latest macOS, user `dev`). Files, config and
  logs go over ssh (Remote Login on in the guest, key put there by `provision`); screenshots
  and input go through terminal-mac's guest helper, in screen points. It has `mvm`'s commands, so
  on a Mac `MVM` and `ui-test.sh mac` (foo_ui_panels, foo_navidrome) and foo_js_panel's
  `ui-test.sh mac-vm` use it, and this Mac's own foobar2000 and desktop stay untouched.
  `provision` also makes Panels UI the UI module and puts two silent tracks in the default
  playlist; `seed` copies foo_navidrome's settings. Its drag is one atomic action, too quick for
  an `NSDraggingSession`. "No guest display is available" = the guest's display slept, which
  also locks the session: `provision` sets `pmset displaysleep 0 sleep 0` so it doesn't, and a
  locked session is unlocked by hand from `terminal-mac open`/`view`. Its menu bar ignores a
  click right after foobar2000 launches, so the mac drivers wait for `lsappinfo front` and retry.
- **Windows 11 ARM VM (Apple Silicon Mac):** foo_navidrome's `scripts/win11-arm.sh` (QEMU +
  HVF, launchd jobs). Every repo drives it with the same `make win11-arm*` targets; foo_ui_panels
  and foo_js_panel point at `../foo_navidrome/scripts/win11-arm.sh` (`WIN11_ARM=`). `deploy <dll>` installs into
  `user-components-arm64ec/<dll name>`, `push` copies a folder in, `COMPONENT=` picks the log
  `fb2k log` reads, `make win11-arm-test` runs each repo's unit tests in the guest. Windows
  ignores the QEMU tablet, so `click [X Y]` and `tap 'X,Y;wait,MS;key,VK'` click from inside
  the desktop session (scheduled task + `SetCursorPos`/`mouse_event`); `tap` runs a whole
  sequence in one go so a popup menu stays open for the next click.
- **All three Windows builds run in that one VM:** ARM64EC natively, x64 in the same ARM
  foobar2000 (an ARM64EC process loads x64 DLLs), x86 in a portable 32-bit foobar2000 at
  `C:\fb2k-x86` (`FB2K_ARCH=x86`, foo_ui_panels and foo_js_panel: `ARCH=x86`; `provision` installs it once and
  seeds its profile from the ARM one). `fb2k stop` closes whichever build is running.
- **UI tests:** every repo drives the real foobar2000 with one script,
  `scripts/ui-test.sh <platform> <scenario>` (foo_ui_panels and foo_navidrome: `wine|win11|mac`;
  foo_js_panel so far: `mac` = this Mac's foobar2000, `mac-vm`, `win11-arm`): each scenario is written once over a small
  per-platform driver and asserts on the component log, the process and crash reports.
  `ui-test.sh compare <scenario> [platforms]` prints a step matrix that marks where platforms
  differ (`PARALLEL=1` runs them at once; one test agent per platform works the same way).
  Run Windows changes on Wine *and* the Win11 VM: Wine is an emulation and real Windows
  differs (dark-mode theming, popups, focus). Check the screenshots, not only the log.

### Troubleshooting
- **DLL fails to load** ("No access to memory location"; fb2k falls back to the Default UI):
  usually a foobar2000 object created at static init. Create it lazily.
- **Is the DLL loaded under Wine?** `grep -i foo_ /proc/$(pgrep -f 'foobar2000[.]exe')/maps`.
  Check the component log for a new session banner.
- **`pkill -f`/`pgrep -f`:** a pattern that also appears in your own command line kills your
  shell. Use `'foobar2000[.]exe'`.
- **No debugger:** logging is the diagnostic channel. Add log lines at decision points instead
  of guessing.
- **Build breaks right after an SDK sync:** see SDK › "Upstream breakage" before touching our
  code.

## Key decisions
- Target service (Windows): full UI replacement via `user_interface` (`foobar2000/SDK/ui.h`, v1–v4),
  `FB2K_MAKE_SERVICE_INTERFACE_ENTRYPOINT`. Same slot as foo_ui_classic / Columns UI.
- Build (Windows): **cross-compile on Linux** (clang-cl + lld-link + xwin Windows SDK/CRT). No MSVC.
- Build (macOS): CMake `APPLE` branch, same SDK/pfc/shared source sets as the SDK's .xcodeproj
  targets. Native on a Mac/CI, or cross on Linux (clang + ld64.lld, `cmake/clang-macos.cmake`,
  MacOSX.sdk from an Xcode .xip via `scripts/extract-macos-sdk.py`).
- Reference skin / format spec source: **fooAvA 1.05** (dawxxx666). Its config XML = the
  Panels-UI format to reverse-engineer. Full fooAvA also needs `foo_chronflow` (dead, not replicated).
- **Skin-agnostic engine**: no skin's file names, pvar names, art paths or layout numbers in
  `src/` — those go in the skin's `foo_ui_panels.ini` (`SkinConfig`, keys documented in README
  "Skin configuration"), with neutral defaults. fooAvA's ini is written by its importer
  (`fooava_import.cpp`): importers are converters, so their skin-specific fixes stay there and the
  engine still knows no skin.
  Main script: Preferences override → ini `script` → the only top-level `*.txt`.
- Architecture: Panels UI is a scripted absolute-positioning canvas (`SkinEngine`), not a
  splitter tree. Hosted panels live in one name-keyed registry (`SkinEngine::Slot`).
- Transparent panels show what's beneath them from engine-kept frames, never by reading
  screen/sibling pixels: `snapshot_canvas`/`draw_canvas_snapshot` (master canvas) and
  `store_panel_frame`/`backdrop_for` (a panel's last frame, e.g. spectrum over the cover; Track
  Display and Album Art store theirs, and storing one repaints the transparent JS Panels over it).
- Hosted JS Panels see the skin through `panels_ui_api_v2` (Shared conventions › Script → skin
  panels). Gotchas: fb2k's own `$get`/`$puts` never reach our hook, so values a script publishes
  are read with `$getvalue`; every hook function counts as true in `$if` (the hook sets `found`
  whenever it knows the function), so templates compare with `$strcmp`; Win32 keeps the
  first-created sibling on top (macOS the last added), so a transparent embedded panel is raised on
  its first placement; `PANEL:` overrides and published values are dropped on skin reload.
- **Columns UI import:** `fcl_import.cpp` (SDK-free; `SKIN:IMPORT_FCL[:path]`, *View › Panels UI ›
  Import Columns UI layout…*, `skin_lint --import-fcl`, `make fcl-skin`). `.fcl` format from Columns
  UI's `fcl.cpp`/`splitter_*.cpp`: header GUID, panel list, datasets; the layout dataset's presets;
  flat splitters' items + per-item extra size/DPI; tab stacks. Panel Stack Splitter is closed, its
  blob was read from Eole's and CaTRoX's: 7 u32 ([1] 1 = vertical, [4] background), script, 24
  bytes, LOGFONT (92), u32, child count, then per child GUID, name, 72 bytes, x/y/w/h expression
  strings, 16 bytes, config blob. In the 72 bytes: +4 nonzero = a share (else a fixed size), +8
  nonzero = forced layout (placed by expressions/script), +16..32 the last RECT, +64 a double: px
  when fixed, the weight when a share. Non-forced children are split along the stack in order
  (`Converter::split`: fixed sizes first, the rest by weight, runtime `vis.*` respected; their
  expressions are ignored, as PSS does: Eole's `Title` says 50 px, PSS gave it 715 × 15/115 = 93).
  A child is visible unless forced with +4 = 0. Output is one `main.txt`: every box is
  `$puts(<id>.x/y/w/h)` from its parent's, PSS globals are `ps.*`, `$showpanel_c`/`$movepanel_c`
  (and `$showpanel`/`$movepanel` by child index) set `vis.*`/`mv.*` before the
  children are placed (names compared lowercased: Eole writes `shpeck` for `Shpeck`),
  `%ps_user_profile_path%` → `%pui_profile_folder%` (`%foobar_path%` is a `~` display path on
  macOS), a `pss.refresh` pvar toggle re-runs the layout for `RefreshPSS()`. SMP panels become JS
  Panels with their properties seeded into the script. SMP 1.6 panels are version 2 + a
  length-prefixed JSON (`scriptType` 1 script, 3 file by `locationType`, 4/5 package id →
  `include(utils.GetPackagePath(id) + 'main.js')`); WSH Panel Mod panels (GUID `75a7b642-…`, config
  versions 0x73–0x7b: the enum after `VERSION_0x79` counts on, so "0x80"/"0x81" are 0x7a/0x7b; props are
  key + VARTYPE + value) become JS Panels when their engine is JScript; its `panelId` is seeded as `window.Name` (the box
  keeps the PSS name, which the stack's script refers to), and a theme root's
  `packages/**/package.json` folders go to `<profile>/foo_spider_monkey_panel/packages/<id>` and its
  `fonts/*.ttf|otf|ttc` to `<profile>/foo_js_panel/fonts` (JS Panel registers them per process). An `.fcl` under an unzipped theme
  (`fcl_theme_root`: an ancestor with `themes/`) gets `themes/` copied over the profile's and
  `wsh-data/` without overwriting.
- **Windowless JS Panels:** `ScriptRuntime::f_panel` calls `ScriptEnv::panel_placed` after
  flushing text, so `SkinEngine::paint_windowless` draws the panel at its place in the frame
  (snapshot under its rect → `paint` → `draw_image`). Every invalidate re-renders the whole skin.
  Input reaches it before the skin's own handling, except over a skin button; the Windows main
  window has `CS_DBLCLKS`, and `WM_LBUTTONDBLCLK` takes the skin's press path, as a second
  `WM_LBUTTONDOWN` did before. An old JS Panel without the service gets a window instead.
- **MCP server:** `src/core/mcp_server.cpp` over the shared `src/mcp/` (see Shared conventions › MCP servers):
  `get_skin` (from `SkinEngine::describe` + `panel_rect`), `screenshot_window` (`MainWindow::capture` →
  `image_pixels` → `mcp::png`), `click` (`press` + `handle_click` + `release_press`, as the hosts do),
  `run_action` (deferred with `inMainThread`, like `panels_ui_api::run_action`), pvars, `eval_text`,
  `lint_skin`, `set_active_skin`, `get_script_reference` (`script_functions_markdown()` + README sections,
  the README embedded by `cmake/embed_text.cmake` as `readme_text()`), and the shared file tools rooted
  at the active skin, the skins root and `<profile>/themes`: a write reloads the skin and answers with
  its script problems (a `.js` write is left to JS Panel's hot reload); the first original goes to
  `<profile>/foo_ui_panels-backups`. Settings `cfg_var.5A1E93C7-…` (on) / `cfg_var.C83B2D15-…` (token),
  menu *View › Panels UI › MCP server* (`main_menu.cpp`). `ui-test.sh <wine|mac> mcp` runs
  `scripts/mcp-check.sh` on `tests/skins/mcp`; on the Windows 11 ARM VM the same script runs through an
  ssh tunnel to the guest's port (the Host check ignores the port).
- **Actions from scripts:** `panels_ui_api::run_action` defers `SKIN:`/`WIZARD:`/`MENU` actions with
  `fb2k::inMainThread`: they rebuild the skin, which would destroy the JS Panel still running the
  call (QuickJS use-after-free, seen as a crash on Windows).
- Cross-component integration (e.g. `foo_navidrome`, same author): when a track needs something
  only another of our own fb2k components can do correctly (e.g. rating a `navidrome://` track —
  a normal file-tag write fails, no real file backs it), that component exposes a small
  `service_base` interface; we vendor a GUID-matched copy of just the contract header
  (`src/core/navidrome_rating_api.h`) and find it via `service_enum_t` at runtime — no build coupling,
  no-op if the other component isn't installed. See `skin_actions.cpp`'s `set_rating()`. Pattern +
  full consumer list documented in `foo_navidrome`'s own CLAUDE.md ("Cross-compatibility with
  other same-author components") — add a symmetric note there for any new interface.

## Repo conventions
- Remote: `origin` → github.com/santiagorod92/foo_ui_panels (private). Branch `main`.
- **Commits: author Santiago Rodriguez <santiagom9992@gmail.com> ONLY — no Co-Authored-By trailer.**
- **Don't push per-step.** Iterate locally; push only at end of an iteration round or on request.
- **No code comments**: `src/`, `tests/` (not `tests/golden`, `tests/skins` data), `scripts/`,
  `tools/`, `cmake/`, `CMakeLists.txt`, `build.sh`, the `Makefile` and `.github/workflows` +
  `.github/actions` carry no comments (stripped 2026-10-10, same rule as foo_navidrome) — don't add
  any when writing or changing code: no `//`, `/* */`, `#`, `<!-- -->`, doc blocks or trailing
  notes, including inside code embedded in heredocs/strings (generated headers, `bash -c`
  bodies). A non-obvious *why* goes in this CLAUDE.md (gotchas) or the commit message; script
  help goes in its `usage()` heredoc. String-literal data (skin scripts in raw strings such as
  `skin_templates.cpp`/`builtin_skin.cpp`, the ini text in `fooava_import.cpp`) and the
  markdown inside `.github/ISSUE_TEMPLATE/` form values aren't comments — leave them.
- **Every new feature/fix that changes user-visible behaviour updates `README.md` in the same
  change** (*What's implemented*, *Roadmap*, *Installation*, *Works with foo_navidrome*… as
  relevant) — the README is the public doc and must stay in sync with the code.
- **This file is for stable rules/decisions only** — don't append per-iteration debugging
  narrative, root-cause essays, or session logs here. That goes in commit messages; durable
  non-obvious gotchas can get one terse bullet under the relevant section below, not a paragraph.
- Never commit: `.xwin-cache/` (MS binaries), `skins/` (legacy Panels UI DLLs + fooAvA art,
  CC BY-NC-SA by dawxxx666 — never published, not even in releases), `build/`,
  `*.fb2k-component`. All gitignored — keep local.
- Repo is public: the release ships ONLY our binaries (DLL + mac bundle); fooAvA is credited + linked (its
  DeviantArt page) in README, never redistributed.

## Code map
- `src/fb2k.h` — the SDK include for platform-free code (pulls `win_sdk.h` only on Windows).
- `src/gfx/canvas.h` — `gfx::Canvas` (shapes, UTF-8 text, glyph coverage for glow, images,
  snapshots) + `gfx::Image` + platform image decoding. Text flags mirror DrawText's.
- `src/ui/view.h` — `ui::View` (panel logic: paint/input/timers), `ui::ViewHost` (platform child
  window), `ui::MainWindow` (what scripts do to the window), text field, menus, track context
  menu, colour picker, editor window, embedded foreign UI element. Key/mod codes: `src/ui/keys.h`
  (SDK-free). `src/ui/host_input.h` = what every platform host does with a view (start, paint +
  focus ring, press takes focus, key → view → Tab) — both hosts call it, don't re-implement.
- `src/core/script_runtime.{h,cpp}` — the `$functions` (SDK-free): ONE table (`script_functions()`)
  drives dispatch, skin diagnostics and the generated `docs/SCRIPT_FUNCTIONS.md` (`make docs`; a
  test fails if stale). Needs from fb2k/platform go through `ScriptEnv`; engine state is
  `ScriptState`. New function = table row + `f_<name>` + test (`tests/recording_canvas.h`).
  fb2k evaluates a hook function's params before calling it, so a sized `$imageabs2` used as a
  `$button`/`$button2` state image would draw at 0,0: every skin-script compile goes through
  `defer_button_images()` (script_util), which quotes those into literal button-state text.
- `src/core/skin_engine.{h,cpp}` — `SkinEngine`: panel registry/dispatch, mini mode, theme/assets,
  shared frames. Split by concern: `skin_hook.cpp` (titleformat hook = `ScriptEnv` impl, render,
  draw_script, diagnostics), `skin_actions.cpp` (button actions, clicks, rating, tray),
  `skin_files.cpp` (load, hot reload, panel scripts, pvar storage). Read the header first.
- `src/core/skin_lint.{h,cpp}` + `tools/skin_lint.cpp` — offline skin check (`make skin-lint
  LINT_DIR=<skin>`), SDK-free.
- `src/core/image_cache.{h,cpp}` — image cache, wildcard cover paths, album-art pipeline.
- `src/core/skin_config.{h,cpp}` — per-skin `foo_ui_panels.ini` + main-script resolution.
- `src/core/skin_paths.{h,cpp}` — skin folder settings/resolution (`component_dir()` is platform);
  also the persisted main-script override (keeps `skin_config.cpp` SDK-free).
- SDK-free, unit-tested (`tests/`, `make test`): `script_util` (script/ini parsing, `$eval`,
  menu-action matching), `lyrics_parse` (LRC, lrclib JSON), `playlist_ops.h`, `meter_math.h`,
  `skin_config`, `ui_logic` (zoom steps/mapping, mini-mode plan, skin-command parsing, album search/sort),
  `list_logic` (native panels' geometry/scroll/keyboard nav: `GroupedRows`, `TreeRows`, `GridLayout`,
  `CoverFlow` — panels keep only fb2k + drawing calls), `prefs_model` (+ `prefs_text` wording,
  picker lists), `builtin_skin`, `skin_templates` (layout wizard + its built-in layouts), `script_runtime` (+ `pvars.h`), `skin_lint`. Panel type → kind is `panel_kind()` (script_util).
  `make test` compiles them WITHOUT the SDK include path — never `#include "../fb2k.h"` there;
  new pure logic goes in one of these (or a new SDK-free file added to `SRC` in
  `scripts/run-unit-tests.sh`, the one list every mode builds) with a test. The Windows modes
  (`make win-test`, `make win11-arm-test`) are the only ones that compile `fs_util.h`'s `_WIN32`
  paths; tests that read repo files (`tests/golden`, `docs/`, `res/wizard`) use repo-relative
  paths, so the guest run copies those folders next to the exe, and a test comparing a path
  built by the code expects `kPathSep`, not `/` (it failed only on Windows until 2026-10-18).
- Golden render tests (`tests/test_render_golden.cpp`): scripts run via `tests/mini_titleformat.h`
  (test-only titleformat subset) and every canvas op compared with `tests/golden/*.txt`;
  `UPDATE_GOLDEN=1 make test` regenerates. `tests/skins/synthetic` must call every script function
  (a test checks) and lint clean (CI). It's ours — `.gitignore` re-includes it past `skins/`.
- Logging/diagnostics: `src/core/log.{h,cpp}` (SDK-free, tested) — `pui::log::info/warn/error/note`
  to `foo_ui_panels.log` in the profile (INFO only with *Verbose logging*, 2 MB rotation to `.1`,
  session banner, 400-line ring kept for diagnostics even when not written); `log::console(level,…)`
  also prints "Panels UI: …" to the fb2k console — use it instead of `console::print`.
  `log::guarded(tag, what, fn)` logs exceptions. Lines written before `configure()` are kept
  pending, INFO ones too, and filtered by the verbose setting when the file opens: the UI module
  creates its window before `start_logging()`, and dropping INFO there lost `main window created`
  on every session. `src/core/diagnostics.{h,cpp}` (SDK-free, tested)
  builds the Copy Diagnostics report (home dir → `~`, user name → `<user>`);
  `diagnostics_collect.cpp` fills it (`SkinEngine::describe`, installed components) and starts the
  log (`start_logging()`, from `initquit` and the first `load_skin`, whichever runs first — the UI
  module initialises before `initquit`). Prefs › Diagnostics tab on both platforms; platform bits
  are `ui::copy_to_clipboard/os_version/wine_version/home_dir`. Issue forms in `.github/ISSUE_TEMPLATE/`.
- `src/core/ui_settings.{h,cpp}` — zoom setting + always-on-top (the core's standard config
  object, applied via `config_object_notify`); `main_menu.cpp` — View › Panels UI commands.
- Zoom: engine/views always work in skin units. Windows hosts convert with `pui::win::zoom()`
  (`platform/win/zoom.h`) and `GdiCanvas` scales via a GDI world transform (GDI+ drawn with an
  identity DC transform + its own scale — Wine's GDI+ inherits the DC transform); macOS scales
  the root view's bounds (`set_root_zoom`).
- `src/core/component.cpp` — `DECLARE_COMPONENT_VERSION`; welcome screen script in `builtin_skin.cpp`.
- `src/core/builtin_images.h` — images built into the component: `res/**/*.png`, embedded at configure
  time (`cmake/embed_images.cmake`), drawn as `builtin:<path>` (the wizard's `res/wizard/<id>.png`,
  regenerated by `scripts/wizard-previews.sh` — demo library, never real music/art).
- `src/core/button.h`, `fs_util.h` (UTF-8 paths/files), vendored `navidrome_*_api.h` (GUIDs
  are C++17 `inline` variables — `FOOGUIDDECL` is Windows-only `selectany`) and `js_panel_api.h`
  (JS Panel's element GUID + how a host hands it a script; byte-identical to foo_js_panel's).
  `SkinEngine::panel_script()` reads `panel.<name>.script` and the embed passes it on
  (`create_embedded_ui_element(…, script)`).
- `src/mcp/` — the MCP core shared with foo_js_panel (`json`, `mcp`, `mcp_files`; SDK-free, `tests/test_mcp.cpp`);
  `src/core/mcp_server.{h,cpp}` — Panels UI's tools and lifecycle.
- `src/core/navidrome_link.h` — `navidrome_library()` / `navidrome_library_as<v3|v4>()` (configured
  only); `src/core/http_get.{h,cpp}` — foobar2000's HTTP client GET (lyrics, biography photos).
- `src/core/panels_ui_api.h` + `panels_ui_service.cpp` — `panels_ui::panels_ui_api` (GUID
  `2f6a91c4-…`), Panels UI's own contract, published as a service: `is_active`, `get_variable` /
  `set_variable` (pvars, through `SkinEngine::live()`; set saves and repaints) and `run_action`
  (a button action string). JS Panel vendors it byte-identical as its `panelsui` object.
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
- Engine extras: script problems + "!" marker (`script_problems`, `draw_problem_marker`), per-panel
  view state in `_view.*` pvars (`view_state`, saved at shutdown), Tab traversal
  (`focus_next_panel`, `ViewOptions::on_tab`, hosts draw `draw_focus_ring`), welcome screen =
  `builtin_test_skin()` + actions `SKIN:CHOOSE_FOLDER`/`PREFERENCES`/`WIZARD:OPEN`; layout wizard =
  `layout_wizard_script(js_panel_installed())` (engine `m_wizard` mode, `SKIN:TEMPLATE:<id>` writes the layout to
  `layout_skins_dir()`), shown once on first run (`first_run_setup`). A template with
  `needs_js_panel` (`albums-js`, `playlist-js`, `cover-js`, `library-js`) is only listed when foo_js_panel is
  installed; its `files` (the JS, raw strings `R"JSNOW(`/`JSPAL`/`JSLIB`/`JSNDA`/`JSCOV` that foo_js_panel's
  tests extract and run) are written next to `main.txt`. Past 6 layouts the wizard uses 4 columns;
  cards fit both the width and the height, and below 180 px they drop the summary (still the
  tooltip). Names/summaries must fit the narrowest card (a test models their width per language).
  Don't use `$puts`/`$get` for that geometry: `$button2` state images are evaluated later, without
  the script's variables, so the card backgrounds vanished.
  Their previews are composites (see foo_js_panel's `tools/render_script.mm`), not
  `wizard-previews.sh` captures; `cover-js.png` is a macOS VM capture of the layout playing a
  generated demo album (WAVs with RIFF INFO tags and a drawn `cover.png`, no real music or art).
- `src/platform/win/` — `main.cpp` (`user_interface`, main window = `ui::MainWindow`, menus,
  keyboard, `$settray` icon via `tray.h`), `win_view.cpp` (`WinViewHost` child HWNDs + every `ui::` service),
  `gdi_canvas.{h,cpp}` (GDI + GDI+), `panel_host` (hosts a DUI `ui_element` by name),
  `preferences.cpp` (Preferences page view, plain Win32 — no ATL/WTL in our toolchain; Dark Mode
  via `dark_mode.{h,cpp}`, since the SDK's hooks need ATL or real dialogs).
- `src/platform/mac/` — `mac_main.mm` (`ui_element_mac` "Panels UI", root canvas =
  `ui::MainWindow`; skins in `~/Library/foobar2000-v2/foo_ui_panels`), `mac_view.mm` (flipped
  NSView hosts + every `ui::` service), `mac_canvas.{h,mm}` (CoreGraphics/CoreText/ImageIO,
  1 canvas unit = 1 pt at backingScaleFactor px, dpi 96), `mac_preferences.mm` (same
  tabs as Windows, applies on every change).
- Preferences logic: `src/core/prefs_model.{h,cpp}` (SDK-free, tested) — both pages are views
  over `PrefsModel`; storage + going live is `PrefsBackend` (`prefs_store.cpp`). A new setting
  goes in the model first. `ui::MainWindow::capture()` (window + panels) feeds the skin preview
  cache (`SkinEngine::save_preview`).
- `GdipImage` never deletes its `Gdiplus::Bitmap` after `platform_images_shutdown()` (it leaks it at
  exit instead): a cover still held by a worker (an aborted Navidrome album load) used to be freed
  after `GdiplusShutdown` and crash foobar2000 on close (found 2026-10-27, ARM64EC).
- Sorting names (playlist header, album browser, library tree) goes through `ui::collation_ranks`
  (Win `CompareStringEx` with the user locale, linguistic ignore-case + digits as numbers; Mac
  `localizedStandardCompare:`): one native compare pass over the unique keys, then SDK-free code
  sorts by rank (`sort_order`). Keys the platform calls equal share a rank (`AC/DC` = `ac/dc`), so
  the album browser's grouping breaks rank ties by bytes. macOS orders by the list sort order,
  which follows the primary language (`AppleLanguages`), not the region: a zh_CN region with an
  English UI still sorts Han by code point. foo_navidrome's browser does the same
  (`systemCollationRanks`).
- Text drawing on Windows: **always wide APIs** (GdiCanvas converts UTF-8). `DrawTextA`
  mojibakes non-ASCII foobar strings (titleformat output, tags).
- `.pui` import: `src/core/pui_import.cpp` (SDK-free; `SKIN:IMPORT_PUI[:path]`, *View › Panels UI ›
  Import Panels UI configuration (.pui)…*, `skin_lint --import-pui`, `make pui-skin`, `PUI_SKIN=<file.pui>
  make test`). Format (Panels UI 0.13): u32 version (3; 4 = fooAvA, one more u32 at +4), header to 48
  (52), u32 pvar count + (len, name, len, value), length-prefixed globals, then the root panel's
  blob: LOGFONT etc., the length-prefixed main script, then child records `GUID(16) + len name + u32
  size + config`, nested in their parent's config. The parser keeps names some `$panel(name,` uses
  and takes the longest length-prefixed text before the next record as that panel's script. Its
  `pui_text` helpers are the ones fooAvA's import uses (moved, output unchanged); the generic path
  calls `preprocess(text, false)`: fooAvA's tail cut (≤ 8 chars after the last `)`) drops real text
  like `%title%` once the text is read exactly. A sample (*basic*) is in the Wayback Machine:
  `panels.fooblog2000.com/foo_ui_panels.zip` (2007), never committed.
- fooAvA import: `src/core/fooava_import.cpp` (SDK-free; `SKIN:IMPORT_FOOAVA[:path]`, *View › Panels
  UI › Import fooAvA installer…*, `skin_lint --import-fooava`, `make fooava-skin`; ported 2026-11-16
  from the old `tools/*fooava*.py`, output byte-identical). The ClickTeam SFX: signature
  `77 77 67 54 29 48`, then blocks (u16 id, u32 size): `0x143A` file list (v30 nodes: offset +6,
  unpacked size +18, path +68), `0x7F7F` file data; each entry is method byte + stored / raw deflate
  (`78` header skipped) / bzip2 (`BZh`) — the main `.pui` and six wallpapers are bzip2, so both
  `third_party/miniz` (tinfl) and `third_party/bzip2` (built as C, `BZ_NO_STDIO`; tests and
  `skin_lint` compile them as separate objects) are needed. The config (s8.bin) → `main.txt` +
  `panels/*.txt`, with the paren-balancing/pvar-seeding fb2k titleformat needs to execute. Offset-based
  image mapping is exact; don't reintroduce the old size-collision heuristic (it mismapped same-size
  PNGs). `FOOAVA_INSTALLER=<exe> make test` also checks the real installer (counts, sizes). Per-panel
  records are cut only at names some `$panel(name,` uses: stray
  length-prefixed bytes inside a script (e.g. `\x02\0\0\0ts`) otherwise split it (lost `ChronTIM`).
  Left-column **L** view: the extractor swaps the full-column `Lyric Show` for `Display` and puts a
  `LyricsCD` Lyric Show in the case's cover rect (`lyrics_in_cd_case`, `$get(lyrcd)`).
  Settings popup (`tidy_settings_popup`): its background + frame block is moved first (drawn late
  it covers the options) and CHOOSE FONT is left-aligned (right-aligned at -45 it's cut off).
- `scripts/ui-test.sh <wine|win11|mac> <scenario>` — one UI test driver for every platform
  (see Shared conventions › Test environments): `smoke` turns verbose logging on
  (`cfg_var.2F6C9A41-…` in configInts), deploys, relaunches and asserts the session banner,
  `loading skin`, `main window created` (logged on both platforms), playback (`playback  new track`, INFO from the skin engine's play callback), no crash/ERROR,
  screenshot; `solo` moves foo_navidrome out of the profile (`<profile>/.solo-off-foo_navidrome`,
  restored on exit through the `on_exit` stack) and runs the smoke steps plus `navidrome=no` in
  the session banner (`session_summary()` reports whether foo_navidrome is installed;
  `SIBLING=foo_js_panel` expects `js_panel=no`); `bridge` copies `tests/skins/bridge` into the
  profile's `foo_ui_panels-skins`, makes it the active skin with both verbose settings on (each
  config row put back by `keep_cfg`) and waits for its `js/probe.js` to log `bridge: result ok`
  in `foo_js_panel.log`; `compare` prints a step matrix across platforms. Wine helpers kept: `click`
  (`tools/wclick.c`), `shot`, `pvars`, `restart`. Make: `ui`, `ui-smoke`, `ui-bridge`, `ui-compare`,
  `win11-smoke`, `mac-vm-smoke`, `mac-vm-bridge`. Win11 reads the guest log by pulling it over scp.

## Build (Arch Linux cross-compile)
- Prereqs: `clang-cl`, `lld-link`, `cmake`, `ninja`; `cargo install xwin && xwin --accept-license --arch x86,x86_64,aarch64 splat --output ~/.xwin`.
- Build: `./build.sh` (or `make build`) → `build/foo_ui_panels.dll` (PE32+ x64, exports `foobar2000_get_interface`).
  `WIN_ARCH=arm64ec ./build.sh` (`make build-arm64ec`) → `build-arm64ec/` (Windows on ARM, native).
  `WIN_ARCH=x86` (`make build-x86`) → `build-x86/` (32-bit fb2k v2, links `shared-Win32.lib`).
  xwin must be splatted `--arch x86,x86_64,aarch64` (an arch missing locally can be splatted alone into a
  scratch dir and its `crt/lib/<arch>`, `sdk/lib/{um,ucrt}/<arch>` copied in). Runtime for every arch: the
  Windows 11 ARM VM (`make win11-arm-deploy ARCH=arm64ec|x64|x86`). x86 runs in a portable 32-bit fb2k,
  components in `profile/user-components/` (no `-x64`).
- macOS: `./scripts/mac-build.sh` (`make mac-build`) → `build-mac/foo_ui_panels.component`
  (universal; per-arch trees in `build-mac/<arch>`). `make check-portable` = core/panels compile
  with the host clang, no Windows headers.
- `make deploy` / `make run` — see Deploy/test below.
- Toolchain file: `cmake/clang-cl-win64.cmake`.
- SDK lives OUTSIDE the repo, as siblings of the checkout (same layout as foo_navidrome, which
  shares it): `../foobar2000/{SDK,foobar2000_component_client,shared}` + `../pfc`. `SDK_ROOT`
  (CMake cache var / build.sh env) overrides; build.sh fetches it if missing. Include SDK headers
  as `<foobar2000/SDK/...>` — never a relative `../sdk/...` path.
- SDK source: `reupen/foobar2000-sdk-unmodified` (not `razielanarki/foobar2000-sdk` — stale
  mirror). Version in use + bump procedure: Shared conventions › SDK. The 2026-09-16 sync bumped `pfc-lite.h` to require C++20 —
  `CMakeLists.txt`'s `CMAKE_CXX_STANDARD` must stay at 20.
- Version: `scripts/version.sh` → `<build>/generated/version_generated.h` (`PUI_VERSION`, a
  CMake target run every build, header rewritten only on change) → `component.cpp`'s
  `DECLARE_COMPONENT_VERSION`, i.e. what *Preferences › Components* shows. Order: `$PUI_VERSION`
  (release jobs: `release-build.sh`, `release-mac` — the tag doesn't exist yet while
  semantic-release builds) → `git describe` (`1.6.0` on a clean tag, `1.6.0-dev.2+ef96f46[.dirty]`
  after it) → `version.txt`, only without `.git`: in the repo it's a `$Format:%(describe…)$`
  placeholder `git archive` expands (`.gitattributes` `export-subst`). No version number is kept
  by hand; releases are the `v*` tags (`git fetch --tags` after one, or builds describe against
  the previous). The mac Info.plist takes plain x.y.z (`--base`, fixed at configure). Same
  resolver as foo_navidrome's `scripts/version.sh` (there: `NAVIDROME_VERSION`/`COMPONENT_VERSION`).
  `build.yml` checks out with `fetch-depth: 0` so CI builds see the tags.

## CI / release
- `.github/workflows/build.yml` — build check on push/PR (`paths-ignore`: Shared conventions › CI
  path filters), parallel jobs: `build` matrix (x64 / arm64ec / x86, one `build.sh` each, ccache
  per arch via `setup-build`'s `ccache-key`, persisted with `actions/cache`), `test`
  (`check-portable` + `make test` + skin-lint, `setup-build` with `xwin: false`) and `build-mac`
  (`make test` on macOS, then the universal bundle, uploaded as a `ditto` zip). On a push to main that will release (same
  head-commit gate as Release) a `version` job runs `semantic-release --dry-run` first
  (`verifyReleaseCmd` → `next_version`) and every build is stamped with it (`PUI_VERSION`, also
  `version.sh --base` for the mac Info.plist) + a `release-stamp` artifact.
- `.github/workflows/release.yml` — semantic-release (`.releaserc.json`, Conventional Commits,
  same config as foo_navidrome), chained to Build via `workflow_run` (only after a green Build of
  a push to main; checks out that run's `head_sha`) or dispatched by hand. It downloads that Build
  run's artifacts; `scripts/release-build.sh <ver>` packages them when `release-stamp` equals the
  real next version (DLLs + mac bundle → complete asset, `has_mac=true`, so `release-mac` and
  `release-package` are skipped) and otherwise builds the DLLs itself (dispatch, version drift);
  then `release-mac` builds the bundle from the tag and `release-package` re-uploads the asset
  with `mac/` added (`--clobber`) before `notify-n8n`. Commit type = release impact:
  `feat` minor, `fix`/`perf`/`refactor` patch, `chore`/`docs`/`ci`/`style`/`test` none.
  The head-commit gate is duplicated in Build's `version` job and Release's `release` job — keep
  them identical.
- `main` is branch-protected (PR + review required; admins exempt): the release workflow never
  pushes to it — only the `v<ver>` tag and the GitHub release (notes = changelog; no
  `@semantic-release/git`/`changelog` plugins). `release-mac` passes `PUI_VERSION` itself. A PR
  squash-merged as `ci:`/`docs:`/`chore:` skips the release gate: dispatch the workflow by hand
  if earlier release-worthy commits are still unreleased.
- `CHANGELOG.md` is kept by hand (no plugin commits back): the release commits add the version's
  section (Highlights / Added / Changed / Fixed, user wording); `scripts/release-notes.sh` makes it
  the GitHub release body (Shared conventions › Changelog = release notes).
- Shared CI setup: `.github/actions/fetch-sdk` (SDK sibling layout) and
  `.github/actions/setup-build` (that + clang-cl/xwin).
- `notify-n8n` job → n8n workflow (infra-foundations `n8n/`) that uploads to foobar2000.org
  componentsadmin. Gated on repo variable `FOOBAR_ORG_PUBLISH=true`; needs a homelab runner
  registered for this repo (infra-foundations `github_runner_instances`) + the
  `N8N_FOOBAR_RELEASE_WEBHOOK_URL/_SECRET` secrets.

### Cross-build gotchas (handled in build.sh/toolchain, don't re-discover)
- Release CRT only: xwin ships no debug CRT → toolchain forces Release; x64/x86 link it
  statically (`/MT`), ARM64EC dynamically (`/MD`, below).
- ARM64EC (clang-cl, LLVM 23): `src/platform/win/arm64ec_compat.h` (force-included) stubs pfc's
  `__rdtsc`/`__cpuid`; `/U__x86_64__` (clang defines it, MSVC doesn't); `-fno-builtin` (libm
  intrinsic libcalls get no exit thunk → `undefined symbol: #log10`).
- **ARM64EC links the CRT dynamically, against a generated UCRT import lib.** Up to 1.12.0 it
  linked the aarch64 CRT + the **x64** static UCRT (xwin's aarch64 UCRT libs have no ARM64EC
  symbols). That links, but the DLL never loaded on Windows on ARM: "Failed to load component …
  A dynamic link library (DLL) initialization routine failed" (error 1114), found 2026-10-18 in
  the win11-arm VM; a 10-line DLL built the same way failed identically, so it was the CRT mix,
  not our code. Now the toolchain picks `MultiThreadedDLL` for arm64ec: vcruntime/msvcp import
  libs come from xwin's aarch64 CRT (they carry EC symbols), and `scripts/ucrt-arm64ec-lib.sh`
  (run by `build.sh`) writes `$XWIN/sdk/lib/ucrt/arm64ec/ucrt.lib` from the x64 `ucrt.lib`'s
  export list with `llvm-lib /machine:arm64ec` (CI symlinks `llvm-readobj` for it). At runtime
  `VCRUNTIME140`/`MSVCP140` come from foobar2000's own folder (the ARM build ships its ARM64EC
  runtime, and foo_navidrome's MSVC ARM64EC build relies on the same) and the api-ms-win-crt
  sets from the OS. A check outside foobar2000: an x64 exe doing `LoadLibrary` (`SetDllDirectory`
  to `C:\Program Files\foobar2000` for `shared.dll`) run with `win11-arm.sh run`.
- Building on a Mac: `scripts/toolchain.sh` (sourced by `build.sh`, `mac-build.sh`,
  `run-unit-tests.sh`) resolves `SDK_ROOT` (sibling, else `~/.local/share/foo_navidrome-sdk`),
  `XWIN` (`~/.xwin`, else `~/.local/share/xwin/sdk`) and puts Homebrew's llvm/lld first on `PATH`.
  The macOS make is 3.81, which picks the *first* matching pattern rule: `win11-arm-%` must stay
  above `win11-%` in the Makefile.
- Header case-sensitivity: SDK includes cased headers; xwin lowercases — build.sh symlinks cased names.
- Include order in main.cpp: `WIN32_LEAN_AND_MEAN`+`<winsock2.h>` before `<windows.h>`, then
  `<objbase.h>` (COM `interface` macro) + `<mmsystem.h>` (`timeGetTime`).
- Link `shared-x64.lib` / `shared-ARM64EC.lib` / `shared-Win32.lib` (fb2k `shared.dll` import libs, at `../foobar2000/shared/`).
- libPPUI rich controls deferred to Phase 2+ (needs WTL+ATL, not in xwin).

## Deploy/test (Wine)
- foobar2000 v2.26 at `~/.foobar2000/` (shared with foo_navidrome, see Shared conventions › Test environments).
- Deploy DLL to `~/.foobar2000/profile/user-components-x64/foo_ui_panels/foo_ui_panels.dll`.
  Fully restart fb2k to reload.
- No fb2k objects at static init — incl. members of the (static) `user_interface` instance's
  `SkinEngine`: `abort_callback_impl`, `play_callback_impl_base`, `::get()` calls. The DLL fails
  to load ("No access to memory location") and fb2k falls back to the Default UI. Create lazily.
- `titleformat_object::run()` with a null hook crashes the core — pass an empty hook.
- Window edge resize under Wine: Wine turns an edge drag (`HTLEFT`…) into `_NET_WM_MOVERESIZE`,
  which Hyprland ignores — `main.cpp` runs its own capture/`SetWindowPos` loop when `wine_version()` is set.
- Full UI replacement must forward `WM_KEYDOWN`/`WM_SYSKEYDOWN` to
  `keyboard_shortcut_manager::on_keydown_auto(wp)` or shortcuts break.
