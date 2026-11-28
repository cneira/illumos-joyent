# OpenBSD 8.0 PF userland compatibility on b01

The imported OpenBSD PF regression inputs and expected outputs are pinned by
`usr/src/contrib/openbsd-pf/UPSTREAM.json`. The Joyent `pfctl` is built from
that source through the disposable staging patch queue.

On 2026-11-28, a standalone AMD64 build on b01 used Joyent's GCC 10, the
baseline Joyent proto headers, and the pinned `pf.os` file. Running
`pfctl -o none -nv -f -` on every input listed in the upstream regression
Makefile, then comparing stdout for expected-valid cases and combined output
for expected-invalid cases byte-for-byte with each `.ok` file, gave:

| Upstream regression class | Before interface and ICMPv6 patch | After patch |
| --- | ---: | ---: |
| Expected-valid `PFTESTS` | 70 / 102 | 80 / 102 |
| Expected-invalid `PFFAIL` | 39 / 49 | 41 / 49 |

`pf10` (ICMPv6 names), `pf12` (the `lo0` address), and `pf27` (NAT with
`lo0`) now match their upstream expected output exactly. These three are
included in `usr/src/common/pf/tests/check_pfctl.sh`, along with the FAQ
and manual syntax files. The check also passes through Joyent's `cw`
compiler wrapper. The full b01 nightly for commit `5445c5c3f8` passed with
empty build error, warning, and style sections, and its installed `pfctl`
parsed all three syntax files inside the proto chroot.
The later `5c33d4c956` nightly also passed; its `pfctl` has the same
SHA-256 (`1d3b2bcf7b86cac107b9837b0c30277022b9bcc1d55c4fa0c235fd0fc23c338c`)
and installs the pinned OpenBSD manuals. The Saruman VM booted an image
assembled from that proto and confirmed the same parser results.

The remaining upstream cases are not all equivalent on a stock b01 host.
Several refer to OpenBSD-only test interfaces such as `tun1000000`, groups
such as `wheel` and `sshd`, or queue/interface semantics not yet provided by
the Joyent port. Some parse but differ from the OpenBSD expected rendering.
The counts above are a diagnostic baseline, not a claim of full PF manual
compatibility. Rule loading, state, filtering, NAT, and logging still require
the PF kernel engine and `/dev/pf`.
