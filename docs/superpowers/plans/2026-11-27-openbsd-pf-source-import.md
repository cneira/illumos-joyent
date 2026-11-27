# OpenBSD PF Source Import Implementation Plan

**Goal:** Import the OpenBSD 8.0 PF source and make future GitHub revision updates reproducible and reviewable.

**Architecture:** Keep unchanged upstream files under `usr/src/contrib/openbsd-pf/src`, with their OpenBSD paths intact. A Python tool imports allowlisted paths from an explicit Git commit into a staged directory and records a per-file hash manifest. All illumos adaptations go outside that vendor tree.

**Tech Stack:** Git, Python 3 standard library, OpenBSD 8.0 PF source.

**Spec:** `docs/superpowers/specs/2026-11-27-openbsd-pf-illumos-design.md`

## Constraints

- Initial revision: `0b99bfba869de6969e553e5ab38fbb88fdd0f317` from `https://github.com/openbsd/src`.
- Imported files remain byte-identical to upstream.
- The tool must not rewrite a vendor tree whose contents differ from its lock manifest.
- An import selects a complete Git commit, never a moving branch name.
- OpenBSD PF manuals and regression inputs travel with the source.

## Tasks

### 1. Import contract and tests

Create `usr/src/tools/pf-vendor-paths.txt` with the 17 PF kernel files, four userland directories, two manual pages, and PF regression directories. Create `usr/src/tools/tests/test_pf_vendor.py` with temporary Git fixtures. Test a successful import and verify, a commit mismatch, an edited vendor file, and an unsafe symlink. Run the tests first; they must fail because the importer is absent.

### 2. Importer

Create `usr/src/tools/pf_vendor.py`. Its `import` command requires `--source` and a 40-character `--revision`; it verifies the revision exists in that Git checkout, expands only selected paths, rejects symlinks, stages the selected blobs, writes `UPSTREAM.json` with the URL, revision, path list, and SHA-256 hashes, then installs the staged directory. Its `verify` command checks the manifest and every file without network access. Existing vendor contents must verify before replacement. Run the focused tests, then inspect the import diff.

### 3. Import 8.0 and check it

Run the importer against the separately checked out OpenBSD 8.0 GitHub commit. Run `verify`, compare imported files with the Git checkout, and run the tests again. Commit the importer and vendor tree in the `illumos-joyent` feature branch.

## Later plans

The following deliverables require separate plans and boot tests: illumos kernel compatibility and PF module; packet hooks, state, NAT, and zones; `pfctl` and service integration; full manual and FAQ behavior matrix; SmartOS image and nixpkgs-illumos pin. This source import is a prerequisite, not a firewall release.
