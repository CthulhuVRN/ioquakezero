# Build Pipeline Rewrite Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make `.github/workflows/build.yml` build Linux x86_64/arm64, Windows x64/ARM64, and macOS arm64/x86_64 on every push/PR, allow any OS subset in a manual run that publishes by default, and keep partial releases from blocking the platforms that did build.

**Architecture:** A `meta` job owns version, tag, channel, and publish decisions. Platform build jobs run independently with `fail-fast: false`; a `shared-pk3` job packs whatever `libs-*` artifacts exist; two independent macOS bundle jobs consume it; a `package` job runs with `always()` and packages whatever engines exist; the release jobs publish and only advance the launcher pointers when all six engine targets are present.

**Tech Stack:** GitHub Actions, bash, Python 3 (stdlib only), CMake/Ninja, GNU Make, MSVC/MSBuild, macOS `codesign`/`xcrun notarytool`.

**Spec:** `docs/superpowers/specs/2026-12-10-build-pipeline-design.md`

## Global Constraints

- Work on branch `ci/build-pipeline-rewrite`; do not push without the user's approval.
- macOS deployment target is `11.0` (`MACOSX_VERSION_MIN=11.0`).
- MoltenVK is `v1.4.2` with SHA256 `f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e`.
- Runners: Linux `ubuntu-22.04` / `ubuntu-22.04-arm`; Windows `windows-2025-vs2026`; macOS `macos-15` (arm64) / `macos-15-intel` (x86_64).
- The six engine targets are `engine-linux-x86_64`, `engine-linux-arm64`, `engine-windows-x64`, `engine-windows-arm64`, `engine-macos-arm64`, `engine-macos-x86_64`.
- Version comes from `#define PRODUCT_VERSION "..."` in `code/qcommon/q_shared.h`; tag is `v${PRODUCT_VERSION}`.
- Launcher channel is `preview` when the version contains `-`, otherwise `latest`.
- Keep the existing pinned action SHAs, secret names, and `preview`/`production` environments.
- Developer ID signing and notarization only when `needs.meta.outputs.should_publish == 'true'`; every other macOS bundle is ad-hoc signed.
- `iobin.pk3` must contain game modules for both macOS arches plus every other built platform.
- A failed OS/arch must not cancel or block the successful ones; `package` fails only when zero engines exist.
- Manual runs publish by default (`publish: true`); PR runs never publish.
- A partial release publishes GitHub/R2 versioned files but must not advance `launcher/release-latest.json` or `launcher/release-beta.json`.
- Never reintroduce `windows_only`; the three OS booleans replace it.

## Review Focus

- **Partial build failure:** one platform fails, yet `package` and the matching release job still run and publish the successful engines. Pinned by the `always()`/`needs` assertions in Task 15 and the final manual failure simulation.
- **Manual one-OS run:** `place_launcher.py` must not require or emit setup packages for OSes that were not built. Pinned by `asset_keys` tests in Task 1 and the package command in Task 13.
- **Partial release promotion:** `mirror.yml` must keep the previous launcher pointers when the versioned R2 `files.txt` lacks any of the six engine zips, including when GitHub's `release: published` event triggers it. Pinned by the release-completeness tests in Task 4 and the mirror flow in Task 5.
- **Partial reruns:** a second publish for the same tag must add its platforms without dropping the ones already listed. Pinned by the `files.txt` merge command in Task 14.
- **macOS bundle correctness:** the app, renderers, and bundled dylibs contain the requested arch, have no Homebrew runtime paths, and pass `codesign --verify`. Pinned by the bundle verification steps in Tasks 11 and 12.
- **Manual publish tag collision:** publishing from a commit whose `v${PRODUCT_VERSION}` tag already exists elsewhere must fail before uploading assets. Pinned by the tag-check simulation in Task 14.

---

## File Structure

- `code/tools/place_launcher.py` — maps engine dirs to launcher setup packages; gains macOS x86_64 and selective fetching.
- `code/tools/build_release_zips.py` — maps engine dirs to release zips; gains macOS x86_64.
- `code/tools/check_release_files.py` — new; exits 0 only when a versioned R2 `files.txt` lists all six engine zips.
- `code/tools/test_place_launcher.py` — new unit tests.
- `code/tools/test_build_release_zips.py` — new unit tests.
- `code/tools/test_check_release_files.py` — new unit tests.
- `make-macosx-app.sh` — per-arch app bundling and hardening.
- `.github/workflows/build.yml` — rewritten pipeline.
- `.github/workflows/mirror.yml` — completeness-gated launcher pointer update.
- `.github/workflows/macos-intel.yml` — manual backfill workflow, updated for the new tool interfaces.
- `README.md` — manual inputs, partial releases, macOS arches, backfill role.

---

### Task 1: Selective launcher assets and macOS x86_64 mapping

**Files:**
- Modify: `code/tools/place_launcher.py`
- Create: `code/tools/test_place_launcher.py`

**Interfaces:**
- Consumes: existing `ASSETS`, `ENGINES`, `fetch_assets`, `place`, `main`.
- Produces: `asset_keys(engines: str) -> list[str]`; `fetch_assets(stage: str, version: str, keys: list[str] | None = None) -> str`; `place(stage: str, engines: str, text: bytes, keys: list[str] | None = None) -> None`; `ASSETS['macos-x86_64'] = 'ioquakelive-setup-macos-x86_64.zip'`; `ENGINES['macos-x86_64'] = 'engine-macos-x86_64'`.

- [ ] **Step 1: Write the failing tests**

Create `code/tools/test_place_launcher.py`:

```python
import os
import tempfile
import unittest

import place_launcher


class PlaceLauncherTest(unittest.TestCase):
    def test_macos_x86_64_mapping(self):
        self.assertEqual(
            place_launcher.ASSETS['macos-x86_64'],
            'ioquakelive-setup-macos-x86_64.zip',
        )
        self.assertEqual(
            place_launcher.ENGINES['macos-x86_64'],
            'engine-macos-x86_64',
        )

    def test_asset_keys_only_returns_existing_engine_dirs(self):
        with tempfile.TemporaryDirectory() as root:
            os.makedirs(os.path.join(root, 'engine-linux-x86_64'))
            os.makedirs(os.path.join(root, 'engine-macos-x86_64'))
            self.assertCountEqual(
                place_launcher.asset_keys(root),
                ['linux-x86_64', 'macos-x86_64'],
            )


if __name__ == '__main__':
    unittest.main()
```

- [ ] **Step 2: Run the tests and confirm they fail**

Run: `python3 code/tools/test_place_launcher.py -v`
Expected: FAIL with `AttributeError: module 'place_launcher' has no attribute 'asset_keys'` or `KeyError: 'macos-x86_64'`.

- [ ] **Step 3: Implement the mapping and selection**

In `code/tools/place_launcher.py`:

Add to `ASSETS` after `macos-arm64`:

```python
'macos-x86_64': 'ioquakelive-setup-macos-x86_64.zip',
```

Add to `ENGINES` after `macos-arm64`:

```python
'macos-x86_64': 'engine-macos-x86_64',
```

Add this function before `fetch_assets`:

```python
def asset_keys(engines):
    return [key for key in ASSETS
            if os.path.isdir(os.path.join(engines, ENGINES[key]))]
```

Change `fetch_assets` to accept `keys=None`; when `None`, use `list(ASSETS)`. Fetch `[ASSETS[key] for key in keys] + [LICENSE_NAME]` instead of every asset value.

Change `place` to accept `keys=None`; when `None`, use `list(ASSETS)`. Iterate over `for key in keys:` and use `name = ASSETS[key]` instead of `for key, name in ASSETS.items():`.

Change `main()` after `--channel` parsing to:

```python
    keys = asset_keys(args.engines)
    if not keys:
        raise SystemExit(f'no recognised engine directories found under {args.engines}')
```

Then call `fetch_assets(stage, launcher_version(args.version, args.channel), keys)` and `place(stage, args.engines, license_text(stage), keys)`. Replace the final asset loop with:

```python
    for key in keys:
        name = ASSETS[key]
        out = os.path.join(args.output, published(name))
        shutil.move(os.path.join(stage, name), out)
        print(f'  {published(name)} ({os.path.getsize(out)} bytes)')
```

- [ ] **Step 4: Run the tests and confirm they pass**

Run: `python3 code/tools/test_place_launcher.py -v`
Expected: `OK` with 2 tests.

Run: `python3 -m py_compile code/tools/place_launcher.py`
Expected: no output, exit 0.

- [ ] **Step 5: Commit**

```bash
git add code/tools/place_launcher.py code/tools/test_place_launcher.py
git commit -m "herramientas: añadir macOS x86_64 y selección de assets"
```

---

### Task 2: macOS x86_64 release zip mapping

**Files:**
- Modify: `code/tools/build_release_zips.py`
- Create: `code/tools/test_build_release_zips.py`

**Interfaces:**
- Consumes: existing `PLATFORM_OUT`, `LAYER_SHARED`, `build_one`.
- Produces: `PLATFORM_OUT['engine-macos-x86_64'] = 'ioquakelive-macos-x86_64.zip'`; `LAYER_SHARED['engine-macos-x86_64'] = False`.

- [ ] **Step 1: Write the failing test**

Create `code/tools/test_build_release_zips.py`:

```python
import unittest

import build_release_zips


class BuildReleaseZipsTest(unittest.TestCase):
    def test_macos_x86_64_mapping(self):
        self.assertEqual(
            build_release_zips.PLATFORM_OUT['engine-macos-x86_64'],
            'ioquakelive-macos-x86_64.zip',
        )
        self.assertFalse(
            build_release_zips.LAYER_SHARED['engine-macos-x86_64'],
        )


if __name__ == '__main__':
    unittest.main()
```

- [ ] **Step 2: Run the test and confirm it fails**

Run: `python3 code/tools/test_build_release_zips.py -v`
Expected: FAIL with `KeyError: 'engine-macos-x86_64'`.

- [ ] **Step 3: Add the mappings**

In `code/tools/build_release_zips.py`, add to `PLATFORM_OUT`:

```python
'engine-macos-x86_64': 'ioquakelive-macos-x86_64.zip',
```

Add to `LAYER_SHARED`:

```python
'engine-macos-x86_64': False,
```

- [ ] **Step 4: Run the test and confirm it passes**

Run: `python3 code/tools/test_build_release_zips.py -v`
Expected: `OK` with 1 test.

Run: `python3 -m py_compile code/tools/build_release_zips.py`
Expected: no output, exit 0.

- [ ] **Step 5: Commit**

```bash
git add code/tools/build_release_zips.py code/tools/test_build_release_zips.py
git commit -m "herramientas: mapear el zip macOS x86_64"
```

---

### Task 3: Harden `make-macosx-app.sh`

**Files:**
- Modify: `make-macosx-app.sh`
- Modify: `Makefile` (Darwin `LDFLAGS`)

**Plan amendment (review round 1):** `install_name_tool -add_rpath` needs spare Mach-O header space, and ld's default padding is too small once SDL3.pc already contributes an rpath. Add `-Wl,-headerpad_max_install_names` to the Darwin `LDFLAGS` block so both rpaths land; the bundle verification also asserts `LC_RPATH` entries, not only `otool -L` dependencies.

**Interfaces:**
- Consumes: `build/release-darwin-${ARCH}/` with `ioquakelive.${ARCH}`, renderers, `libSDL3.0.dylib`, `libMoltenVK.dylib`, optional `baseq3/pak01.pk3`, optional `MoltenVK-LICENSE.txt`, optional `SDL3-LICENSE.txt`.
- Produces: `build/release-darwin-${ARCH}/ioquakelive.app` with SDL3/MoltenVK in `Contents/Frameworks`, both licenses in `Contents/Resources` when available, and `LSMinimumSystemVersion` set from `MACOSX_VERSION_MIN` (default `11.0`).

- [ ] **Step 1: Install/verify the shell check tools**

Run: `command -v shellcheck >/dev/null || brew install shellcheck`
Expected: `shellcheck` is available.

Run: `bash -n make-macosx-app.sh && shellcheck make-macosx-app.sh`
Expected: the baseline currently reports SC2034 for the unused `BASEDIR`; remove that assignment as part of this task so shellcheck exits 0.

- [ ] **Step 2: Add the static assertions for the new behavior**

Run this check; it must fail before the edits:

```bash
python3 - <<'PY'
from pathlib import Path
s = Path('make-macosx-app.sh').read_text()
for needle in ('require_arch', 'MACOSX_VERSION_MIN', 'SDL3-LICENSE.txt',
               'libMoltenVK.dylib not found', '@loader_path/../Frameworks',
               'PRODUCT_VERSION'):
    assert needle in s, needle
PY
```

Expected: `AssertionError: require_arch`.

- [ ] **Step 3: Implement the hardening**

In `Makefile`, in the Darwin `LDFLAGS` block, add:

```make
  LDFLAGS += -Wl,-headerpad_max_install_names
```

In `make-macosx-app.sh`:

- Remove the unused `BASEDIR="baseq3"` assignment (shellcheck SC2034).
- After the `CLIENT` existence check, add `rm -rf "${BUILT_PRODUCTS_DIR:?}/${WRAPPER_NAME}"` (the `:?` keeps shellcheck SC2115 quiet) and set `MACOSX_VERSION_MIN="${MACOSX_VERSION_MIN:-11.0}"`.
- Add a `require_arch` function near the top:

```bash
require_arch() {
	local file="$1"
	local archs
	archs=$(lipo -archs "$file" 2>/dev/null) || {
		echo "ERROR: cannot read architectures from $file" >&2
		exit 1
	}
	case " $archs " in
		*" $ARCH "*) ;;
		*) echo "ERROR: $file does not contain $ARCH (found: $archs)" >&2; exit 1 ;;
	esac
}
```

- Call `require_arch "${CLIENT}"`, and for each existing renderer before copying it.
- Add `install_name_tool -add_rpath "@loader_path/../Frameworks" "$bin" 2>/dev/null || true` next to the existing `@executable_path/../Frameworks` line in the client/renderer loop.
- Require MoltenVK before bundling it:

```bash
if [ ! -f "${BUILT_PRODUCTS_DIR}/libMoltenVK.dylib" ]; then
	echo "ERROR: libMoltenVK.dylib not found in ${BUILT_PRODUCTS_DIR}." >&2
	echo "       Fetch MoltenVK and place the dylib there before bundling." >&2
	exit 1
fi
```

Keep the existing copy of `MoltenVK-LICENSE.txt` when present.
- Copy the SDL3 license when present, preferring the copy staged next to the binaries and falling back to the submodule:

```bash
if [ -f "${BUILT_PRODUCTS_DIR}/SDL3-LICENSE.txt" ]; then
	cp "${BUILT_PRODUCTS_DIR}/SDL3-LICENSE.txt" "${RESOURCES}/SDL3-LICENSE.txt"
elif [ -f "code/SDL3/LICENSE.txt" ]; then
	cp "code/SDL3/LICENSE.txt" "${RESOURCES}/SDL3-LICENSE.txt"
fi
```

- Replace the version block with:

```bash
VERSION=$(sed -n 's/^#define PRODUCT_VERSION "\(.*\)"/\1/p' code/qcommon/q_shared.h 2>/dev/null | head -1)
[ -z "$VERSION" ] && VERSION=$(grep '^VERSION=' Makefile 2>/dev/null | head -1 | sed 's/^VERSION=//')
[ -z "$VERSION" ] && VERSION=$(git describe --always 2>/dev/null || echo "dev")
```

- Replace the hardcoded `11.0` in `LSMinimumSystemVersion` with `${MACOSX_VERSION_MIN}`.

- [ ] **Step 4: Run the checks**

Run: `bash -n make-macosx-app.sh && shellcheck make-macosx-app.sh`
Expected: exit 0, no output.

Run the static assertions from Step 2 again.
Expected: exit 0.

- [ ] **Step 5: Commit**

```bash
git add make-macosx-app.sh
git commit -m "macos: endurecer el empaquetado de la .app"
```

---

### Task 4: Release completeness checker

**Files:**
- Create: `code/tools/check_release_files.py`
- Create: `code/tools/test_check_release_files.py`

**Interfaces:**
- Produces: `REQUIRED` (tuple of the six engine zip names); `listed_files(text) -> set[str]`; `missing_files(text) -> list[str]`; `main(argv=None) -> int` returning 0 when complete and 1 with `missing: ...` otherwise. Input is a versioned R2 `files.txt` (`<name> <size> <sha256>` per line), because that is the file the launcher consumes.

- [ ] **Step 1: Write the failing tests**

Create `code/tools/test_check_release_files.py`:

```python
import os
import tempfile
import unittest

import check_release_files


class CheckReleaseFilesTest(unittest.TestCase):
    def write(self, text):
        handle = tempfile.NamedTemporaryFile('w', suffix='.txt', delete=False)
        handle.write(text)
        handle.close()
        self.addCleanup(os.unlink, handle.name)
        return handle.name

    def listing(self, names):
        return ''.join(f'{name} 123 abcdef\n' for name in names)

    def test_complete_listing_passes(self):
        text = self.listing(check_release_files.REQUIRED)
        self.assertEqual(check_release_files.missing_files(text), [])
        self.assertEqual(check_release_files.main([self.write(text)]), 0)

    def test_partial_listing_fails(self):
        text = self.listing(['ioquakelive-linux-x86_64.zip'])
        self.assertEqual(len(check_release_files.missing_files(text)), 5)
        self.assertEqual(check_release_files.main([self.write(text)]), 1)

    def test_ignores_extra_files_and_blank_lines(self):
        text = '\n' + self.listing(check_release_files.REQUIRED)
        text += 'ioquakelive-setup-macos.zip 1 x\n\n'
        self.assertEqual(check_release_files.missing_files(text), [])


if __name__ == '__main__':
    unittest.main()
```

- [ ] **Step 2: Run the tests and confirm they fail**

Run: `python3 code/tools/test_check_release_files.py -v`
Expected: FAIL with `ModuleNotFoundError: No module named 'check_release_files'`.

- [ ] **Step 3: Implement the checker**

Create `code/tools/check_release_files.py`:

```python
import argparse
import sys

REQUIRED = (
    'ioquakelive-linux-x86_64.zip',
    'ioquakelive-linux-arm64.zip',
    'ioquakelive-windows-x64.zip',
    'ioquakelive-windows-arm64.zip',
    'ioquakelive-macos-arm64.zip',
    'ioquakelive-macos-x86_64.zip',
)


def listed_files(text):
    names = set()
    for line in text.splitlines():
        parts = line.split()
        if parts:
            names.add(parts[0])
    return names


def missing_files(text):
    names = listed_files(text)
    return [name for name in REQUIRED if name not in names]


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument('files_txt')
    args = parser.parse_args(argv)
    with open(args.files_txt, encoding='utf-8') as handle:
        text = handle.read()
    missing = missing_files(text)
    if missing:
        print('missing: ' + ', '.join(missing))
        return 1
    print('complete')
    return 0


if __name__ == '__main__':
    sys.exit(main())
```

- [ ] **Step 4: Run the tests and confirm they pass**

Run: `python3 code/tools/test_check_release_files.py -v`
Expected: `OK` with 3 tests.

Run: `python3 -m py_compile code/tools/check_release_files.py`
Expected: no output, exit 0.

- [ ] **Step 5: Commit**

```bash
git add code/tools/check_release_files.py code/tools/test_check_release_files.py
git commit -m "herramientas: comprobar listados de release completos"
```

---

### Task 5: Gate the launcher pointers in `mirror.yml`

**Files:**
- Modify: `.github/workflows/mirror.yml`

**Interfaces:**
- Consumes: `code/tools/check_release_files.py`, the versioned R2 `files.txt` for each candidate tag.
- Produces: `release-latest.json` / `release-beta.json` are replaced only when the versioned R2 `files.txt` lists all six engine zips, or when the event is `release: deleted`.

- [ ] **Step 1: Add checkout and event-action context**

Add a checkout step as the first step of the `mirror` job:

```yaml
    - uses: actions/checkout@11d5960a326750d5838078e36cf38b85af677262
      with:
        persist-credentials: false
```

Add `EVENT_ACTION: ${{ github.event.action }}` to the existing `Upload the release data` step env.

- [ ] **Step 2: Fetch to `.new.json` and check before replacing**

In the bash block, replace the direct writes to `release-latest.json` and `release-beta.json` with writes to `release-latest.new.json` and `release-beta.new.json`. Keep the existing tag checks but point them at the `.new.json` files.

The release jobs upload `game-files/` (engine zips plus `files.txt`) to `s3://ioquakelive/v${VERSION}/` before creating the GitHub release, so the versioned R2 `files.txt` is the authoritative completeness signal. Replace the two `aws s3 cp` uploads with:

```bash
        TO_UPLOAD=()
        promote() {
          local json="$1" label="$2" tag final
          tag=$(jq -r 'if type == "array" then .[0].tag_name else .tag_name end' "$json")
          if [ "$EVENT_ACTION" != "deleted" ]; then
            if ! aws s3 cp "s3://ioquakelive/$tag/files.txt" "$json.files.txt" \
                 --endpoint-url "$R2_ENDPOINT" --only-show-errors 2>/dev/null; then
              echo "::warning::$label release $tag has no versioned files.txt; keeping the previous pointer"
              return 0
            fi
            if ! python3 code/tools/check_release_files.py "$json.files.txt"; then
              echo "::warning::$label release $tag is incomplete; keeping the previous pointer"
              return 0
            fi
          fi
          final="${json%.new.json}.json"
          mv "$json" "$final"
          TO_UPLOAD+=("$final")
        }
        promote release-latest.new.json latest
        promote release-beta.new.json beta
        if [ ${#TO_UPLOAD[@]} -gt 0 ]; then
          for f in "${TO_UPLOAD[@]}"; do
            aws s3 cp "$f" "s3://ioquakelive/launcher/$f" \
              --endpoint-url "$R2_ENDPOINT" --content-type application/json \
              --cache-control "max-age=300" --only-show-errors
          done
        fi
```

Keep the `temporada.txt` block unchanged. Before calling `promote`, capture `LATEST_TAG=$(jq -r .tag_name release-latest.new.json)` and `BETA_TAG=$(jq -r '.[0].tag_name' release-beta.new.json)`, then change the final `echo "estable: ..."` line to print `$LATEST_TAG` / `$BETA_TAG`. The `.new.json` files may have been moved by a successful promotion.

- [ ] **Step 3: Validate**

Run: `command -v actionlint >/dev/null || brew install actionlint`
Run: `actionlint -shellcheck= .github/workflows/mirror.yml`
Expected: exit 0.

Run: `python3 code/tools/test_check_release_files.py -v`
Expected: `OK`.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/mirror.yml
git commit -m "ci: no promover releases parciales en el mirror"
```

---

### Task 6: Rewrite `build.yml` — triggers, `meta`, and `validate`

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Produces: `meta` outputs `version`, `tag`, `is_prerelease`, `should_publish`; `validate` fails a manual run with no OS selected.

- [ ] **Step 1: Replace the workflow header and add `meta`/`validate`**

Replace the entire file with this top-level structure and the two jobs. All old jobs are intentionally removed here; later tasks add the new jobs in dependency order.

```yaml
name: Build

run-name: ${{ github.event_name == 'workflow_dispatch' && format('Build manual [linux={0} windows={1} macos={2} publish={3}]', inputs.linux, inputs.windows, inputs.macos, inputs.publish) || format('Build {0}', github.ref_name) }}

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
      publish:
        description: Publish the built assets as a release or prerelease
        type: boolean
        default: true

permissions:
  contents: read

concurrency:
  group: ${{ github.workflow }}-${{ github.ref }}-${{ github.event_name }}
  cancel-in-progress: ${{ github.event_name == 'pull_request' }}

env:
  MOLTENVK_VERSION: v1.4.2
  MOLTENVK_SHA256: f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e

jobs:
  meta:
    name: Version and publish decision
    runs-on: ubuntu-latest
    outputs:
      version: ${{ steps.version.outputs.version }}
      tag: ${{ steps.version.outputs.tag }}
      is_prerelease: ${{ steps.version.outputs.is_prerelease }}
      should_publish: ${{ steps.version.outputs.should_publish }}
    steps:
    - uses: actions/checkout@11d5960a326750d5838078e36cf38b85af677262
      with:
        persist-credentials: false
        fetch-depth: 0
    - name: Read version and decide whether to publish
      id: version
      env:
        MSG: ${{ github.event.head_commit.message }}
        EVENT: ${{ github.event_name }}
        INPUT_PUBLISH: ${{ inputs.publish }}
      run: |
        set -euo pipefail
        VERSION=$(sed -n 's/^#define PRODUCT_VERSION "\(.*\)"/\1/p' code/qcommon/q_shared.h | head -1)
        if [ -z "$VERSION" ]; then
          echo "::error::PRODUCT_VERSION not found in code/qcommon/q_shared.h"
          exit 1
        fi
        TAG="v$VERSION"
        IS_PRE=false
        case "$VERSION" in *-*) IS_PRE=true ;; esac
        SHOULD=false
        if [ "$EVENT" = "workflow_dispatch" ]; then
          if [ "$INPUT_PUBLISH" = "true" ]; then SHOULD=true; fi
        elif [ "$EVENT" = "push" ]; then
          FIRST=$(printf '%s' "$MSG" | head -1)
          case "$FIRST" in
            release:*|prerelease:*)
              EXPECTED=$(printf '%s' "$FIRST" | sed -E 's/^(release|prerelease):[[:space:]]*//; s/[[:space:]]+$//')
              if [ "$EXPECTED" != "$VERSION" ]; then
                echo "::error::commit says '$EXPECTED' but PRODUCT_VERSION is '$VERSION'"
                exit 1
              fi
              SHOULD=true
              ;;
          esac
        fi
        if [ "$SHOULD" = true ]; then
          case "$VERSION" in
            [0-9]*) ;;
            *) echo "::error::cannot publish non-numeric version '$VERSION'"; exit 1 ;;
          esac
        fi
        {
          echo "version=$VERSION"
          echo "tag=$TAG"
          echo "is_prerelease=$IS_PRE"
          echo "should_publish=$SHOULD"
        } >> "$GITHUB_OUTPUT"
    - name: Write summary
      if: always()
      env:
        VERSION: ${{ steps.version.outputs.version }}
        TAG: ${{ steps.version.outputs.tag }}
        IS_PRE: ${{ steps.version.outputs.is_prerelease }}
        SHOULD: ${{ steps.version.outputs.should_publish }}
      run: |
        CHANNEL=latest
        if [ "$IS_PRE" = "true" ]; then CHANNEL=preview; fi
        {
          echo "## Build metadata"
          echo "- Version: \`$VERSION\`"
          echo "- Tag: \`$TAG\`"
          echo "- Channel: \`$CHANNEL\`"
          echo "- Prerelease: \`$IS_PRE\`"
          echo "- Publish: \`$SHOULD\`"
        } >> "$GITHUB_STEP_SUMMARY"

  validate:
    name: Validate manual inputs
    if: github.event_name == 'workflow_dispatch'
    runs-on: ubuntu-latest
    steps:
    - name: Require at least one OS
      if: ${{ !inputs.linux && !inputs.windows && !inputs.macos }}
      run: |
        echo "::error::select at least one of linux, windows, macos"
        exit 1
```

- [ ] **Step 2: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: añadir metadatos y validación al pipeline"
```

---

### Task 7: Add the Linux matrix job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `needs.meta.outputs.should_publish`.
- Produces: `libs-linux-x86_64`, `libs-linux-arm64`, `engine-linux-x86_64`, `engine-linux-arm64`.

- [ ] **Step 1: Recover the existing Linux steps**

Run: `git show c5c39e2:.github/workflows/build.yml | sed -n '/^  linux:/,/^  macos-compile:/p'`
Use those steps as the base; keep the existing dependency list, SDL3 CMake build, FFmpeg cache/build, and `make release` invocation.

- [ ] **Step 2: Add the job**

Add a `linux` job after `validate`:

```yaml
  linux:
    name: Linux ${{ matrix.arch }}
    needs: [meta]
    if: ${{ github.event_name != 'workflow_dispatch' || inputs.linux }}
    runs-on: ${{ matrix.runner }}
    timeout-minutes: 60
    strategy:
      fail-fast: false
      matrix:
        include:
          - arch: x86_64
            runner: ubuntu-22.04
          - arch: arm64
            runner: ubuntu-22.04-arm
    steps:
```

Use the recovered steps, with these changes:

- Official build key `if:` becomes `${{ needs.meta.outputs.should_publish == 'true' }}`.
- Keep `actions/checkout` with `submodules: recursive` and `persist-credentials: false`.
- Keep the existing artifact names `libs-linux-${{ matrix.arch }}` and `engine-linux-${{ matrix.arch }}`.
- Add a verification step before upload:

```yaml
    - name: Verify Linux artifacts
      run: |
        set -euo pipefail
        test -f "build/release-linux-${ARCH}/ioquakelive.${ARCH}"
        test -f "build/release-linux-${ARCH}/libSDL3.so.0"
        test -f staging/libs/cgame${ARCH}.so
        test -f staging/libs/qagame${ARCH}.so
        test -f staging/libs/ui${ARCH}.so
        sha256sum staging/engine/* staging/libs/*
      env:
        ARCH: ${{ matrix.arch }}
```

- Add a `Write summary` step with `if: always()` that lists `staging/engine` and `staging/libs` with `ls -lh` and `sha256sum`.

- [ ] **Step 3: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: añadir el job matricial de Linux"
```

---

### Task 8: Add the Windows matrix job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `needs.meta.outputs.should_publish`.
- Produces: `libs-windows-x64`, `libs-windows-arm64`, `engine-windows-x64`, `engine-windows-arm64`.

- [ ] **Step 1: Recover the existing Windows steps**

Run: `git show c5c39e2:.github/workflows/build.yml | sed -n '/^  windows:/,/^  package:/p'`
Reuse the MSBuild setup, SDL3 ARM64 build, NASM install, FFmpeg cache/build, solution build, and staging steps.

- [ ] **Step 2: Add the job**

Add a `windows` job after `linux`:

```yaml
  windows:
    name: Windows ${{ matrix.platform }}
    needs: [meta]
    if: ${{ github.event_name != 'workflow_dispatch' || inputs.windows }}
    runs-on: windows-2025-vs2026
    timeout-minutes: 60
    strategy:
      fail-fast: false
      matrix:
        include:
          - platform: x64
            dir: x64
            arch: x86_64
          - platform: ARM64
            dir: arm64
            arch: arm64
    steps:
```

Changes from the old job:

- Remove the `fromJSON(... windows_only ...)` matrix expression; always use the two-entry matrix above.
- Official build key `if:` becomes `${{ needs.meta.outputs.should_publish == 'true' }}`.
- Keep `actions/checkout` with `submodules: recursive` and `persist-credentials: false`.
- Keep `libs-windows-${{ matrix.dir }}` and `engine-windows-${{ matrix.dir }}`.
- Add a verification step before upload:

```yaml
    - name: Verify Windows artifacts
      shell: pwsh
      run: |
        if (-not (Test-Path "staging/engine/SDL3.dll")) { throw "SDL3.dll missing" }
        Get-ChildItem staging/engine, staging/libs | ForEach-Object {
          "{0} {1}" -f $_.Name, $_.Length
        }
```

- Add a `Write summary` step with `if: always()` listing the staged files.

- [ ] **Step 3: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: añadir el job matricial de Windows"
```

---

### Task 9: Add the two macOS compile jobs

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `needs.meta.outputs.should_publish`.
- Produces: `libs-macos-arm64` / `raw-macos-arm64` and `libs-macos-x86_64` / `raw-macos-x86_64`. Each raw artifact contains `ioquakelive.<arch>`, all three renderers, and `libSDL3.0.dylib`.

- [ ] **Step 1: Recover the existing macOS steps**

Run: `git show c5c39e2:.github/workflows/build.yml | sed -n '/^  macos-compile:/,/^  macos-bundle:/p'`
Run: `git show c5c39e2:.github/workflows/macos-intel.yml | sed -n '/^  build:/,/^  publish:/p'`
Use the arm64 steps for `macos-arm64` and the Intel steps for `macos-x86_64`.

- [ ] **Step 2: Add `macos-arm64` and `macos-x86_64`**

Both jobs use:

```yaml
    needs: [meta]
    if: ${{ github.event_name != 'workflow_dispatch' || inputs.macos }}
    timeout-minutes: 90
```

Add `macos-arm64` with `runs-on: macos-15` and `macos-x86_64` with `runs-on: macos-15-intel`.

For each job:

- Official build key `if:` is `${{ needs.meta.outputs.should_publish == 'true' }}`.
- Install only `pkgconf` (`command -v pkgconf >/dev/null || brew install pkgconf`).
- Build SDL3 with `-DCMAKE_OSX_ARCHITECTURES=<arch>` and `-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0`; set the install name to `@rpath/libSDL3.0.dylib`; ad-hoc sign it.
- FFmpeg cache path is `code/libs/ffmpeg/darwin-<arch>` and the key is `ffmpeg-darwin-<arch>-...`.
- Compile with `make release USE_LOCAL_HEADERS=0 ARCH=<arch> MACOSX_VERSION_MIN=11.0 -j$(sysctl -n hw.logicalcpu)`.
- Sign `cgame<arch>.dylib`, `qagame<arch>.dylib`, and `ui<arch>.dylib` only when `needs.meta.outputs.should_publish == 'true'` and the certificate secret is non-empty.
- Stage `libs-macos-<arch>` with those three dylibs.
- Copy `libSDL3.0.dylib` and `code/SDL3/LICENSE.txt` into `build/release-darwin-<arch>/` as `libSDL3.0.dylib` and `SDL3-LICENSE.txt`, then stage `staging/engine-raw/raw-macos-<arch>.tar` containing `ioquakelive.<arch>`, `opengl2<arch>.dylib`, `opengl1<arch>.dylib`, `vulkan<arch>.dylib`, `libSDL3.0.dylib`, and `SDL3-LICENSE.txt`.
- Upload `staging/engine-raw/` as artifact `raw-macos-<arch>` with 2-day retention.
- Add verification:

```yaml
    - name: Verify macOS build
      run: |
        set -euo pipefail
        for f in "build/release-darwin-${ARCH}/ioquakelive.${ARCH}" \
                 "build/release-darwin-${ARCH}/opengl2${ARCH}.dylib" \
                 "build/release-darwin-${ARCH}/opengl1${ARCH}.dylib" \
                 "build/release-darwin-${ARCH}/vulkan${ARCH}.dylib" \
                 "build/release-darwin-${ARCH}/libSDL3.0.dylib"; do
          test -f "$f"
          lipo -archs "$f" | grep -qw "$ARCH"
        done
        otool -L "build/release-darwin-${ARCH}/ioquakelive.${ARCH}" | grep -q '@rpath/libSDL3.0.dylib'
        shasum -a 256 build/release-darwin-${ARCH}/ioquakelive.${ARCH}
      env:
        ARCH: arm64
```

Use `ARCH: arm64` in `macos-arm64` and `ARCH: x86_64` in `macos-x86_64`, set once in each job's `env:` block so every step can use `$ARCH`.

- Add a `Write summary` step with `if: always()` printing the arch and hashes.

- [ ] **Step 3: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: añadir los jobs de compilación macOS por arquitectura"
```

---

### Task 10: Add the shared pk3 job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: all `libs-*` artifacts.
- Produces: `iobin-pk3` and `pak01-pk3` artifacts, consumed by both macOS bundle jobs and the package job.

- [ ] **Step 1: Add the job**

Add after the macOS compile jobs:

```yaml
  shared-pk3:
    name: Shared pk3
    needs: [meta, linux, windows, macos-arm64, macos-x86_64]
    if: ${{ always() && !cancelled() && needs.meta.result == 'success' }}
    runs-on: ubuntu-latest
    timeout-minutes: 20
    steps:
    - uses: actions/checkout@11d5960a326750d5838078e36cf38b85af677262
      with:
        persist-credentials: false
    - uses: actions/setup-python@a26af69be951a213d495a4c3e4e4022e16d87065
      with:
        python-version: '3.x'
    - name: Download game libraries
      uses: actions/download-artifact@d3f86a106a0bac45b974a628896c90dbdf5c8093
      with:
        pattern: libs-*
        path: iobin-stage
        merge-multiple: true
    - name: Require at least one library
      run: |
        find iobin-stage -type f | head -1 | grep -q . || {
          echo "::error::no libs-* artifacts were produced"
          exit 1
        }
    - name: Build iobin.pk3 and pak01.pk3
      run: |
        mkdir -p shared/baseq3
        python3 code/tools/make_deterministic_pk3.py \
          --input iobin-stage \
          --output shared/baseq3/iobin.pk3
        python3 code/tools/make_deterministic_pk3.py \
          --input content/pak01 \
          --output shared/baseq3/pak01.pk3
        sha256sum shared/baseq3/iobin.pk3 shared/baseq3/pak01.pk3
    - uses: actions/upload-artifact@ea165f8d65b6e75b540449e92b4886f43607fa02
      with:
        name: iobin-pk3
        path: shared/baseq3/iobin.pk3
        retention-days: 2
    - uses: actions/upload-artifact@ea165f8d65b6e75b540449e92b4886f43607fa02
      with:
        name: pak01-pk3
        path: shared/baseq3/pak01.pk3
        retention-days: 2
    - name: Write summary
      if: always()
      run: |
        {
          echo "## Shared pk3"
          echo '```'
          ls -lh shared/baseq3 2>/dev/null || true
          sha256sum shared/baseq3/*.pk3 2>/dev/null || true
          echo '```'
        } >> "$GITHUB_STEP_SUMMARY"
```

If `actions/download-artifact` fails when no `libs-*` artifacts exist, add `continue-on-error: true` to the download step; the `Require at least one library` step then produces the actionable error.

- [ ] **Step 2: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: separar la construcción de los pk3 compartidos"
```

---

### Task 11: Add the macOS arm64 bundle job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `raw-macos-arm64`, `iobin-pk3`, `pak01-pk3`, `needs.meta.outputs.should_publish`.
- Produces: `engine-macos-arm64` containing `ioquakelive.app.tar` with both pk3s inside the `.app`.

- [ ] **Step 1: Add the job**

Add after `shared-pk3`:

```yaml
  macos-bundle-arm64:
    name: macOS arm64 bundle
    needs: [meta, shared-pk3, macos-arm64]
    if: ${{ always() && !cancelled() && needs.shared-pk3.result == 'success' && needs.macos-arm64.result == 'success' }}
    runs-on: macos-15
    timeout-minutes: 45
    steps:
```

Use these steps:

- Checkout with `persist-credentials: false` (no submodules needed).
- Setup Python 3.
- Download the `raw-macos-arm64` artifact and unpack `raw-macos-arm64/raw-macos-arm64.tar` into `build/release-darwin-arm64`.
- Download `iobin-pk3` and `pak01-pk3` into `shared/baseq3`, then `cp shared/baseq3/*.pk3 build/release-darwin-arm64/baseq3/`.
- Fetch MoltenVK with the global `MOLTENVK_VERSION`/`MOLTENVK_SHA256`; extract `libMoltenVK.dylib` and `LICENSE`; copy them to `build/release-darwin-arm64/` as `libMoltenVK.dylib` and `MoltenVK-LICENSE.txt`.
- Import the certificate only when `needs.meta.outputs.should_publish == 'true'` and `MACOS_CERTIFICATE_P12` is non-empty.
- Run `PREBUILT_IOBIN_PK3="$GITHUB_WORKSPACE/shared/baseq3/iobin.pk3" ./make-macosx-app.sh release arm64`.
- Sign **before** verification, because `make-macosx-app.sh` runs `install_name_tool`, which invalidates the linker's ad-hoc signatures:
  - When publishing and the certificate exists, use the current nested-signing logic from `c5c39e2:.github/workflows/build.yml` with `APP=build/release-darwin-arm64/ioquakelive.app`.
  - Otherwise ad-hoc sign every Mach-O file and the app:

```bash
APP=build/release-darwin-arm64/ioquakelive.app
find "$APP" -type f \( -name '*.dylib' -o -name '*.so' \) -print0 |
  while IFS= read -r -d '' lib; do codesign --force --sign - "$lib"; done
find "$APP/Contents/MacOS" -type f -print0 |
  while IFS= read -r -d '' bin; do
    if file "$bin" | grep -q 'Mach-O'; then codesign --force --sign - "$bin"; fi
  done
codesign --force --sign - "$APP"
```

- Verify the signed bundle:

```bash
set -euo pipefail
APP=build/release-darwin-arm64/ioquakelive.app
codesign --verify --strict --verbose=2 "$APP"
for f in "$APP/Contents/Resources/baseq3/iobin.pk3" \
         "$APP/Contents/Resources/baseq3/pak01.pk3" \
         "$APP/Contents/Frameworks/libSDL3.0.dylib" \
         "$APP/Contents/Frameworks/libMoltenVK.dylib"; do
  test -f "$f"
done
while IFS= read -r -d '' f; do
  case "$(file -b "$f")" in *Mach-O*) ;; *) continue ;; esac
  lipo -archs "$f" | grep -qw arm64
  if otool -L "$f" | grep -E '/opt/homebrew|/usr/local'; then
    echo "::error::$f has a Homebrew dependency"; exit 1
  fi
  case "$f" in
    "$APP/Contents/MacOS/"*)
      otool -l "$f" | grep -q '@executable_path/../Frameworks' \
        || { echo "::error::$f is missing the @executable_path rpath"; exit 1; }
      otool -l "$f" | grep -q '@loader_path/../Frameworks' \
        || { echo "::error::$f is missing the @loader_path rpath"; exit 1; }
      ;;
  esac
done < <(find "$APP" -type f -print0)
shasum -a 256 "$APP/Contents/MacOS/ioquakelive"
IOQUAKELIVE_LAUNCHER=1 "$APP/Contents/MacOS/ioquakelive" --version | tee version.txt
grep -q "${{ needs.meta.outputs.version }}" version.txt
```

- When publishing and the certificate exists, notarize and staple with the current `notarytool submit --wait`, log-printing, and `stapler staple` logic from `c5c39e2:.github/workflows/build.yml` with `APP=build/release-darwin-arm64/ioquakelive.app`.

- Stage and verify the tar:

```bash
mkdir -p staging/engine
tar -C build/release-darwin-arm64 -cf staging/engine/ioquakelive.app.tar ioquakelive.app
for pk3 in iobin.pk3 pak01.pk3; do
  tar -tf staging/engine/ioquakelive.app.tar \
    "ioquakelive.app/Contents/Resources/baseq3/$pk3" >/dev/null
done
```

- Upload `engine-macos-arm64` from `staging/engine/` with 2-day retention.
- Add a `Write summary` step with `if: always()` printing `lipo -info`, the dependency check result, size, SHA256, and signing mode.

- [ ] **Step 2: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: empaquetar la app macOS arm64"
```

---

### Task 12: Add the macOS x86_64 bundle job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `raw-macos-x86_64`, `iobin-pk3`, `pak01-pk3`, `needs.meta.outputs.should_publish`.
- Produces: `engine-macos-x86_64` containing `ioquakelive.app.tar` with both pk3s inside the `.app`.

- [ ] **Step 1: Duplicate the arm64 bundle job for Intel**

Copy the `macos-bundle-arm64` job to `macos-bundle-x86_64` and change:

- `name: macOS x86_64 bundle`
- `needs: [meta, shared-pk3, macos-x86_64]`
- `if: ... needs.macos-x86_64.result == 'success'`
- `runs-on: macos-15-intel`
- `raw-macos-x86_64`
- `build/release-darwin-x86_64`
- `./make-macosx-app.sh release x86_64`
- All renderer names end in `x86_64`
- `lipo -archs ... | grep -qw x86_64`
- Artifact name `engine-macos-x86_64`

Keep the same MoltenVK, signing/notarization, verification, tar, and summary steps.

- [ ] **Step 2: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: empaquetar la app macOS x86_64"
```

---

### Task 13: Add the package job

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `engine-*`, `iobin-pk3`/`pak01-pk3` (or `libs-*` fallback), `needs.meta.outputs.version`, `needs.meta.outputs.is_prerelease`.
- Produces: `release-zips` and `game-files` artifacts; outputs `complete`, `built`, and `missing` (comma-separated engine names).

- [ ] **Step 1: Add the job**

Add after the bundle jobs:

```yaml
  package:
    name: Package release artifacts
    needs: [meta, validate, linux, windows, macos-arm64, macos-x86_64, shared-pk3, macos-bundle-arm64, macos-bundle-x86_64]
    if: ${{ always() && !cancelled() && needs.meta.result == 'success' && needs.validate.result != 'failure' && (github.event_name == 'workflow_dispatch' || (github.event_name == 'push' && (startsWith(github.event.head_commit.message, 'release:') || startsWith(github.event.head_commit.message, 'prerelease:')))) }}
    runs-on: ubuntu-latest
    timeout-minutes: 30
    outputs:
      complete: ${{ steps.status.outputs.complete }}
      built: ${{ steps.status.outputs.built }}
      missing: ${{ steps.status.outputs.missing }}
    steps:
```

Steps:

- Checkout and setup Python 3.
- Download engine artifacts with `continue-on-error: true`:

```yaml
    - name: Download engine artifacts
      continue-on-error: true
      uses: actions/download-artifact@d3f86a106a0bac45b974a628896c90dbdf5c8093
      with:
        pattern: engine-*
        path: engines
```

- Require at least one engine:

```yaml
    - name: Require at least one engine
      run: |
        find engines -mindepth 1 -maxdepth 1 -type d | grep -q . || {
          echo "::error::no engine artifacts were produced"
          exit 1
        }
```

- Unpack every `.tar` next to where it was downloaded:

```yaml
    - name: Unpack engine tarballs
      run: |
        set -euo pipefail
        while IFS= read -r -d '' tar; do
          tar -xf "$tar" -C "$(dirname "$tar")"
          rm "$tar"
        done < <(find engines -name '*.tar' -print0)
        find engines -maxdepth 2 -type f | sort
```

- Download shared pk3s when `shared-pk3` succeeded:

```yaml
    - name: Download shared pk3s
      if: ${{ needs.shared-pk3.result == 'success' }}
      uses: actions/download-artifact@d3f86a106a0bac45b974a628896c90dbdf5c8093
      with:
        pattern: '*-pk3'
        path: shared/baseq3
        merge-multiple: true
```

- Rebuild them when it failed:

```yaml
    - name: Download libs for the pk3 fallback
      if: ${{ needs.shared-pk3.result != 'success' }}
      uses: actions/download-artifact@d3f86a106a0bac45b974a628896c90dbdf5c8093
      with:
        pattern: libs-*
        path: iobin-stage
        merge-multiple: true
    - name: Rebuild the shared pk3s
      if: ${{ needs.shared-pk3.result != 'success' }}
      run: |
        mkdir -p shared/baseq3
        python3 code/tools/make_deterministic_pk3.py \
          --input iobin-stage --output shared/baseq3/iobin.pk3
        python3 code/tools/make_deterministic_pk3.py \
          --input content/pak01 --output shared/baseq3/pak01.pk3
```

- Verify the pk3s exist:

```yaml
    - name: Verify shared pk3s
      run: |
        test -f shared/baseq3/iobin.pk3
        test -f shared/baseq3/pak01.pk3
        sha256sum shared/baseq3/*.pk3
```

- Place the launcher:

```yaml
    - name: Place the launcher
      env:
        VERSION: ${{ needs.meta.outputs.version }}
        IS_PRE: ${{ needs.meta.outputs.is_prerelease }}
      run: |
        CHANNEL=latest
        if [ "$IS_PRE" = "true" ]; then CHANNEL=preview; fi
        python code/tools/place_launcher.py \
          --engines engines \
          --output release \
          --version "$VERSION" \
          --channel "$CHANNEL"
```

- Build the release zips:

```yaml
    - name: Build per-platform release zips
      env:
        VERSION: ${{ needs.meta.outputs.version }}
      run: |
        python code/tools/build_release_zips.py \
          --shared shared \
          --engines engines \
          --output files \
          --version "$VERSION"
        (cd files && for f in *.zip; do
          echo "$f $(stat -c%s "$f") $(sha256sum "$f" | cut -d' ' -f1)"
        done > files.txt)
        case "$VERSION" in
          3.0.0|3.0.0-*|3.0.1) cp files/*.zip release/ ;;
        esac
        ls -la release/ files/
        cat files/files.txt
        sha256sum release/*
```

- Compute completeness:

```yaml
    - name: Compute built and missing platforms
      id: status
      run: |
        set -euo pipefail
        ALL="engine-linux-x86_64 engine-linux-arm64 engine-windows-x64 engine-windows-arm64 engine-macos-arm64 engine-macos-x86_64"
        BUILT_RAW=""
        MISSING_RAW=""
        for e in $ALL; do
          if [ -d "engines/$e" ]; then
            BUILT_RAW="$BUILT_RAW $e"
          else
            MISSING_RAW="$MISSING_RAW $e"
          fi
        done
        BUILT=$(printf '%s' "$BUILT_RAW" | sed 's/^ *//; s/ /, /g')
        MISSING=$(printf '%s' "$MISSING_RAW" | sed 's/^ *//; s/ /, /g')
        if [ -z "$MISSING" ]; then
          echo "complete=true" >> "$GITHUB_OUTPUT"
        else
          echo "complete=false" >> "$GITHUB_OUTPUT"
        fi
        echo "built=$BUILT" >> "$GITHUB_OUTPUT"
        echo "missing=$MISSING" >> "$GITHUB_OUTPUT"
        [ -z "$MISSING" ] || echo "::warning::missing engines: $MISSING"
```

- Upload `release-zips` from `release/` and `game-files` from `files/`, both 2-day retention.
- Add a `Write summary` step with `if: always()`: list each zip's size and SHA256, plus the `built` and `missing` outputs.

- [ ] **Step 2: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: empaquetar los artefactos disponibles"
```

---

### Task 14: Add the release and mirror jobs

**Files:**
- Modify: `.github/workflows/build.yml`

**Interfaces:**
- Consumes: `needs.meta` outputs, `needs.package.outputs.complete` / `built` / `missing`, `release-zips`, `game-files`.
- Produces: prerelease/release on GitHub and R2 versioned files; `mirror` only when `complete == 'true'`.

- [ ] **Step 1: Add `prerelease`, `release`, and `mirror`**

Add after `package`. Use the current `prerelease`/`release` steps from `git show c5c39e2:.github/workflows/build.yml` as the base, with these changes:

- `needs: [meta, package]`
- Set the environment URL to `${{ github.server_url }}/${{ github.repository }}/releases/tag/${{ needs.meta.outputs.tag }}` (never reference the removed `steps.version`).
- Keep the checkout step with its default credentials so the tag push in the next step works.
- `prerelease` `if:` is:

```yaml
    if: ${{ needs.meta.outputs.should_publish == 'true' && needs.package.result == 'success' && needs.meta.outputs.is_prerelease == 'true' }}
```

- `release` `if:` is the same with `== 'false'`.
- Delete the "Extract version from commit message" step; use `needs.meta.outputs.version` and `needs.meta.outputs.tag`.
- Replace the `git tag` step with a remote-aware check:

```yaml
    - name: Ensure the tag points at this commit
      env:
        TAG: ${{ needs.meta.outputs.tag }}
      run: |
        set -euo pipefail
        HEAD_SHA=$(git rev-parse HEAD)
        REMOTE_SHA=$(git ls-remote --tags origin "refs/tags/$TAG^{}" | awk '{print $1}')
        if [ -z "$REMOTE_SHA" ]; then
          REMOTE_SHA=$(git ls-remote --tags origin "refs/tags/$TAG" | awk '{print $1}')
        fi
        if [ -n "$REMOTE_SHA" ]; then
          if [ "$REMOTE_SHA" != "$HEAD_SHA" ]; then
            echo "::error::tag $TAG already exists at $REMOTE_SHA, not $HEAD_SHA"
            exit 1
          fi
          echo "tag $TAG already points at HEAD"
        else
          git tag "$TAG" "$HEAD_SHA"
          git push origin "$TAG"
        fi
```

- Replace the recursive `aws s3 cp game-files/ ...` with per-file zip uploads plus a merge of `files.txt` against the existing versioned listing, so a later partial run adds its platforms instead of dropping the earlier ones:

```bash
        DEST="s3://ioquakelive/v${VERSION}"
        for f in game-files/*.zip; do
          aws s3 cp "$f" "$DEST/$(basename "$f")" \
            --endpoint-url "$R2_ENDPOINT" --only-show-errors
        done
        if aws s3 cp "$DEST/files.txt" files-existing.txt \
             --endpoint-url "$R2_ENDPOINT" --only-show-errors 2> files-existing.err; then
          :
        elif grep -qE '404|NoSuchKey|Not Found' files-existing.err; then
          : > files-existing.txt
        else
          cat files-existing.err >&2
          echo "::error::could not read the existing $DEST/files.txt"
          exit 1
        fi
        { cat game-files/files.txt files-existing.txt; } \
          | LC_ALL=C sort -s -k1,1 | awk '!seen[$1]++' > files-merged.txt
        aws s3 cp files-merged.txt "$DEST/files.txt" \
          --endpoint-url "$R2_ENDPOINT" --content-type text/plain --only-show-errors
```

The new line wins because it is placed first, the sort is stable, and `awk` keeps the first occurrence of each file name.

- Keep the `content/videos/` sync and attestation steps unchanged.
- Add `body` to the release action with the platform summary. The pinned action prepends `body` to generated notes.

```yaml
        body: |
          **Platforms built in this run:** ${{ needs.package.outputs.built || 'none' }}
          **Platforms not built in this run:** ${{ needs.package.outputs.missing || 'none' }}
```

- For `release`, keep `generate_release_notes: true`; for `prerelease`, keep the `(experimental)` name and `prerelease: true`.
- Add `mirror`:

```yaml
  mirror:
    name: Mirror the release data
    needs: [package, prerelease, release]
    if: ${{ always() && !cancelled() && needs.package.result == 'success' && needs.package.outputs.complete == 'true' && (needs.prerelease.result == 'success' || needs.release.result == 'success') }}
    permissions:
      contents: read
    uses: ./.github/workflows/mirror.yml
    secrets: inherit
```

- [ ] **Step 2: Test the tag check locally**

Run this in a temporary repository to confirm the logic:

```bash
set -e
d=$(mktemp -d)
cd "$d"
git init -q
git config user.email test@example.com
git config user.name test
git commit -q --allow-empty -m one
git tag v9.9.9
git commit -q --allow-empty -m two
HEAD_SHA=$(git rev-parse HEAD)
REMOTE_SHA=$(git rev-parse v9.9.9)
test "$REMOTE_SHA" != "$HEAD_SHA"
```

Expected: the final `test` exits 0, proving the collision branch detects a tag at another commit.

- [ ] **Step 3: Validate**

Run: `actionlint -shellcheck= .github/workflows/build.yml`
Expected: exit 0.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/build.yml
git commit -m "ci: publicar releases parciales y condicionar el mirror"
```

---

### Task 15: Final workflow audit

**Files:**
- Modify: `.github/workflows/build.yml` (only if the audit finds a problem)

**Interfaces:**
- Consumes: everything above.
- Produces: a workflow that passes the local checks.

- [ ] **Step 1: Run the static assertions**

```bash
grep -R "windows_only" .github/workflows && exit 1 || true
grep -q "always()" .github/workflows/build.yml
grep -q "needs.package.outputs.complete == 'true'" .github/workflows/build.yml
grep -q "engine-macos-x86_64" code/tools/build_release_zips.py
grep -q "macos-x86_64" code/tools/place_launcher.py
grep -q "check_release_files.py" .github/workflows/mirror.yml
grep -q "files-merged.txt" .github/workflows/build.yml
grep -q "needs.validate.result != 'failure'" .github/workflows/build.yml
```

Expected: no `windows_only` matches; the other greps succeed.

- [ ] **Step 2: Run the full local check set**

```bash
actionlint -shellcheck= .github/workflows/build.yml .github/workflows/mirror.yml .github/workflows/macos-intel.yml
shellcheck make-macosx-app.sh
python3 code/tools/test_place_launcher.py -v
python3 code/tools/test_build_release_zips.py -v
python3 code/tools/test_check_release_files.py -v
python3 -m py_compile code/tools/place_launcher.py code/tools/build_release_zips.py code/tools/check_release_files.py
bash -n make-macosx-app.sh
git diff --check
```

Expected: all exit 0.

- [ ] **Step 3: Commit any fixes**

```bash
git add -A
git commit -m "ci: verificar el pipeline multi-OS" || true
```

- [ ] **Step 4: Handoff**

Do not push. Report the branch name, the commit range, and the manual checks the user must run on GitHub:

1. `workflow_dispatch` with only Linux and `publish: false`.
2. `workflow_dispatch` with only Linux and `publish: true`; confirm a partial release appears and the launcher pointers do not advance.
3. `workflow_dispatch` with all OSes and `publish: true`; confirm both macOS zips and all other assets.
4. A `release:`/`prerelease:` push; confirm the same full release path.
5. On a throwaway branch, break one build step and confirm the other engines still package and publish, and the partial release is not mirrored.
6. Publish only Linux, then only Windows for the same version, and confirm the R2 `v${PRODUCT_VERSION}/files.txt` lists both platforms.

---

### Task 16: Update the Intel backfill workflow

**Files:**
- Modify: `.github/workflows/macos-intel.yml`

**Interfaces:**
- Consumes: `place_launcher.py` with `keys` arguments and the global macOS x86_64 mappings.
- Produces: the same backfill assets as before, using the shared tool.

- [ ] **Step 1: Simplify the inline Python**

Replace the `place_launcher.ASSETS = ...` / `ENGINES = ...` overrides and the two calls with:

```python
        channel = 'preview' if '-' in os.environ['VERSION'] else 'latest'
        keys = ['macos-x86_64']
        stage = 'stage'
        place_launcher.fetch_assets(
            stage,
            place_launcher.launcher_version(os.environ['VERSION'], channel),
            keys,
        )
        place_launcher.place(
            stage,
            'engines',
            place_launcher.license_text(stage),
            keys,
        )
        os.replace(
            'stage/ioquakelive-setup-macos-x86_64.zip',
            'out/ioquakezero-setup-macos-x86_64.zip',
        )
```

Keep the `build_release_zips.build_one(...)` call and the `engine-macos-x86_64` directory.

- [ ] **Step 2: Clarify the workflow purpose**

Update the workflow `name` to `macOS Intel backfill` and add a top comment:

```yaml
# Manual repair tool for an already-published release that is missing a
# working macOS x86_64 asset. The normal release path is build.yml.
```

- [ ] **Step 3: Validate**

Run: `actionlint -shellcheck= .github/workflows/macos-intel.yml`
Expected: exit 0.

- [ ] **Step 4: Commit**

```bash
git add .github/workflows/macos-intel.yml
git commit -m "ci: adaptar el backfill de macOS Intel"
```

---

### Task 17: Update the README

**Files:**
- Modify: `README.md`

**Interfaces:**
- Consumes: the final workflow input names and asset names.
- Produces: Spanish and English documentation of the new behavior.

- [ ] **Step 1: Update the build/CI sections**

In both the Spanish and English sections:

- Document the automatic push/PR builds for Linux x86_64/arm64, Windows x64/ARM64, and macOS arm64/x86_64.
- Document the manual inputs `linux`, `windows`, `macos`, and `publish` (all default on).
- State that a manual run with at least one engine publishes at `v${PRODUCT_VERSION}`.
- State that a failed platform does not block the others and that partial releases do not advance the launcher pointers.
- State that a later publish for the same version adds the new platforms without removing the ones already listed.
- Document the macOS asset names `ioquakelive-macos-arm64.zip` and `ioquakelive-macos-x86_64.zip`.
- Describe `macos-intel.yml` as a manual backfill tool, not the normal path.
- Remove any `windows_only` references.

- [ ] **Step 2: Check for stale references**

Run: `grep -n "windows_only\|macos-intel" README.md`
Expected: only the intentional backfill description remains; no `windows_only`.

- [ ] **Step 3: Commit**

```bash
git add README.md
git commit -m "docs: documentar el pipeline multi-OS"
```

---

## Self-Review

**Spec coverage:**

- All-OS push/PR builds: Tasks 7, 8, 9.
- Manual OS selection and publish toggle: Task 6, plus Tasks 7-9 conditions.
- Partial builds publish: Tasks 10, 13, 14.
- macOS per-arch apps with SDL3/MoltenVK: Tasks 3, 9, 11, 12.
- Shared pk3 before bundles: Tasks 10-12.
- Independent macOS bundles: Tasks 11-12.
- Package fallback and completeness outputs: Task 13.
- Release/tag/channel logic: Tasks 6, 14.
- Mirror completeness gate: Tasks 4, 5, 14.
- Intel backfill: Task 16.
- Documentation: Task 17.
- Verification: Task 15.

**Step scan:** Each step has an output or a check. The workflow tasks use `actionlint`; the script task uses `bash -n`, `shellcheck`, and static assertions; the Python tasks use `unittest`. The tag check has a local temp-repo test.

**Type consistency:** `asset_keys` returns a list of keys; `fetch_assets`/`place` accept `keys`; `check_release_files.missing_files` returns a list used by `main`; `package` outputs `complete`/`built`/`missing` consumed by `mirror` and the release body.

**Review Focus mapping:**

- Partial build failure → Task 15 static assertions + final manual failure simulation.
- Manual one-OS run → Task 1 `asset_keys` test + Task 13 `place_launcher` command.
- Partial release promotion → Tasks 4-5 tests + Task 14 `complete` condition.
- Partial reruns → Task 14 `files.txt` merge + handoff check 6.
- macOS bundle correctness → Tasks 11-12 verification steps.
- Manual tag collision → Task 14 temp-repo test.

**Proportion:** The plan is detailed where the workflow expressions and tool interfaces are easy to get wrong; it references the existing workflow steps for mechanical reuse instead of repeating them.
