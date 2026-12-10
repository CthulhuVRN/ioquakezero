# Build pipeline rewrite: all-OS autobuild with selectable manual runs

Date: 2026-12-10
Status: proposed

## Intent

Make `.github/workflows/build.yml` the single CI pipeline for ioquakezero.
Every push to `main` and every pull request builds Linux, Windows, and both
macOS architectures automatically. A manual run can build all OSes or any
subset. Release artifacts embed SDL3 on every platform and MoltenVK on macOS.
Every job is easy to identify in the Actions UI and writes a readable summary.

The motivation is the current split: only Linux builds on push/PR, Windows and
macOS are gated behind `release:`/`prerelease:` commit messages or a manual
`windows_only` toggle, and Intel macOS lives in a separate manual workflow.
Failures therefore show up late, and releases depend on remembering which
workflow to trigger.

## Goals

- Build Linux x86_64/arm64, Windows x64/ARM64, and macOS arm64/x86_64 on every
  push to `main` and every PR.
- Manual dispatch exposes independent `linux`, `windows`, and `macos` boolean
  inputs, all enabled by default. Any combination is valid.
- macOS ships separate per-arch `.app` bundles for now (option 3 chosen by the
  user), each with `libSDL3.0.dylib` and `libMoltenVK.dylib` inside
  `Contents/Frameworks`.
- Linux engine tarballs contain `libSDL3.so.0`; Windows engine artifacts
  contain `SDL3.dll`.
- Keep release/prerelease publication behavior. PR and manual runs never
  publish a release.
- Each job has a clear name, a `run-name` that records the manual selection,
  and a `$GITHUB_STEP_SUMMARY` with versions, sizes, hashes, and verification
  results. GitHub's built-in per-job logs remain the source of truth.
- Release/prerelease pushes produce Developer ID signed and notarized macOS
  bundles. PR and manual runs produce ad-hoc signed bundles that are verified
  but not notarized, to avoid spending Apple notary quota on every run.
- Remove Homebrew runtime dependencies from the macOS app.

## Non-goals

- Universal 2 `.app` packaging. It was checked and is feasible, but deferred.
- Redesigning the private launcher or its download protocol. Only the macOS
  x86_64 asset mapping is added.
- Building `debug` configurations in CI.
- Changing the code-signing identity or notarization account.
- Replacing the Makefile or the MSVC solution.

## Anti-goals

- Publishing from a manual dispatch or a pull request.
- Requiring the private launcher to change for this pipeline to work.
- Uploading duplicate per-arch macOS payloads just to avoid a launcher change.

## Constraints

- `ARCH_STRING` in `code/qcommon/q_platform.h` decides the runtime names of
  renderers and game modules (`opengl2arm64.dylib`, `cgamex86_64.dylib`, ...).
  Each per-arch app must contain its matching renderer dylibs, and
  `iobin.pk3` must contain both macOS arch game modules (plus the other
  platforms that were built).
- MoltenVK 1.4.2's macOS dylib is already `x86_64 + arm64`. The Vulkan
  renderer loads `../Frameworks/libMoltenVK.dylib` relative to SDL's base
  path, so a per-arch app only needs the universal dylib copied in.
- SDL3 comes from `code/SDL3`; FFmpeg comes from `code/ffmpeg`. Both are
  built and cached in CI.
- macOS deployment target is 11.0.
- The launcher assets are fetched from R2. The launcher release used for a
  version must list the setup packages for the OSes being packaged. A
  subset run must not require assets for OSes it did not build.
- Existing pinned action SHAs, secrets, and release environment names stay.
- Developer ID signing and notarization happen only on release/prerelease
  pushes. Other events ad-hoc sign (`codesign -f -s -`) so the bundle is
  runnable and verifiable without using Apple notary quota.
- `.github/workflows/macos-intel.yml` is kept as a manual backfill tool for
  repairing an already-published release. It is not part of the normal path.
- macOS runners: `macos-15` for arm64 and `macos-15-intel` for x86_64. The
  Intel label is the implemented path; cross-compiling x86_64 on `macos-15` is
  a documented fallback only, not part of this change.
- Windows runner: keep `windows-2025-vs2026` and the v145 toolset currently in
  use.
- Launcher channel is derived from `PRODUCT_VERSION` for every event:
  a version containing `-` uses `preview`, otherwise `latest`. This matches
  `macos-intel.yml` and makes manual dispatch deterministic instead of
  defaulting to `preview`.

## Current state

- `linux` builds on push/PR; `windows` and `macos-compile`/`macos-bundle` only
  on manual dispatch or release/prerelease commits.
- `macos-intel.yml` is a separate manual workflow that builds Intel, patches
  an existing R2 release listing, and uploads to a tag.
- `make-macosx-app.sh` supports one arch at a time, bundles SDL3 and MoltenVK,
  and rewrites Homebrew dependencies. It does not validate the client arch or
  require MoltenVK.
- `build_release_zips.py` and `place_launcher.py` only know
  `engine-macos-arm64` / `macos-arm64`.
- The `macos-bundle` job builds the shared `iobin.pk3` and `pak01.pk3` while
  also bundling the arm64 app, which couples shared packaging to macOS.

## Approaches considered

### macOS packaging

1. One universal game zip and launcher update. Cleanest downloads, but needs a
   change in the private launcher.
2. Keep the two existing zip names and put a universal app in both. No launcher
   change, but duplicate upload/download size.
3. Keep separate arm64 and x86_64 apps and automate both in `build.yml`.
   **Chosen by the user.** Preserves current launcher asset names and release
   structure; no lipo step.

Universal 2 remains feasible later: the client executable can be lipo'd from
the two arch builds, SDL3 can be built universal, MoltenVK is already
universal, and both arch plugin sets plus both arch game modules can coexist
in the app. It is simply not part of this change.

### Manual selection

- One `choice` input (`all`, `linux`, `windows`, `macos`): simple, but cannot
  build arbitrary combinations.
- Three boolean inputs (`linux`, `windows`, `macos`): handles all and any
  subset, default-on. **Chosen.**
- A comma-separated `targets` string: flexible but easy to mistype and awkward
  in the UI.

### Shared pk3 construction

- Build `iobin.pk3`/`pak01.pk3` inside each macOS bundle job: duplicates work
  and must download every platform's libs twice.
- A dedicated `shared-pk3` job after all builds: builds once, serves both macOS
  bundles and the final package job. **Chosen.**

### Logging

- Rely only on GitHub's built-in job logs: they always exist, but a large
  matrix is hard to scan.
- Built-in logs plus a `run-name`, descriptive job names, and step summaries:
  **chosen.** No duplicate log artifacts unless requested later.

## Design

### Triggers and manual inputs

```yaml
on:
  push:
    branches: [main]
  pull_request:
    branches: [main]
  workflow_dispatch:
    inputs:
      linux:
        description: Build Linux (x86_64 + arm64)
        type: boolean
        default: true
      windows:
        description: Build Windows (x64 + ARM64)
        type: boolean
        default: true
      macos:
        description: Build macOS (arm64 + x86_64)
        type: boolean
        default: true
```

`run-name` records the selection for manual runs, for example
`Build manual [linux=true windows=false macos=true]`, and the ref name
otherwise.

A small `validate` job fails a manual run when all three inputs are false. It
does not gate the build jobs, so a valid selection starts immediately.

A `concurrency` group cancels superseded pull-request runs; pushes are not
cancelled so a release build can finish.

### Job graph

```
validate (manual only)

linux   [x86_64, arm64] ─┐
windows [x64, ARM64]    ─┼─> shared-pk3 ──> macos-bundle [arm64, x86_64] ─┐
macos   [arm64, x86_64] ─┘                                              ├─> package
                                                                        ┘
package ─> prerelease | release ─> mirror
```

- Build jobs run on every push/PR and on manual runs whose OS input is true.
- `shared-pk3` and `macos-bundle` run on every event where their inputs exist.
  On a PR they validate the bundles without publishing.
- `package` runs on release/prerelease pushes and on manual dispatches, never
  on a PR. It packages whichever engine artifacts were built.
- `prerelease`/`release` keep the existing commit-message and environment
  behavior. `mirror` is unchanged.

### Job conditions

- `linux`: `github.event_name != 'workflow_dispatch' || inputs.linux`
- `windows`: same with `inputs.windows`
- `macos`: same with `inputs.macos`
- `shared-pk3`: `always() && !cancelled()`, at least one build job succeeded,
  no build job failed.
- `macos-bundle`: `always() && !cancelled()`, `shared-pk3` succeeded, `macos`
  succeeded.
- `package`: `always() && !cancelled()`, event is manual or a
  release/prerelease push, no failed dependency, and at least one engine
  source succeeded.

Skipped jobs (for unselected OSes) are not failures and must not block
packaging.

### Build jobs

#### `linux` matrix

- Runners: `ubuntu-22.04` (x86_64), `ubuntu-22.04-arm` (arm64).
- Checkout with recursive submodules.
- Official build key step only on release/prerelease pushes, unchanged.
- Install the existing dependency set.
- Build SDL3 from `code/SDL3` into `sdl3-local`, shared library only.
- Restore/build FFmpeg into `code/libs/ffmpeg/linux-<arch>` with the existing
  cache key.
- `make release -j$(nproc)` with `PKG_CONFIG_PATH` pointing at `sdl3-local`.
- Stage `libs-linux-<arch>` (cgame/qagame/ui `.so`) and
  `engine-linux-<arch>` tar containing the client, Vulkan client, renderers,
  and `libSDL3.so.0`.
- Verify the `.so` files and SDL3 library exist, and print SHA256 sums.
- Upload both artifacts with 2-day retention.
- Summary: compiler version, artifact list with sizes and hashes.

#### `windows` matrix

- Runner: `windows-2025-vs2026`.
- Checkout with submodules.
- Official build key step on release pushes.
- Add MSBuild to PATH.
- Build SDL3 for ARM64 with `Build-SDL3.ps1`; x64 continues to build the SDL3
  project through the solution.
- Install NASM for x64.
- Restore/build FFmpeg with the existing cache key.
- Build `misc/msvc/ioquakelive.sln` for x64 or ARM64.
- Stage `libs-windows-<dir>` (game DLLs) and `engine-windows-<dir>`
  (executables and DLLs, including `SDL3.dll`).
- Verify `SDL3.dll` is present.
- Upload artifacts and write a summary.

#### `macos` matrix

- Runners: `macos-15` (arm64), `macos-15-intel` (x86_64).
- Checkout with submodules.
- Official build key step on release pushes.
- Install only `pkgconf` (Homebrew) if it is not already present. The build
  uses internal ogg/vorbis/zlib/jpeg libraries, so freetype/libogg/libvorbis
  are no longer installed.
- Build SDL3 for the matrix arch into `sdl3-local` and set its install name to
  `@rpath/libSDL3.0.dylib`.
- Restore/build FFmpeg into `code/libs/ffmpeg/darwin-<arch>` with a
  per-arch cache key.
- `make release USE_LOCAL_HEADERS=0 ARCH=<arch> MACOSX_VERSION_MIN=11.0`.
- On release/prerelease pushes only, import the signing certificate when
  `MACOS_CERTIFICATE_P12` is present and sign `cgame`, `qagame`, and `ui`
  dylibs before they are packed into `iobin.pk3`. This preserves the current
  notarization behavior: the signed code signature travels inside the pk3.
  Other events leave the linker's ad-hoc signatures in place.
- Stage `libs-macos-<arch>` and a `raw-macos-<arch>` tar containing the client,
  all three renderers, and `libSDL3.0.dylib`.
- Verify `lipo -archs` includes the expected arch and that the SDL3 dependency
  is `@rpath/libSDL3.0.dylib`.
- Upload artifacts and write a summary.

### Shared pk3 job

`shared-pk3` runs on `ubuntu-latest`, after all build jobs:

- Download `libs-*` with `merge-multiple: true` into `iobin-stage`.
- Build `shared/baseq3/iobin.pk3` from that directory with
  `make_deterministic_pk3.py`.
- Build `shared/baseq3/pak01.pk3` from `content/pak01`.
- Upload `iobin-pk3` and `pak01-pk3`.
- Summary with both SHA256 sums.

This replaces the pk3 construction currently embedded in `macos-bundle`.

### macOS bundle job

`macos-bundle` is a matrix over `arm64`/`macos-15` and
`x86_64`/`macos-15-intel`:

- Download `raw-macos-<arch>` and unpack it into
  `build/release-darwin-<arch>`.
- Download `iobin-pk3` and `pak01-pk3`; place both under
  `build/release-darwin-<arch>/baseq3/`.
- Fetch MoltenVK 1.4.2 with the existing SHA256 pin and copy
  `libMoltenVK.dylib` and its license into the build directory.
- Import the Developer ID certificate only on release/prerelease pushes and
  only when the secret is present.
- Run `make-macosx-app.sh release <arch>` with `PREBUILT_IOBIN_PK3` set.
- Verify the bundle:
  - `Contents/Resources/baseq3/iobin.pk3` and `pak01.pk3` exist.
  - `Contents/Frameworks/libSDL3.0.dylib` and `libMoltenVK.dylib` exist.
  - `lipo -archs` on the executable, renderers, and dylibs includes the target
    arch.
  - `otool -L` reports no `/opt/homebrew` or `/usr/local` dependencies.
  - The app reports the expected version via
    `IOQUAKELIVE_LAUNCHER=1 ... --version`.
  - `codesign --verify --strict` passes when signing was enabled.
- On release/prerelease pushes with the certificate, sign nested code and the
  app with the Developer ID, notarize, staple, and print the notarization log.
  On PR and manual runs, ad-hoc sign all modified Mach-O files and the app
  (`codesign -f -s -`) so the `--version` check is valid; skip notarization.
- Tar the `.app` into `engine-macos-<arch>`, verify both pk3s are present in
  the tar, and upload it.
- Summary: arch, `lipo -info`, dependency check, size, SHA256, signing mode,
  and notary status.

### Package job

`package` runs on Ubuntu after the builds, `shared-pk3`, and
`macos-bundle`:

- Download every existing `engine-*` artifact and unpack `.tar` payloads in
  place. Only selected OSes are present.
- Download `iobin-pk3` and `pak01-pk3` into `shared/baseq3/` and verify their
  hashes.
- Run `place_launcher.py`. The tool gains a `macos-x86_64` asset/engine
  mapping and a selection rule based on the engine directories that actually
  exist: it fetches, verifies, and emits setup packages only for the OSes that
  were built. This keeps a Linux-only or Windows-only manual run from
  requiring the Intel macOS setup asset, and keeps unbuilt setup zips out of
  `release-zips`. A run that builds every OS behaves as before.
- Run `build_release_zips.py`. It gains an `engine-macos-x86_64 ->
  ioquakelive-macos-x86_64.zip` mapping and keeps `LAYER_SHARED = False` for
  both macOS entries because their pk3s are already inside the `.app`.
- Write `files/files.txt` with sizes and SHA256 sums, keep the existing
  legacy-copy rule for early 3.x versions, and upload `release-zips` and
  `game-files`.
- Summary: each zip with size and SHA256.

### Release jobs

Keep the current `prerelease`, `release`, and `mirror` jobs and their
version/tag/R2/attestation logic. The only change is that the artifacts now
include both macOS architectures because both are built automatically on
release commits.

Keep `.github/workflows/macos-intel.yml` as a manual, backfill-only tool for
the case where an already-published release is missing or has a broken Intel
asset. Its `tag`/`publish` inputs and R2 `files.txt` update remain the repair
path; the normal pipeline no longer depends on it. Update its asset mappings
and any script options it shares with the rewritten pipeline, and document
that it is only for backfilling existing releases.

### `make-macosx-app.sh` changes

The script stays per-arch (no lipo). Targeted changes:

- Remove an existing bundle before rebuilding, so stale dylibs cannot survive.
- Validate that the client and renderers contain the requested arch.
- Require `libSDL3.0.dylib` (already required) and `libMoltenVK.dylib`;
  fail with a clear message when either is missing.
- Add both `@executable_path/../Frameworks` and
  `@loader_path/../Frameworks` rpaths to the client and renderer dylibs.
- Copy `SDL3-LICENSE.txt` and `MoltenVK-LICENSE.txt` into
  `Contents/Resources/` when available.
- Read the app version from `PRODUCT_VERSION` in
  `code/qcommon/q_shared.h` first, then fall back to the Makefile/git value.
- Use `MACOSX_VERSION_MIN` (default `11.0`) for `LSMinimumSystemVersion`.
- Keep the existing Homebrew dependency rewrite for local builds, but the CI
  verification step rejects any Homebrew path in release bundles.

### Logging

- `run-name` records the manual OS selection.
- Job names include platform and architecture.
- Every job ends with a `Write summary` step (`if: always()`) that appends
  versions, artifacts, sizes, hashes, and verification results to
  `$GITHUB_STEP_SUMMARY`.
- GitHub's per-job logs are retained automatically; no duplicate raw log
  artifacts are uploaded.
- Build commands use the Makefile's normal output; a future `verbose_logs`
  input can be added if deeper shell tracing is needed.

### Files changed

- `.github/workflows/build.yml` — rewritten.
- `.github/workflows/macos-intel.yml` — kept as backfill-only; update shared
  mappings/options and clarify its purpose.
- `make-macosx-app.sh` — targeted changes above.
- `code/tools/build_release_zips.py` — add macOS x86_64 mapping.
- `code/tools/place_launcher.py` — add macOS x86_64 mapping and select only
  built OSes.
- `README.md` — document the manual selection, both macOS architectures, and
  the backfill role of `macos-intel.yml` in the Spanish and English sections.

## Verification

- `actionlint` on all workflows (including expression checking).
- `shellcheck make-macosx-app.sh`.
- `python3 -m py_compile code/tools/build_release_zips.py
  code/tools/place_launcher.py`.
- Run a manual dispatch with one OS, then two, then all, and confirm the
  expected jobs run, artifacts are produced, and summaries are readable.
  A one-OS run must only fetch and emit that OS's launcher setup package.
- Confirm a PR run produces compile artifacts and ad-hoc signed macOS bundles
  but no release and no notarization submissions.
- Confirm a release/prerelease commit still publishes exactly the expected
  assets, including both macOS zips and both setup packages, with Developer ID
  signatures and notarization.
- Inspect a macOS bundle with `lipo -archs`, `otool -L`, and
  `codesign --verify`.
- Run `actionlint` on `macos-intel.yml` after its mappings are adjusted, and
  confirm a backfill run still updates the R2 listing and the release asset.

## Risks

- Building all OSes on every PR increases CI minutes. Mitigation: FFmpeg
  caches, `fail-fast: false`, cancellation of superseded PR runs, and a
  `timeout-minutes` on every job.
- `macos-15-intel` availability could change. Fallback: cross-compile x86_64
  on `macos-15`, which the Makefile and FFmpeg build already support.
- `windows-2025-vs2026` is a nonstandard runner label. It is currently in use;
  fallback is `windows-2022` with the matching toolset.
- The launcher version fetched from R2 must list the x86_64 setup asset.
  This is already true for the current Intel workflow.
- Forks do not receive signing secrets, so their macOS apps are unsigned and
  not notarized; that is expected.

## Decisions made

- Separate macOS arm64 and x86_64 apps; no Universal 2 in this change.
- Keep current per-arch macOS asset names.
- Manual selection through three default-on booleans.
- Keep `macos-intel.yml` as a manual backfill tool rather than deleting it.
- Build/publish package artifacts on release and manual runs only; validate
  macOS bundles on PRs.
- Developer ID signing and notarization only on release/prerelease pushes;
  ad-hoc signing for PR and manual bundle verification.
- `place_launcher.py` only fetches/emits launcher assets for built OSes.
- Use built-in job logs plus summaries rather than duplicate log artifacts.

## Left to the builder

- Exact step ordering and shell details for each job.
- Whether to add a `verbose_logs` input later.
- Timeout values and cache keys, within the constraints above.
- Whether to keep the legacy `release/` copy rule beyond the current 3.x
  versions.
