# OpenBSD 8.0 PF userland build on b01

The isolated b01 checkout is
`/home/build/nixpkgs-illumos-pf-20261127/illumos-joyent`.
The separate `nixpkgs-illumos` checkout remains at
`/home/build/nixpkgs-illumos-pf-20261127/nixpkgs-illumos`.
The existing `/home/build/smartos-live/projects/illumos-joyent` checkout was
not used.

The pinned Joyent proto from the successful baseline nightly provided the
headers for this userland build. `dmake all` in `usr/src/cmd/pfctl` built a
64-bit `pfctl` from the verified OpenBSD snapshot and five reviewed patches.
The direct `usr/src/common/pf/tests/check_pfctl.sh` check passed on b01. It
rebuilds the command in a temporary directory, checks the PF ioctl encoding,
and parses `basic.conf` and `guide.conf` with `pfctl -nf`.

The `-nf` test uses the imported OpenBSD `etc/pf.os` via the build-only
`PF_OSFP_FILE` override, so the build host's `/etc` remains untouched. The
regular binary still uses `/etc/pf.os` as on OpenBSD.

This is a userland milestone. The Joyent nightly command list does not yet
include `pfctl`, and the image has no `/dev/pf` device or PF kernel module.
`pfctl -sr` therefore fails. The earlier Saruman VM test documented in
`pf-saruman-vm-test.md` booted the source-import image, before this manual
command build. It does not validate packet filtering or PF guide behavior.

The remaining kernel port must replace OpenBSD `mbuf` and `ifnet` interfaces,
provide per-netstack PF state, connect IPv4 and IPv6 packet hooks, and register
the `/dev/pf` ioctl device. The SmartOS FreeBSD driver-porting guide identifies
`modctl`, `cb_ops_t`, and `dev_ops_t` for this last device boundary. Its GLDv3
NIC callbacks are not the packet path PF needs.
