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

## IP hook boundary to implement

Joyent's `hook_pkt_event_t` in `usr/src/uts/common/sys/hook_event.h` carries
the input and output physical interface IDs, a pointer to the packet
`mblk_t *`, and the block/header pointers. `net_getifname()`, `net_getmtu()`,
`net_getlifaddr()`, and `net_getlifflags()` in `sys/neti.h` supply the native
interface view. The existing IP Filter hooks in `ip_fil_solaris.c` register
`NH_PHYSICAL_IN`, `NH_PHYSICAL_OUT`, loopback, NIC events, VND L3, and VIONA
paths for IPv4 and IPv6. They also demonstrate that a hook can replace the
`mblk_t *` and must update the header/block pointers before returning.

OpenBSD PF uses `if_xname`, `if_pf_kif`, address and group lists, index, MTU,
and output callbacks on its own `struct ifnet`. The native Joyent structure
cannot be substituted. A PF-owned interface view should be keyed by
`phy_if_t` within each netstack and refreshed on NIC/address events. The
packet bridge must explicitly translate ownership between `mblk_t` and
OpenBSD `mbuf`, including mutation and reinjection. It must also preserve
IPv4 length/offset byte order and checksum state; the IP Filter bridge
adjusts these fields at its hook boundary. This mapping is a design
requirement, not a compiled or tested PF packet path.

The current `pfctl` patch removes OpenBSD's `SIOCGIFGMEMB` lookup because
illumos has no matching ioctl. Interface names such as `lo0` resolve through
native `getifaddrs()` and `if_nametoindex()`, but group names such as
`egress` cannot yet be resolved or enforced. This is an OpenBSD guide
compatibility gap to close with the PF-owned per-netstack interface view.

The existing IP Filter implementation in `usr/src/uts/common/inet/ipf`
shows the per-netstack registration and IPv4/IPv6, loopback, VND, and VIONA
hook paths. The SmartOS FreeBSD network-driver porting guide describes
device `modctl`/`cb_ops`/`dev_ops` registration. Its `ifnet` correspondence is
explicitly unresolved and its GLDv3 MAC callbacks are for NIC drivers, not
this IP-layer packet filter.

The [Solnix PF feature entry](https://solnix.io/software/item/feature/oracle-pf-firewall)
points to Oracle Solaris PF as prior art, but Solnix currently lists the
feature as absent and deferred. Oracle's published Solaris 11.3 material
identifies its PF base as OpenBSD 5.5; it does not supply an OpenBSD 8.0
illumos-joyent kernel implementation to reuse here. This port therefore
keeps the OpenBSD GitHub snapshot and the Joyent compatibility layer as its
reviewable source boundary.

## Update 2026-11-30: first upstream kernel object

The pinned vendor set now contains 713 files after adding OpenBSD's
`sys/pclock.h` and `sys/_lock.h`, which the PF private state header needs.
The repeatable `check_pf_ruleset_kernel.sh` stages that tree and compiles
OpenBSD `pf_ruleset.c` as an AMD64 illumos kernel object with `-Werror` on
b01. The Joyent-owned patch queue skips an unused `mbuf.h` include in this
ruleset unit and maps OpenBSD debug logging to `cmn_err`; it never edits the
vendor bytes. A separate staged patch prevents the OpenBSD mbuf header from
compiling its `splnet()` counter helper on illumos until the packet counter
adapter is implemented. The compile check does not link or load a module.

The Joyent-owned `pc_lock` adapter preserves OpenBSD's odd/even generation
protocol with atomic operations. A userland test covers a consumer retry and
two concurrent producers; the same source compiles as an AMD64 kernel object
on b01. The kernel adapter check also still passes its pool-symbol and
SipHash checks. This adapter is not yet linked into a PF module.

The next `pf_osfp.c` compile probe reached deeper contracts and failed on
OpenBSD's `rwlock` representation, IP/TCP option constants, and kernel
address/length helpers. These are implementation work, not solved by
creating `/dev/pf`. The PF driver can register the device only after its
ioctl handler and packet engine are linked and its disabled state is inert.
