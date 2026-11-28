# OpenBSD 8.0 PF kernel dependency probe on b01

The source snapshot is OpenBSD GitHub commit
`0b99bfba869de6969e553e5ab38fbb88fdd0f317`. The kernel source has not
yet been linked into an illumos module.

The disposable probe lives under
`/home/build/nixpkgs-illumos-pf-20261127/pf-kernel-probe-20261128` on b01.
It uses the successful Joyent baseline proto headers and the Nix GCC 10.4
compiler. The OpenBSD `carp.h`, `pflog.h`, `pfsync.h`, and `pflow.h` config
options were set to zero for the first `pf.c` syntax probe.

| Source | First unavailable kernel contract |
| --- | --- |
| `pf.c` | OpenBSD `sys/mbuf.h`, then `sys/percpu.h`, then `net/if_var.h` after bringing in the first two headers |
| `pf_ioctl.c` | OpenBSD `sys/sysctl.h` and `uvm/uvm_extern.h` (unused imports removed by staging patches), then `sys/specdev.h`; the latter supplies clone-device minor encoding used by PF |
| `pf_if.c`, `pf_table.c`, `pf_norm.c`, `pf_lb.c`, `pf_syncookies.c` | OpenBSD `sys/mbuf.h` before any adapter |

The imported `mbuf.h` and `percpu.h` remain byte-identical to the pinned
OpenBSD commit. The `sys/pool.h` and `sys/malloc.h` files under
`usr/src/common/pf/kernel/include` are illumos-owned adapter headers, not
copies of OpenBSD headers. Their corresponding C sources compile on b01 as
64-bit AMD64 kernel objects against the Joyent proto. The pool symbols are
prefixed `pf_ob_` to avoid collisions with native illumos pool functions.
The `crypto/md5.h` and `crypto/sha2.h` adapters use the matching native
illumos crypto APIs; their compile probe also passed on b01. The
`sys/specdev.h` adapter defines OpenBSD 8.0's clone-minor shift and bitmap
size. The PF device adapter must allocate minors using that layout.
The repeatable `usr/src/common/pf/tests/check_kernel_adapters.sh` check
compiled both memory adapters and staged OpenBSD SipHash and Toeplitz as
AMD64 kernel objects against the b01 Joyent proto. It confirmed that the
pool object exports only PF-prefixed pool symbols. The hash staging patches
map OpenBSD byte-order and random-seed operations to native illumos APIs;
the upstream files remain unmodified. The compiled SipHash object also
passes the SipHash-2-4 zero-length reference vector.

The next integration boundary is the interface and packet model. OpenBSD
`pf_test()` takes an `ifnet` and an `mbuf`; Joyent's IP hooks provide a
`hook_pkt_event_t` containing a STREAMS `mblk_t` and physical interface ID.
Joyent's legacy `struct ifnet` in `net/if.h` lacks OpenBSD's `if_xname`,
`if_pf_kif`, interface-group list, and tail-queued address list used by
`pf_if.c`; using that structure directly would miscompile the engine.
The native `neti.h` API can look up an interface name and MTU. Packet
ownership, checksums, route-to, and interface groups still require a
reviewed adapter before `pf_test()` can be invoked. OpenBSD rules, states,
tables, and queues are global in this snapshot and must be scoped to each
Joyent netstack for zone isolation.

The existing IP Filter implementation in `usr/src/uts/common/inet/ipf`
shows the per-netstack registration and IPv4/IPv6, loopback, VND, and VIONA
hook paths. The SmartOS FreeBSD network-driver porting guide describes
device `modctl`/`cb_ops`/`dev_ops` registration. Its `ifnet` correspondence is
explicitly unresolved and its GLDv3 MAC callbacks are for NIC drivers, not
this IP-layer packet filter.
