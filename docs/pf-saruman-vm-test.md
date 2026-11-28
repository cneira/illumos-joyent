# PF source import: Saruman VM test

On 2026-11-28 UTC, a SmartOS USB image built from the PF source-import branch
booted in a disposable bhyve VM on Saruman. The OpenBSD PF guide's first
`pfctl` checks failed because this branch does not yet build or install PF.

## Image and provenance

- Joyent source for the nightly: `584bbf19bd836aded14d0fa41d03f799e0f2f58b`.
  The later branch commit `598d4b8cbabf4d5a89079519d1dc2341af58a4a1`
  added only the baseline-build record.
- Nix recipe: `nixpkgs-illumos` commit
  `6b923963504f73c95a2f3ab0900476da6fbfe644`.
- Isolated b01 workspace: `/home/build/nixpkgs-illumos-pf-20261127`.
  `pf-image.nix` uses the previously verified Joyent nightly and records the
  PF branch source commit in the image's `gitstatus.json`.
- The recipe's pinned `kbmd` source called `zpool_enable_datasets()` with four
  arguments, while this Joyent gate's `libzfs.h` declares three. The image
  trial applies `pf-kbmd-libzfs.patch` only to that pinned local-project
  source in the isolated workspace. The first image closure failed at this
  call; the resumed closure, platform assembly, and USB assembly each exited
  zero. The Joyent nightly itself needed no change.
- Platform stamp: `20261127T113457Z`. Platform archive:
  `image/platform-20261127T113457Z.tgz`, SHA-256
  `2e172b4822a531638978532c95d41f840e5aec63053279e5bc5992d9dd23affa`.
  USB disk: `usb/platform-20261127T113457Z.usb.gz`, SHA-256
  `be421e183e4aeba6e3a858ea418a5d44495e2f901eef3f35f39da71e9eba44eb`.
  Both passed `gzip -t`; the transferred USB checksum matched on Saruman.

## Guest checks

The older `smartos-lx-fix-lab` VM entry on Saruman has all three backing
disks marked missing. A new temporary bhyve VM booted the USB disk with
`noimport=true`, reached a serial root login, and reported
`uname -v = joyent_20261127T113457Z`. A minimal rules file contained
`block all` and `pass out quick inet from any to any keep state`.

| Check | Guest result |
| --- | --- |
| `/dev/pf` character device | absent |
| PF entry in `modinfo` | absent |
| `command -v pfctl` | absent |
| `pfctl -nf /tmp/pf-guide.conf` | exit 127, command not found |
| `pfctl -sr` | exit 127, command not found |
| `command -v ipf` | present |

The `pfctl -nf` and `pfctl -sr` commands are the configuration and control
checks in the [OpenBSD PF getting-started guide](https://www.openbsd.org/faq/pf/config.html).
The image therefore boots, but the PF guide does not work on it. Packet
filtering, state, NAT, logging, and zone behavior have not been tested.

The disposable VM was destroyed and its raw and compressed USB copies were
removed from Saruman. Saruman's installed platform stayed at
`joyent_20261127T121647Z`. The image artifacts and `pf-saruman-console.log`
remain in the isolated b01 workspace.
