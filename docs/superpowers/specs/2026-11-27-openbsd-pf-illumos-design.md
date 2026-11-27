# OpenBSD 8.0 PF for illumos-joyent

## Intent

Port OpenBSD Packet Filter to illumos-joyent so administrators can use the
OpenBSD 8.0 PF manual and FAQ as the rule-language and behavior reference.
Keep the imported OpenBSD code identifiable, and make later upstream updates
reviewable. The target is the illumos-joyent gate; the nixpkgs-illumos pin is
advanced only after a working gate build.

## Compatibility contract

The OpenBSD 8.0 `pf.conf(5)`, `pfctl(8)`, `pf(4)`, and PF FAQ define the
compatibility baseline. PF rule examples must parse and have matching packet
behavior after interface names and host administration commands are adapted
to illumos. A rule must fail with a useful diagnostic if its behavior is not
implemented; silently accepting it is unacceptable. The test matrix covers
filtering, state, tables, anchors, translation, normalization, routing,
logging, queueing, `pfsync`, and the documented supporting tools. The port
must disclose any remaining incompatibility before it can claim 8.0 PF
compatibility.

## Source and update boundary

Import the PF-related paths from `openbsd/src` at GitHub commit
`0b99bfba869de6969e553e5ab38fbb88fdd0f317`. Those paths were compared
byte for byte against OpenBSD 8.0 `sys.tar.gz` and `src.tar.gz`: 17 kernel
files and 678 userland, manual, and regression files matched. The GitHub
mirror carries only `master`, so the commit is the reproducible source pin;
it is not a GitHub 8.0 tag. Keep imported files unchanged. Put illumos code
outside the vendor directory. A sync tool accepts an explicit GitHub commit,
imports only allowlisted paths, and records the revision and hashes. Every
revision change needs a reviewed diff and compatibility tests.

## illumos integration

Use `illumos-joyent` network hooks and per-netstack lifecycle. Preserve the
existing global-zone-controlled and per-zone policy ordering, IPv4 and IPv6,
loopback, VND, and VIONA traffic paths. The OpenBSD `mbuf`/`ifnet` and kernel
service assumptions require a small compatibility layer over illumos `mblk_t`,
interfaces, memory allocation, locks, timers, routing, checksums, and packet
re-injection. OpenBSD 8.0 also holds states, queues, and anchors in global
objects; per-netstack ownership therefore requires a maintained patch series
applied outside the pristine vendor tree. A packet hook adapter alone cannot
provide zone isolation. Provide `/dev/pf`, `pfctl`, logging, SMF integration,
and packaging.
Do not let PF and IP Filter filter the same traffic by accident. Preserve IP
Filter and SmartOS Cloud Firewall until migration is explicit.

## Work order

1. Reproducible source import and update checks.
2. Kernel compatibility layer and PF module build.
3. Packet hook, state, rule, translation, and zone integration.
4. `pfctl` and associated userland services.
5. OpenBSD 8.0 examples and regression tests on a booted SmartOS image.
6. Image integration and nixpkgs-illumos gate pin update.

The first work item establishes the source boundary. It does not itself
constitute a functioning firewall.
