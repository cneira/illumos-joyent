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

## Update 2026-11-28: PF userland image trial

Joyent commit `5445c5c3f85f2ef633c26e4843e00fb56e8e0669` passed a full
b01 Nix nightly with empty build error, warning, and style sections. Its
proto installed `/usr/sbin/pfctl` and `/etc/pf.os`. A trial platform image
used that passing proto with the previously built SmartOS extra packages;
it is not the final fully pinned image closure. The trial platform archive
SHA-256 was `82d504df2fb5516fbefd632a6cfdcd180234ac8f07581371f3aec2f7f7ada23c`.
Its USB disk SHA-256 was
`3825c884350d9b2db9d0c2d075e99e90006886f3390858eb2b826addbcaa6c4d`.
Both gzip tests passed, and b01 and Saruman USB checksums matched before
writing only the stopped disposable VM's zvol.

The guest booted and reached a root serial login. It reported
`joyent_20261127T113457Z`; this stamp comes from the reused image builder,
so the `pfctl` checksum is the useful provenance check. The guest's
`/usr/sbin/pfctl` SHA-256 matched the passing nightly proto:
`1d3b2bcf7b86cac107b9837b0c30277022b9bcc1d55c4fa0c235fd0fc23c338c`.
The `pf.os` fingerprint database was installed.

| OpenBSD guide check in the guest | Result |
| --- | --- |
| `/etc/pf.conf` on first boot | absent; created a test rules file in the guest |
| `pfctl -nf /etc/pf.conf` | exit 0 |
| Advanced table, scrub, NAT, state syntax with `-nf` | exit 0 |
| `pfctl -f /etc/pf.conf`, `-sr`, `-ss`, `-si`, `-e`, `-d` | each exit 1: `/dev/pf: No such file or directory` |
| `/dev/pf` and OpenBSD PF module | absent |

The guest's `network/physical` service entered maintenance during this
trial. No packet filtering claim follows from syntax parsing; the PF kernel
engine, device, hooks, and zone isolation are still missing. The VM was
stopped after the checks, and its disk is retained for follow-up testing.

## Update 2026-11-28: final-source VM test

Joyent commit `5c33d4c9561f7dd659f979d168f57b9a1bf2520a` passed the
full b01 Nix nightly with empty build error, warning, and style sections.
The installed `pfctl` is byte-identical to the earlier trial binary, and
this commit also installs the pinned OpenBSD `pfctl(8)` and `pf.conf(5)`
manuals. A disposable platform was assembled from that passing proto with
the previously built SmartOS extra packages. The platform archive SHA-256
was `36a48bea8103eb627775b769b34b8b63a62e958fad8592be177d6a18c3190993`;
the USB SHA-256 was
`a627c3d332a27413c873c287e394e5f82d13fea59d432e339d9c6df946160b63`.
Both passed `gzip -t`; the transferred USB checksum matched on Saruman.

The pinned image closure was also attempted, but its ABI archive check
rejected the cached SmartOS extra package pin. The current Joyent proto has
224 added, 10 removed, and 122 changed files in that staged ABI archive.
Thus the disposable image is a VM test vehicle, not a passing release image
closure. The platform stamp `joyent_20261127T113457Z` comes from the reused
builder; it is not the source revision.

After writing only the stopped disposable VM's disk and booting it, the
guest's `/usr/sbin/pfctl` SHA-256 matched the passing nightly proto:
`1d3b2bcf7b86cac107b9837b0c30277022b9bcc1d55c4fa0c235fd0fc23c338c`.
It had `/etc/pf.os` and both manual files. The OpenBSD guide's basic
`block all` and stateful `pass out` rules passed `pfctl -nf /etc/pf.conf`.
An advanced file with a table, scrub, NAT, and state also passed `-nf`.
The `set skip on lo` and `pass out on egress` syntax passed `-nf`, but group
resolution and enforcement are not implemented.

`/dev/pf` and a PF kernel module were absent. The guide's `pfctl -f`,
`-sr`, `-ss`, `-si`, `-e`, and `-d` each exited 1 with
`pfctl: /dev/pf: No such file or directory`. The guest's
`network/physical` service again entered maintenance in this VM setup;
packet behavior was not tested. The disposable VM was stopped and retained
for the next kernel integration test. No change was made to Saruman's
installed platform.
