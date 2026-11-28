# OpenBSD 8.0 PF command, staged outside the pristine vendor tree.
PROG = pfctl

include ../Makefile.cmd

PF_COMMON = ../../common/pf
PF_PROTO_INCLUDE = $(ROOT)/usr/include
PF_PYTHON = python3
PF_BISON = bison
PF_OSFP = ../../contrib/openbsd-pf/src/etc/pf.os
ROOTPFOS = $(ROOTETC)/pf.os
PF_CONF_MAN = ../../contrib/openbsd-pf/src/share/man/man5/pf.conf.5
PFCTL_MAN = ../../contrib/openbsd-pf/src/sbin/pfctl/pfctl.8
ROOTPF_CONF_MAN = $(ROOT)/usr/share/man/man5/pf.conf.5
ROOTPFCTL_MAN = $(ROOT)/usr/share/man/man8/pfctl.8
PF_PATCHES = $(PF_COMMON)/patches/001-pf-ioctl-encoding.patch \
    $(PF_COMMON)/patches/002-pfctl-socket-and-fingerprint.patch \
    $(PF_COMMON)/patches/003-pfctl-parser-illumos-headers.patch \
    $(PF_COMMON)/patches/004-pfctl-native-limits-and-routing.patch \
    $(PF_COMMON)/patches/005-configurable-osfp-path.patch \
    $(PF_COMMON)/patches/006-kernel-unused-sysctl.patch \
    $(PF_COMMON)/patches/007-kernel-uvm-physmem.patch \
    $(PF_COMMON)/patches/008-kernel-hash-endian.patch \
    $(PF_COMMON)/patches/009-kernel-toeplitz-random.patch \
    $(PF_COMMON)/patches/010-pfctl-illumos-interfaces-and-icmp6.patch

.KEEP_STATE:

all: $(PROG)

$(PROG): build.sh $(PF_COMMON)/pf_user_compat.c \
    $(PF_COMMON)/pf_user_compat.h $(PF_COMMON)/pf_ioccom.h \
    $(PF_COMMON)/pf_icmp_compat.h $(PF_COMMON)/pf_ip_compat.h \
    $(PF_COMMON)/pf_syslog_names.h $(PF_COMMON)/compat/sys/syslimits.h \
    $(PF_PATCHES) ../../contrib/openbsd-pf/UPSTREAM.json
	$(RM) -r .pf-build
	@printf '%s\n' '#!/bin/sh' 'exec $(CC) "$$@"' > .pf-cc
	@chmod +x .pf-cc
	PF_CC="./.pf-cc" PF_PROTO_INCLUDE="$(PF_PROTO_INCLUDE)" \
	    PF_IMPLICIT_DECL_FLAG="-_gcc=-Werror=implicit-function-declaration" \
	    PF_PACKED_MEMBER_FLAG="-_gcc=-Wno-address-of-packed-member" \
	    PF_UPSTREAM_SHADOW_FLAG="-_smatch=off" \
	    PF_PYTHON="$(PF_PYTHON)" PF_BISON="$(PF_BISON)" \
	    ./build.sh .pf-build
	$(CP) .pf-build/pfctl $@
	$(POST_PROCESS)

$(ROOTPFOS): $(PF_OSFP)
	$(RM) $@
	$(INS) -s -m $(FILEMODE) -f $(@D) $(PF_OSFP)

$(ROOTPFOS) := FILEMODE = 0444

$(ROOT)/usr/share/man/man5 $(ROOT)/usr/share/man/man8:
	$(INS.dir)

$(ROOTPF_CONF_MAN): $(PF_CONF_MAN) $(ROOT)/usr/share/man/man5
	$(INS) -s -m 0444 -f $(@D) $(PF_CONF_MAN)

$(ROOTPFCTL_MAN): $(PFCTL_MAN) $(ROOT)/usr/share/man/man8
	$(INS) -s -m 0444 -f $(@D) $(PFCTL_MAN)

install: all $(ROOTUSRSBINPROG) $(ROOTPFOS) $(ROOTPF_CONF_MAN) \
    $(ROOTPFCTL_MAN)

clean:
	$(RM) -r .pf-build
	$(RM) .pf-cc

clobber: clean
	$(RM) $(PROG)

include ../Makefile.targ
