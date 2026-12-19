---
name: vm-testing
description: Run Panels UI at runtime: Wine (make deploy/run, wclick), the macOS VM (mvm, mac-vm-*), real Windows 11 (wvm, win11-*), the Windows 11 ARM VM, and scripts/ui-test.sh scenarios. Use when verifying a change in a real foobar2000.
---

# Runtime testing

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
