# Developing Panels UI

Building from source, testing and releasing. For a one-time machine setup, run `mise run setup` (see [Development environment](#development-environment)).

## Contributing

Everyone is welcome to contribute — bug reports, fixes and new features alike.

**Other old Panels UI skins.** This project was built around fooAvA, but the goal is to run any
Panels UI skin from the foobar2000 0.9.x days. If you try another skin and something renders
wrong, a function isn't supported, or a panel is missing, just
[open an issue](https://github.com/santiagorod92/foo_ui_panels/issues) — it will be looked into. Helpful details:

- the skin's name and where to get it (link to the original download);
- the output of **Copy Diagnostics** (see [Reporting a problem](../README.md#reporting-a-problem)): versions,
  the skin's panels and the script problems the engine found;
- a screenshot of what you see (and, if you can, of how it should look);
- the script of the affected panel (right-click › **Edit code…**) or the titleformat function
  that fails;
- the `Panels UI:` lines from **View › Console** — they list what the skin uses that isn't
  supported — or, with a source checkout, the output of `make skin-lint LINT_DIR=<skin folder>`,
  which checks a skin folder without foobar2000 (functions, images, panel scripts, `asset.*` art).

The script functions the engine implements are listed in
[docs/SCRIPT_FUNCTIONS.md](SCRIPT_FUNCTIONS.md).

**Pull requests.** Fixes and new features are welcome. The tools and versions you need are
listed under [Development environment](#development-environment). A few conventions keep
things smooth:

- **Every change is cross-platform.** Logic lives in platform-free C++ (`src/core`,
  `src/panels`); anything that needs the OS goes through `src/gfx/canvas.h` / `src/ui/view.h`
  and is implemented for both `src/platform/win` and `src/platform/mac`. `make check-portable`
  (also run in CI) verifies the core compiles without Windows headers.
- Both builds should pass: `./build.sh` (Windows) and `./scripts/mac-build.sh` (macOS) — CI
  checks both on every PR.
- `make test` runs the unit tests (`tests/`, host compiler, under ASan/UBSan — also in CI on
  Linux and macOS). `make win-test` (Linux, wine) and `make win11-arm-test` (Mac, Windows 11 ARM
  VM) build the same suite for Windows, which is where the `_WIN32` file-access paths run. They
  cover the parts of the engine that don't need foobar2000: the script functions themselves
  (against a recording canvas), script/config parsing, `$eval`, menu action matching, LRC/lrclib
  parsing, playlist reordering, the native panels' layout/scrolling/keyboard logic
  (`src/core/list_logic`), the Preferences model, the skin linter. Add a case when you touch
  those. Whole scripts are covered by *golden* render tests: the welcome screen and
  `tests/skins/synthetic` (a test skin that calls every script function and places every panel
  kind) are run and each canvas call compared with `tests/golden/*.txt` — when a change in what
  they draw is intended, `UPDATE_GOLDEN=1 make test` regenerates them; review the diff. A new
  script function is a row in the table in `src/core/script_runtime.cpp` plus a call in
  `tests/skins/synthetic/synthetic.txt` (a test checks); run `make docs` after.
- UI text goes through `tr("English text")` / `trf("… {0} …", { args })` / `N_()` (for a
  constant used later), `src/core/i18n.h`: the English text is the key and
  each row of `src/core/i18n_table.cpp` holds its text in every other language, in the order of
  `kLanguages` (`src/core/i18n.h`). `make test` first runs `make i18n-check`
  (`scripts/i18n-check.py`), which fails on a string missing in any language;
  `make i18n-missing` lists them (`ARGS=ja` for one language). Adding a language = a
  `Language` value, a `kLanguages` entry and one more string in every row.
- Use [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, …): they
  drive the automated releases (see [Releases](#releases)).
- Update this README when you add or change a feature (e.g. *What's implemented*, *Roadmap*),
  so the docs stay in sync with the code.
- No comments in the code (sources, scripts, CMake, Makefile, workflows): name things so they
  read on their own, and put the *why* of anything surprising in the commit message.

Not sure where to start, or want to discuss an idea first? Open an issue.

## Building from source

### Development environment

No Windows PC or Visual Studio needed: the Windows DLL is cross-compiled on Linux, and the macOS
bundle builds either on a Mac or cross-compiled on Linux. CI builds both on every PR. For
reference, this is what the project is developed and tested with today:

| | Used for development | Minimum / notes |
|---|---|---|
| **Dev OS** | Linux ([Omarchy](https://omarchy.org), Arch-based) | any Linux with LLVM ≥ 19 (CI: Ubuntu 24.04), or a Mac for the macOS build |
| **foobar2000** | v2.26 for Windows (x64, under Wine 11 Staging) and v2 for Mac (latest) | foobar2000 v2.x |
| **foobar2000 SDK** | `SDK-2026-12-03-v2` from [reupen/foobar2000-sdk-unmodified](https://github.com/reupen/foobar2000-sdk-unmodified) (`build.sh` and CI fetch the latest tag) | a foobar2000 v2 SDK; only `SDK-2026-09-16` and newer are tested |
| **C++ standard** | C++20 | |
| **Windows compiler** | clang-cl / lld-link (LLVM 23) + CMake 4 + Ninja | LLVM **19+** for x64 (the MSVC STL headers reject older Clang), **22** for ARM64EC; CMake 3.21+; Visual Studio/MSVC isn't used or tested |
| **Windows SDK / CRT** | Windows SDK 10.0.26100 + MSVC CRT, fetched by [xwin](https://github.com/Jake-Shadle/xwin) (x86_64 + aarch64) | |
| **Windows targets** | x64, ARM64EC and x86, all cross-compiled with the same clang-cl toolchain | ARM64EC needs a recent LLVM: built and tested with 22 (CI pins it) |
| **macOS toolchain** | Linux cross-build with `clang` + `ld64.lld` against the macOS 14.5 SDK (from Xcode 15.4); CI uses the `macos-latest` runner's Xcode | Xcode command line tools + CMake + Ninja on a Mac; deployment target **macOS 11.0**, universal (arm64 + x86_64) |
| **Runtime testing** | Wine (fast loop), a Windows 11 VM ([dockur/windows](https://github.com/dockur/windows)) and a macOS 14 Sonoma VM ([dockur/macos](https://github.com/dockur/macos)) | any Windows 10/11 or macOS 11+ machine with foobar2000 v2 |
| **Build tooling** | GNU Make, bash, git | |

The unit tests (`make test`) and the skin linter use the host compiler and need neither the SDK
nor foobar2000.

**One-time setup** (macOS or Linux): install [mise](https://mise.jdx.dev), then run
`mise run setup` in the checkout (`make setup` does the same without mise). It installs the
pinned CMake, Ninja and Python from `mise.toml` and, depending on the OS, LLVM (Homebrew, pacman,
apt or dnf), the Xcode command line tools, the xwin splat of the Windows SDK/CRT in
`~/.local/share/xwin/sdk` and the foobar2000 SDK at the tag CI uses; steps already done are
skipped, so it's safe to run again. It ends with `make hooks`, which installs the git hooks that run
`scripts/conventions-check.py` (no code comments, one final newline, Conventional Commits, no AI
attribution, CHANGELOG entry for a release), the same check CI's *Conventions* workflow runs on
every PR. `make conventions-check` runs it by hand. With `mise activate` in your shell, the
pinned tools are on `PATH` whenever you're in the checkout.

### Happy path: build it and try it live

`make help` lists every target.

**Linux (Windows build, running under Wine)**, the main dev loop:

```sh
mise run setup   # once
make test        # unit tests + golden render tests (host compiler, ASan/UBSan)
make run         # build.sh (fetches the SDK if missing), install into Wine foobar2000, relaunch
```

Pick **Panels UI (reborn)** as the *User interface module* in *Preferences › Display* and
point it at a skin folder (see [Installation](user-guide.md#installation) and
[Skin configuration](skin-configuration.md#skin-configuration)). After each code change
run `make run` again. `make launch` restarts foobar2000 without rebuilding, and
`make skin-lint LINT_DIR=<skin folder>` checks a skin without running foobar2000.

**macOS** (Apple Silicon or Intel; Xcode's command line tools are enough):

```sh
mise run setup   # once
make test        # unit tests (host clang, ASan/UBSan)
make mac-build   # build-mac/foo_ui_panels.component (universal)
make build       # the Windows DLL too (make build-arm64ec for Windows on ARM)
```

`scripts/toolchain.sh` finds the inputs every build and test script uses: the SDK next to the
checkout or, failing that, the copy foo_navidrome keeps in `~/.local/share/foo_navidrome-sdk`;
xwin in `~/.xwin` or `~/.local/share/xwin/sdk`; Homebrew's clang-cl and lld-link on macOS. Run
it on its own to see what it picked.

With foobar2000 quit, copy the bundle to
`~/Library/foobar2000-v2/user-components/foo_ui_panels/foo_ui_panels.component`, start
foobar2000 and add the **Panels UI** layout element (see [Installation](user-guide.md#installation)).
A bundle copied from another machine has to be re-signed ad hoc
(`codesign --sign - --force --deep <bundle>`), or macOS kills it on load.

### Cross-platform testing in VMs (Docker)

Most development happens on Linux, so both real platforms run as VMs in containers on the
same box, driven by helper scripts from the maintainer's sibling repos (`../macos-devbox`
→ `mvm`, `../windows-devbox` → `wvm`; point at other copies with `MVM=` / `WVM=`). On a Mac, the macOS VM is
[terminal-mac](https://github.com/govijr/terminal-mac) instead, driven by foo_navidrome's
`scripts/terminal-mac.sh` (the same commands as `mvm`; the `mac-vm-*` targets and `ui-test.sh mac`
pick it there):

| VM | Based on | Used for |
|---|---|---|
| **Windows 11** | [dockur/windows](https://github.com/dockur/windows), unattended install | what Wine fakes or lacks: Dark Mode, DPI scaling, native theming, GDI+ text rendering |
| **macOS 14 Sonoma** | [dockur/macos](https://github.com/dockur/macos) | the macOS bundle on a real Cocoa/CoreText stack |

```sh
# Windows 11
make win11                     # boot, open the VM screen (noVNC) in the browser, then win11-test
make win11-test                # build, deploy the DLL + skins/$SKIN into the VM, relaunch, screenshot
make win11-skin SKIN=fooava    # re-copy a skin (into the component folder, Panels UI's default)
make win11-theme ARGS=dark     # Windows app theme; win11-dpi ARGS=144 for 150% scaling

# macOS
make mac-vm                    # boot, open the VM screen (noVNC) in the browser, then mac-vm-test
make mac-vm-test               # mac-build, deploy the bundle into the VM, relaunch foobar2000, screenshot
make mac-vm-skin SKIN=fooava   # copy a skin from skins/ into the guest
make mac-vm-navidrome          # install foo_navidrome there (latest release) ...
make mac-vm-navidrome-config   # ... and copy its server settings from the local Wine profile
```

**Windows 11 ARM on an Apple Silicon Mac.** The VM foo_navidrome sets up (QEMU with Apple's
hypervisor, `../foo_navidrome/scripts/win11-arm.sh`; one-time install and provisioning in
foo_navidrome's README) runs this repo too, with the same target names:

```sh
make win11-arm                 # start the VM and open its screen in the browser
make win11-arm-test            # unit tests built for Windows, run in the guest
make win11-arm-deploy          # build ARM64EC, install it (+ skins/$SKIN) in the guest, restart, screenshot
make win11-arm-deploy ARCH=x64 # the x64 build instead (foobar2000 for ARM runs it emulated)
make win11-arm-provision ARCH=x86  # once: a portable 32-bit foobar2000 in C:\fb2k-x86 for the x86 build
make win11-arm-deploy ARCH=x86 # the x86 build, in that 32-bit foobar2000
make win11-arm-status          # any win11-arm.sh command: -down, -shot, -ssh, -fb2k ARGS='log 60 ERROR', ...
```

In the Windows guest, pick **Panels UI (reborn)** as the user interface module once and then
`make win11-snapshot`. `make win11-<cmd>` / `make mac-vm-<cmd>` pass through to `wvm` / `mvm`:
`win11-shot`, `mac-vm-click ARGS='x y'`, `mac-vm-snapshot ARGS=name`, and so on. Each disk sits
on a host bind mount with reflink snapshots, so a broken guest is one restore away. No VM? Any
real Windows or Mac machine with foobar2000 v2 works the same way.

### Linux Wine on a Mac (container)

On a Mac, `make ui-smoke` and `make ui ARGS='<scenario>'` run the Wine scenarios in
foo_navidrome's Linux Wine container (`../foo_navidrome/scripts/wine-linux.sh`: Arch,
wine-staging, the AUR foobar2000, colima + Rosetta, x64 only): `make wine` starts it and opens
its screen, `make wine-provision` sets it up once, and `make wine-<cmd>` reaches any of its
commands. foo_navidrome's `docs/development.md` describes it.

### Driving the UI from scripts, and letting an LLM agent do it

`scripts/ui-test.sh <wine|win11|mac> <scenario>` drives the real foobar2000 with Panels UI on
every platform through the same scenarios, and checks `foo_ui_panels.log`, the process and crash
reports. Under Wine it doesn't touch your mouse or keyboard: `tools/wclick.c` runs inside Wine
and posts input straight to the window (Hyprland host, screenshots via `grim`); the VMs take
VNC input.

```sh
make ui-smoke                              # Wine: deploy, relaunch, skin + window + playback, log checks
make ui ARGS=solo                          # the same with foo_navidrome moved out of the profile (restored after)
SIBLING=foo_js_panel make ui ARGS=solo     # ... or without JS Panel
make ui-bridge / make mac-vm-bridge        # the Panels UI <-> JS Panel bridge, checked by tests/skins/bridge/js/probe.js
make win11-smoke / make mac-vm-smoke       # the same scenario on real Windows 11 / the macOS VM
make ui-mcp / make mac-vm-mcp              # the MCP server: every tool through scripts/mcp-check.sh (curl) on tests/skins/mcp
make ui-compare ARGS='smoke'               # all three, step matrix marking where they differ (PARALLEL=1: at once)
make ui ARGS='restart'                     # graceful close, install build/ DLL, relaunch + play
make ui ARGS='click X Y r'                 # also dbl, wheelN, key:VK, type:TEXT, bmclick, …
make ui ARGS='shot build/ui-test/after.png'
make ui ARGS='pvars key=value'             # edit persisted panel vars (foobar2000 stopped)
```

The layout wizard's previews (`res/wizard/*.png`, built into the component) are screenshots of
each template taken by `scripts/wizard-previews.sh`: it runs them in a throwaway portable
foobar2000 with its own Wine prefix and profile, playing a made-up library of synthesized tracks
and generated covers (`scripts/wizard-demo-library.sh`) — rerun it after changing a template.

Together with `make win11-test` / `win11-shot` and `make mac-vm-test` / `mac-vm-shot` in the VMs, a change can be checked
end to end with nothing but commands. A coding agent (the maintainer uses [Claude
Code](https://claude.com/claude-code)) runs the same loop: build, click through the skin,
take a screenshot and compare it with the expected render, on Wine, real Windows and macOS.
[`AGENTS.md`](../AGENTS.md) holds the project rules for any such agent (Claude Code
reads it too). The golden render tests
(`make test`) catch drawing regressions without foobar2000 at all.

The skin engine and every panel are platform-free C++ (`src/core`, `src/panels`) drawing through
a small canvas/view interface (`src/gfx`, `src/ui`); each platform supplies that layer
(`src/platform/win`: Win32 + GDI/GDI+, `src/platform/mac`: Cocoa + CoreGraphics/CoreText).

**Windows** — cross-compiled on Linux with `clang-cl` + `lld-link` against the Windows SDK/CRT
from [xwin](https://github.com/Jake-Shadle/xwin) — no Visual Studio needed.

```sh
mise run setup                # once: clang-cl, lld-link, cmake, ninja, the xwin splat and the SDK

./build.sh                    # -> build/foo_ui_panels.dll          (x64)
WIN_ARCH=arm64ec ./build.sh   # -> build-arm64ec/foo_ui_panels.dll  (Windows on ARM; make build-arm64ec)
WIN_ARCH=x86 ./build.sh       # -> build-x86/foo_ui_panels.dll      (32-bit foobar2000; make build-x86)
```

The ARM64 build is ARM64EC, the flavour foobar2000 v2 for Windows on ARM itself is built as, so
it runs natively there instead of through x64 emulation. clang-cl gets there with a few
adjustments, all in `CMakeLists.txt` and `cmake/clang-cl-win64.cmake` (the why is in `docs/agents/rules/build.md`): the
SDK's x86-only intrinsics are stubbed, and the C runtime is linked dynamically: xwin's ARM64 UCRT
has no ARM64EC objects, so `build.sh` generates an ARM64EC import library for it
([`scripts/ucrt-arm64ec-lib.sh`](../scripts/ucrt-arm64ec-lib.sh)), and the runtime DLLs come from
foobar2000's own folder.

The foobar2000 SDK is **not** vendored. It's expected next to the checkout (the same layout
[foo_navidrome](https://github.com/santiagorod92/foo_navidrome) uses, so both can share one
copy), and `build.sh` fetches the latest
[official SDK](https://github.com/reupen/foobar2000-sdk-unmodified) there if it's missing:

```
<parent>/
  foobar2000/   SDK, foobar2000_component_client, shared, ...
  pfc/
  foo_ui_panels/   <- this repo
```

`make run` builds, installs into a local foobar2000 (Wine) and relaunches it —
see [`scripts/deploy.sh`](../scripts/deploy.sh).

**macOS** — `./scripts/mac-build.sh` (or `make mac-build`) builds the universal
`build-mac/foo_ui_panels.component`: natively on a Mac (CMake + Ninja + Xcode command line
tools), or cross-compiled on Linux with `clang` + `ld64.lld` against a `MacOSX.sdk` extracted
from an Xcode `.xip` ([`scripts/extract-macos-sdk.py`](../scripts/extract-macos-sdk.py), default
location `~/.macos-sdk/MacOSX.sdk`).

Maintainers can also runtime-test the macOS build without a Mac. `make mac-vm-test` deploys it
into a local macOS VM ([dockur/macos](https://github.com/dockur/macos) on Linux/KVM, driven by
an `mvm` helper script; set its path with `MVM=`) and relaunches foobar2000 there.
`make mac-vm-skin` copies a skin from `skins/` into that VM, `make mac-vm-navidrome` installs
[foo_navidrome](https://github.com/santiagorod92/foo_navidrome) there (latest release, or
`NAVIDROME=<tag or .fb2k-component>`) and `make mac-vm-navidrome-config` copies its settings
(server, login, custom headers) from the local Wine foobar2000.

## Releases

Releases are automated with [semantic-release](https://github.com/semantic-release/semantic-release)
from [Conventional Commits](https://www.conventionalcommits.org/): every push to `main` with a
`feat:`/`fix:`/`perf:`/`refactor:` commit cuts a new semver release: a `v<version>` tag and a
GitHub release whose notes are the changelog, with the multi-arch `.fb2k-component` attached
(Windows x64 + ARM64EC + x86, macOS universal), which is then
published to foobar2000.org. [`CHANGELOG.md`](../CHANGELOG.md) has the full history, every version
in detail. Changes reach `main` through pull requests.
