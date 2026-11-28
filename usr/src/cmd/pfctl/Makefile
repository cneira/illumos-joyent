# OpenBSD 8.0 PF command, staged outside the pristine vendor tree.
PROG = pfctl

include ../Makefile.cmd

PF_COMMON = ../../common/pf
PF_PROTO_INCLUDE = $(ROOT)/usr/include
PF_PYTHON = python3
PF_BISON = bison
PF_OSFP = ../../contrib/openbsd-pf/src/etc/pf.os
ROOTPFOS = $(ROOTETC)/pf.os
PF_PATCHES = $(PF_COMMON)/patches/001-pf-ioctl-encoding.patch \
    $(PF_COMMON)/patches/002-pfctl-socket-and-fingerprint.patch \
    $(PF_COMMON)/patches/003-pfctl-parser-illumos-headers.patch \
    $(PF_COMMON)/patches/004-pfctl-native-limits-and-routing.patch \
    $(PF_COMMON)/patches/005-configurable-osfp-path.patch

.KEEP_STATE:

all: $(PROG)

$(PROG): build.sh $(PF_COMMON)/pf_user_compat.c \
    $(PF_COMMON)/pf_user_compat.h $(PF_COMMON)/pf_ioccom.h \
    $(PF_COMMON)/pf_icmp_compat.h $(PF_COMMON)/pf_ip_compat.h \
    $(PF_COMMON)/pf_syslog_names.h $(PF_COMMON)/compat/sys/syslimits.h \
    $(PF_PATCHES) ../../contrib/openbsd-pf/UPSTREAM.json
	$(RM) -r .pf-build
	PF_CC="$(CC)" PF_PROTO_INCLUDE="$(PF_PROTO_INCLUDE)" \
	    PF_PYTHON="$(PF_PYTHON)" PF_BISON="$(PF_BISON)" \
	    ./build.sh .pf-build
	$(CP) .pf-build/pfctl $@
	$(POST_PROCESS)

$(ROOTPFOS): $(PF_OSFP)
	$(RM) $@
	$(INS) -s -m $(FILEMODE) -f $(@D) $(PF_OSFP)

$(ROOTPFOS) := FILEMODE = 0444

install: all $(ROOTUSRSBINPROG) $(ROOTPFOS)

clean:
	$(RM) -r .pf-build

clobber: clean
	$(RM) $(PROG)

include ../Makefile.targ
