#!/usr/bin/env bash
# Rebuild the staged command and check its ABI and OpenBSD PF syntax.
set -euo pipefail

if [[ -z ${PF_PROTO_INCLUDE:-} ]]; then
    echo "PF_PROTO_INCLUDE must name the Joyent proto include directory" >&2
    exit 2
fi

root=$(cd "$(dirname "$0")/../../../../.." && pwd)
common="$root/usr/src/common/pf"
cc=${PF_CC:-cc}
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT

PF_OSFP_FILE="$root/usr/src/contrib/openbsd-pf/src/etc/pf.os" \
    "$root/usr/src/cmd/pfctl/build.sh" "$scratch/build"

"$cc" -m64 -std=gnu99 -I "$PF_PROTO_INCLUDE" -I "$common" \
    "$common/tests/test_pf_ioccom.c" -o "$scratch/test_pf_ioccom"
"$scratch/test_pf_ioccom"

"$cc" -m64 -std=gnu99 -I "$PF_PROTO_INCLUDE" -I "$common" \
    -c "$common/tests/test_pf_user_compat.c" \
    -o "$scratch/test_pf_user_compat.o"
"$cc" -m64 -std=gnu99 -I "$PF_PROTO_INCLUDE" -I "$common" \
    -c "$common/pf_user_compat.c" -o "$scratch/pf_user_compat.o"
"$cc" -m64 -std=gnu99 "$scratch/test_pf_user_compat.o" \
    "$scratch/pf_user_compat.o" -o "$scratch/test_pf_user_compat"
"$scratch/test_pf_user_compat"

stage="$scratch/build/stage"
"$cc" -m64 -std=gnu99 -include "$common/pf_user_compat.h" \
    -I "$scratch/build/include" -I "$PF_PROTO_INCLUDE" -I "$common" \
    -I "$stage/sys" -c "$common/tests/test_pf_uapi.c" \
    -o "$scratch/test_pf_uapi.o"

"$scratch/build/pfctl" -nf "$common/tests/basic.conf"
"$scratch/build/pfctl" -nf "$common/tests/guide.conf"
"$scratch/build/pfctl" -nf "$common/tests/guide-advanced.conf"
regress="$root/usr/src/contrib/openbsd-pf/src/regress/sbin/pfctl"
for number in 10 12 27; do
    "$scratch/build/pfctl" -o none -nv -f "$regress/pf$number.in" \
        > "$scratch/pf$number.out"
    diff -u "$regress/pf$number.ok" "$scratch/pf$number.out"
done
echo "PF userland compatibility checks passed"
