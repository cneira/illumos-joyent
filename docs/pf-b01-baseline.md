# PF source import: b01 Joyent baseline build

On 2026-11-27, the source-import branch was built on b01 in an isolated
directory. This is a full `illumos-joyent` nightly of the gate with pristine
OpenBSD 8.0 PF sources under `usr/src/contrib/openbsd-pf/src`. PF is not yet
part of the kernel build or the proto image.

## Inputs

- Isolated b01 directory: `/home/build/nixpkgs-illumos-pf-20261127`.
- Joyent source commit: `584bbf19bd836aded14d0fa41d03f799e0f2f58b`,
  checked out as `illumos-joyent` inside that directory.
- Nix recipe commit: `6b923963504f73c95a2f3ab0900476da6fbfe644`,
  checked out as `repo` inside that directory.
- `pf-nightly.nix` overrides `smartos-illumos.src` with this Joyent checkout,
  sets `commitTime` to the source commit time, and disables the Nix recipe's
  trial directory scheduler. `pf-driver-catalog.json` lists the 644 Joyent
  driver directories so the recipe's image-specific driver filter does not
  remove stock Joyent build targets.
- Nix 2.35.2 ran as root with `system = x86_64-solaris`, `max-jobs = 1`,
  and `cores = 16`. b01 has no running Nix daemon; the `build` account cannot
  access the Nix database directly.

The isolated directory contains the exact expression, catalog generator,
build script, derivation JSON, logs, and exit-status file. Existing b01
checkouts were not modified.

## Result

- `pf-build.exit` contains `0`.
- `pf-nightly-result` points to
  `/nix/store/yykx0jf4qcdbbsphcbrrbxkaw7jbv65z-smartos-illumos-nightly-0-unstable-2026-11-27`.
- The proto contains `kernel/amd64/genunix`,
  `platform/i86pc/kernel/amd64/unix`,
  `platform/i86xpv/kernel/amd64/unix`, and `usr/include/sys/types.h`.
- The nightly log output is
  `/nix/store/r9hbihr0nmkqnxalqlfryb2k6wgrr5ns-smartos-illumos-nightly-0-unstable-2026-11-27-log`.
  Its `mail_msg` reports no non-DEBUG build errors or warnings and 18:23.9
  elapsed time for the nightly stage. It records one harmless script noise
  line: `which_scm: not found`.
- `pf_vendor.py verify` passed for all 695 files in the Nix store source copy.

This baseline proves the vendor import leaves the existing Joyent nightly
build intact. It does not validate PF compilation, packet filtering, userland,
zones, or boot behavior.
