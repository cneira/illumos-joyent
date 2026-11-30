# OpenBSD PF source import

The unmodified OpenBSD PF files live in `usr/src/contrib/openbsd-pf/src`.
`UPSTREAM.json` records the exact GitHub commit and SHA-256 of every file.
The selection in `pf-vendor-paths.txt` includes the kernel engine, `pfctl`,
support tools, manual pages, and upstream PF regressions. Illumos-specific
changes belong outside this directory.

The initial import uses commit `0b99bfba869de6969e553e5ab38fbb88fdd0f317`.
The original source set was compared byte for byte with OpenBSD 8.0
`sys.tar.gz` and `src.tar.gz`. The current manifest verifies 713 files,
including upstream `mbuf.h`, `percpu.h`, `pclock.h`, `_lock.h`, SipHash, and
Toeplitz contracts used by PF.
OpenBSD's GitHub mirror has only `master`; it has no 8.0 branch or tag.

To update, fetch an explicit commit from `https://github.com/openbsd/src.git`,
check it out in a clean source tree, and make sure every selected path is
present (a sparse checkout is fine). From the illumos-joyent root, run:

```sh
python3 usr/src/tools/pf_vendor.py import \
    --source /path/to/openbsd-src --revision FULL_GITHUB_COMMIT_SHA
python3 usr/src/tools/pf_vendor.py verify
python3 -m unittest discover -s usr/src/tools/tests -p test_pf_vendor.py -v
git diff -- usr/src/contrib/openbsd-pf
```

Review any new PF files and dependencies for addition to the selection.
An update must preserve the OpenBSD `pf.conf` and `pfctl` behavior covered by
the matching release manuals and FAQ. The import tool rejects local edits
to either the selected Git checkout or the existing vendor tree. It does
not build, activate, or deploy the firewall.

Some upstream regression inputs and source files contain whitespace that
`git diff --check` flags. Preserve those bytes. Apply the whitespace check
to illumos-owned files separately from the imported tree.
