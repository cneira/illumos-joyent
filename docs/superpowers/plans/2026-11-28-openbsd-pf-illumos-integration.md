# OpenBSD 8.0 PF integration in illumos-joyent

**Goal:** Build and run the imported OpenBSD 8.0 PF engine and `pfctl` on
illumos-joyent, with the OpenBSD PF manual and FAQ as the behavior baseline.

**Source boundary:** Keep `usr/src/contrib/openbsd-pf/src` byte-identical to
the pinned upstream revision. Put illumos compatibility code, build rules,
and any reviewed patch queue outside that directory. A vendor update must
reapply those patches and rerun the same tests.

**Current integration checkpoint:** `usr/src/tools/pf_stage.py` verifies the
vendor manifest and applies the local patch queue to a disposable copy. The
Joyent command build installs OpenBSD's `pfctl`, `pf.os`, and the pinned
`pfctl(8)` and `pf.conf(5)` manuals. The full b01 nightly for commit
`5c33d4c9561f7dd659f979d168f57b9a1bf2520a` passed. The disposable
Saruman VM booted an image assembled from that proto; basic and advanced
rule syntax passed `-nf`, but guide commands requiring `/dev/pf` failed.
The upstream `mbuf.h` and `percpu.h` contracts are imported; illumos pool,
sized-allocation, crypto, and clone-minor adapters compile to AMD64 kernel
objects on b01. No PF kernel module, IP hook, or `/dev/pf` exists yet.

The final-source image recipe using cached SmartOS extra packages did not
pass its ABI archive check: the newer Joyent proto has 224 added, 10 removed,
and 122 changed files in the staged ABI archive. A disposable image assembly
using those cached packages is a VM test vehicle, not a passing pinned image
closure. Rebuild the extra package closure against the current proto before
promoting a release image.

## 1. Establish compile contracts

- Compile each selected PF kernel source and the `pfctl` parser against the
  b01 Joyent proto in a disposable workspace. Record the missing headers,
  types, functions, and generated sources.
- Add a repeatable compile check that fails until the module and command
  build. Use it to catch upstream update regressions.
- Preserve the existing successful b01 full-nightly and Saruman boot as the
  source-import baseline, not evidence of PF behavior.

## 2. Kernel and device build

- Add a Joyent-owned PF kernel compatibility layer for OpenBSD packet
  buffers, interfaces, memory pools, timers, locks, routing, and checksums.
- Build the PF engine as an illumos module from staged upstream sources plus
  maintained local patches. Register the ioctl device with illumos `modctl`,
  `cb_ops_t`, and `dev_ops_t`, then create `/dev/pf`. The
  [SmartOS FreeBSD driver-porting guide](https://docs.smartos.org/porting-network-device-drivers-from-freebsd/)
  identifies these device entry points but leaves the `ifnet` mapping open.
- Make disabled PF inert. A module-load check must show the device without
  changing packet delivery.

## 3. Packet path and zone isolation

- Register IPv4 and IPv6 hooks in each netstack and preserve loopback, VND,
  and VIONA paths. Use Joyent's netstack/IP hook API for packet filtering;
  GLDv3 MAC callbacks in the NIC-driver guide serve a different layer.
  Make packet ownership and reinjection explicit.
- Move rules, anchors, state, tables, and queues into per-netstack ownership.
  Preserve global-zone administration semantics and avoid double filtering
  with IP Filter.
- Test pass, block, state, translation, normalization, logging, and zone
  separation on a booted SmartOS image before claiming compatibility.

## 4. Userland and image

- Port `pfctl` and its parser under `usr/src/cmd`, retaining OpenBSD syntax
  and ioctl semantics. Add manual pages, `/etc/pf.conf`, service integration,
  and image manifest entries.
- Run upstream PF parser regressions and the OpenBSD FAQ examples. Unsupported
  directives must fail explicitly. Test rule loading and packet behavior in
  a disposable Saruman VM, then boot a complete image before updating the
  nixpkgs-illumos gate pin.

## Acceptance

The port is complete only when a b01 full nightly and image build pass,
`pfctl -nf` parses the 8.0 examples, `/dev/pf` and `pfctl -sr` work in the
guest, packet behavior matches the rules, per-zone isolation holds, and the
upstream update tool can advance to a later OpenBSD commit with a reviewable
diff and passing compatibility tests.
