# OpenBSD PF integration files

`usr/src/contrib/openbsd-pf/src` is the pinned, byte-for-byte OpenBSD 8.0
snapshot. Keep all illumos modifications here or in the eventual Joyent build
directories, never in that vendor tree.

To stage the current source for build probes:

```sh
python3 usr/src/tools/pf_vendor.py verify
python3 usr/src/tools/pf_stage.py --output /tmp/illumos-pf-staged
```

With a built Joyent proto, `usr/src/cmd/pfctl/Makefile` builds the command
manually. Run `usr/src/common/pf/tests/check_pfctl.sh` with `PF_PROTO_INCLUDE`
and `PF_CC` set to that proto's include directory and compiler. The check
rebuilds `pfctl`, verifies the ioctl ABI, and runs `pfctl -nf` on two rule
files using the imported `pf.os` in the isolated build. It does not load rules
or inspect kernel state.

The staging tool applies `patches/*.patch` in order and fails if an upstream
update changes their context. Remove the output directory before restaging.
`pf_ioccom.h` supplies the OpenBSD PF ioctl command format to both userland
and the future kernel module. It deliberately does not redefine illumos
`_IO`, `_IOR`, `_IOW`, or `_IOWR`.

The command Makefile is not registered with the top-level nightly build yet.
The PF module, packet hooks, netstack state, and image integration remain
required before the OpenBSD PF guide can work on SmartOS. The physical-memory
based fragment default is a temporary userland approximation; the kernel port
must define and test its actual per-netstack resource limits.
