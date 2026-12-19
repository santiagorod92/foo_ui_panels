---
paths:
  - ".github/**"
  - ".releaserc.json"
  - "scripts/release-notes.sh"
  - "scripts/version.sh"
  - "CHANGELOG.md"
---

# CI and release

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
