---
paths:
  - "build.sh"
  - "CMakeLists.txt"
  - "cmake/**"
  - "scripts/toolchain.sh"
  - "scripts/*build*"
  - "scripts/ucrt-arm64ec-lib.sh"
  - "src/platform/win/arm64ec_compat.h"
---

# Build (cross-compile) and its gotchas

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
- `make deploy` / `make run` — see the `vm-testing` skill.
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
