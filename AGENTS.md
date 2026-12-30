# foo_ui_panels — reborn (foobar2000 v2)

Ground-up reimplementation of discontinued **Panels UI** (`foo_ui_panels`, ~fb2k 0.9.5.2)
for **foobar2000 v2 — Windows x64 + ARM64EC + x86, macOS (universal)**. Original closed-source — skin compatibility goal, not recompile.
See `DESIGN.md` for roadmap/facts, `FORMAT.md` for legacy type→DUI mapping.

## Working rule: every change is cross-platform
Same rule as foo_navidrome (its AGENTS.md "Working rule"): every feature/fix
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
## Shared conventions (foo_ui_panels ⇄ foo_navidrome ⇄ foo_js_panel)

foo_ui_panels (Panels UI), foo_navidrome and foo_js_panel (JS Panel) are sister components,
sibling checkouts under one parent (`../foo_ui_panels`, `../foo_navidrome`, `../foo_js_panel`).
They're developed together, installed together and tested in the same foobar2000. **This section
is identical in all three repos' AGENTS.md** and holds only what's true for more than one;
anything repo-specific stays in the repo's own sections.
- **Editing it:** change all three copies in the same round, keep the subsection order below, one
  terse bullet per fact (`**Topic:** fact`), no narrative or session logs. Check they match:
  `for r in foo_navidrome foo_js_panel; do diff <(awk '/^## Shared conventions/{f=1} /^## /&&!/^## Shared/{f=0} f' ../foo_ui_panels/AGENTS.md) <(awk '/^## Shared conventions/{f=1} /^## /&&!/^## Shared/{f=0} f' ../$r/AGENTS.md); done`.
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
- **Self-update:** foo_ui_panels' `src/update/` (`update_core`, SDK-free, tested in its
  `tests/test_update.cpp`; `updater`, the fb2k glue: daily check 30 s after start, popup, menu
  commands) is compiled by foo_js_panel from the sibling checkout and copied byte-identical, with
  `src/mcp/json.*` and miniz, into foo_navidrome's `third_party/panels_ui/` (same relative layout;
  `conventions-check.py` compares them). Each component defines `pui::update::host()`. One check
  covers every installed sibling (shared `santiagorod92.updates.*` configStore keys): GitHub
  `releases/latest`, the asset's SHA-256 `digest`, the platform part (`mac/`, `x64/`, `arm64ec/`,
  root = x86) staged into `<user-components>/pending/<name>/`, which foobar2000 applies at its next
  start (opening a `.fb2k-component` with foobar2000 doesn't install it on macOS). Pre-release
  versions never check by themselves.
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
  7. Update the version in "In use" above (all copies), in each repo's `docs/development.md` table and in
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
- **Dev setup:** `mise run setup` = `make setup` = `scripts/dev-setup.sh` (same file in every repo,
  per-repo flags in the Makefile's `setup`: `--siblings`, `--wtl`, `--xcode`), then `make hooks`.
  `mise.toml` pins cmake, ninja, python and, on Linux only, xwin (no macOS asset: Homebrew there).
  LLVM comes from Homebrew/pacman/apt/dnf (no mise backend for clang-cl). It lays out what the
  build scripts already look for: xwin splat in `~/.local/share/xwin/sdk`, the SDK at the CI tag
  in `~/.local/share/foo_navidrome-sdk` (macOS) or the sibling layout (Linux). A new build
  dependency is added there in the same change.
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
- **CI tests:** unit tests run on PRs and manual dispatch, not on pushes to `main` (foo_navidrome:
  `tests.yml`, since its release workflow is push-only). Run `make test` (foo_navidrome: `make
  mac-test`) before pushing to `main`.

### Code style and working rules
- **Cross-platform:** every feature or fix lands on Windows and macOS. Logic goes in shared,
  SDK-free code covered by unit tests; only the wiring is per-platform.
- **No code comments:** none in `src/`, `tests/`, `scripts/`, `tools/`, the `Makefile` or the
  workflows. The *why* goes in the commit message.
- **AGENTS.md:** not updated with every change or session. Add one terse bullet only for a rule or
  gotcha that reading the code won't reveal; history and detail go in the commit message.
- **Agent instructions:** `AGENTS.md` is the project rules file for every coding agent. Claude Code
  reads it directly (since 2.1.277) as long as no `CLAUDE.md` exists in the repo or a parent folder,
  so don't add one. Notes for one area live in `docs/agents/rules/` (each one's `paths:` says which
  files it covers; open it before touching them) and workflows in `docs/agents/skills/`. `.claude/`
  stays untracked: `make hooks` links `.claude/rules` and `.claude/skills` there, so Claude Code
  still loads them by path.
- **Conventions check:** `scripts/conventions-check.py` (same file in every repo) checks what can
  be checked mechanically: one final newline, no trailing whitespace or invisible Unicode, no code
  comments (C++ raw strings and `tests/` script fixtures are data), Conventional Commit subjects
  without AI attribution, a `CHANGELOG.md` section for the next version once a releasing commit
  exists, `paths-ignore` against the files CI really uses, and the shared files against the sibling
  checkouts (this section, `release-notes.sh`, `version.sh`, the vendored contract header).
  `make hooks` (once per clone) installs the git hooks in `.githooks/` (pre-commit, commit-msg,
  pre-push) and Claude Code's hooks from `docs/agents/claude-settings.json` (an edit is checked
  as it's made, a commit is blocked until the git hooks are in). `make conventions-check` runs it
  all; CI's `conventions.yml` runs it on every push and PR without the sibling checks. Shared
  files changed in one repo fail the others' pre-push until they get the same change.
- **README and docs:** the README keeps only what a new user needs (what it is, install, first
  steps, links); everything else lives in `docs/`. Every user-visible change updates the README or
  the `docs/` guide that covers it in the same change. The MCP servers embed some `docs/` files
  (JS Panel: `api.md`, `web-ui.md`; Panels UI: `skin-configuration.md`, `features.md`,
  `js-panel-and-navidrome.md`), so renaming one means changing its `CMakeLists.txt` entry.
- **Make targets:** a command run more than once, or with easy-to-forget flags, becomes a
  `make` target.
- **Code graph:** `make graph` builds `graphify-out/` (gitignored) with graphify's tree-sitter pass
  (`graphify extract . --code-only`, no LLM; `.graphifyignore` leaves `third_party/` out). Ask it
  with `graphify query "<question>"`, `graphify explain "<name>"` or `graphify path "A" "B"`. It
  isn't refreshed on its own: run `make graph` again after changes it should see.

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
- **Linux Wine on a Mac:** foo_navidrome's `scripts/wine-linux.sh` runs Arch's wine-staging and
  the AUR `foobar2000` in a container (colima profile `foo-wine`, vz + Rosetta; local Docker on
  Linux) with `win11-arm.sh`'s commands: on a Mac `ui-test.sh wine` re-runs itself inside it, and
  every repo has `make wine` / `wine-<cmd>`. Rosetta runs no 32-bit Windows code (x64 only) and
  now and then aborts a start (`xsave` assertion): rerun. Xvfb needs `-noreset` or it loses the
  RandR mode. WebView2 is the Fixed Version cab, registered under EdgeUpdate `Clients` and
  `ClientState`. As on Arch, there's no Segoe UI and Wine's builtin MSVC DLLs load: its
  `msvcp140_atomic_wait` aborts foobar2000 on a failed HTTP request.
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
  `src/` — those go in the skin's `foo_ui_panels.ini` (`SkinConfig`, keys documented in
  `docs/skin-configuration.md`), with neutral defaults. fooAvA's ini is written by its importer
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
- **Actions from scripts:** `panels_ui_api::run_action` defers `SKIN:`/`WIZARD:`/`MENU` actions with
  `fb2k::inMainThread`: they rebuild the skin, which would destroy the JS Panel still running the
  call (QuickJS use-after-free, seen as a crash on Windows).
- Cross-component integration (e.g. `foo_navidrome`, same author): when a track needs something
  only another of our own fb2k components can do correctly (e.g. rating a `navidrome://` track —
  a normal file-tag write fails, no real file backs it), that component exposes a small
  `service_base` interface; we vendor a GUID-matched copy of just the contract header
  (`src/core/navidrome_rating_api.h`) and find it via `service_enum_t` at runtime — no build coupling,
  no-op if the other component isn't installed. See `skin_actions.cpp`'s `set_rating()`. Pattern +
  full consumer list documented in `foo_navidrome`'s own AGENTS.md ("Cross-compatibility with
  other same-author components") — add a symmetric note there for any new interface.

## Where the rest lives
- Subsystem notes load with the files they cover, from `docs/agents/rules/`: `engine.md`, `platform.md`,
  `panels.md`, `imports.md`, `mcp.md`, `build.md` (cross-compile gotchas), `ci-release.md`.
- Runtime testing (Wine, macOS VM, Windows 11, `ui-test.sh`): the `vm-testing` skill.

## Repo conventions
- Remote: `origin` → github.com/santiagorod92/foo_ui_panels. Branch `main`.
- **Commits: author Santiago Rodriguez <santiagom9992@gmail.com> ONLY — no Co-Authored-By trailer.**
- **Don't push per-step.** Iterate locally; push only at end of an iteration round or on request.
- **No code comments**: `src/`, `tests/` (not `tests/golden`, `tests/skins` data), `scripts/`,
  `tools/`, `cmake/`, `CMakeLists.txt`, `build.sh`, the `Makefile` and `.github/workflows` +
  `.github/actions` carry no comments (stripped 2026-10-10, same rule as foo_navidrome) — don't add
  any when writing or changing code: no `//`, `/* */`, `#`, `<!-- -->`, doc blocks or trailing
  notes, including inside code embedded in heredocs/strings (generated headers, `bash -c`
  bodies). A non-obvious *why* goes in the commit message; script
  help goes in its `usage()` heredoc. String-literal data (skin scripts in raw strings such as
  `skin_templates.cpp`/`builtin_skin.cpp`, the ini text in `fooava_import.cpp`) and the
  markdown inside `.github/ISSUE_TEMPLATE/` form values aren't comments — leave them.
- **Every new feature/fix that changes user-visible behaviour updates the docs in the same
  change** (`docs/features.md`, `docs/skin-configuration.md`, `docs/user-guide.md`,
  `docs/about.md`'s roadmap…, and the README only when a new user's first steps change).
- Never commit: `.xwin-cache/` (MS binaries), `skins/` (legacy Panels UI DLLs + fooAvA art,
  CC BY-NC-SA by dawxxx666 — never published, not even in releases), `build/`,
  `*.fb2k-component`. All gitignored — keep local.
- Repo is public: the release ships ONLY our binaries (DLL + mac bundle); fooAvA is credited + linked (its
  DeviantArt page) in `docs/about.md`, never redistributed.
