#!/usr/bin/env bash
# Build pfctl from a verified OpenBSD snapshot in an isolated directory.
set -euo pipefail

if (( $# != 1 )) || [[ -z ${PF_PROTO_INCLUDE:-} ]]; then
    echo "usage: PF_PROTO_INCLUDE=/path/to/proto/usr/include $0 output-dir" >&2
    exit 2
fi

root=$(cd "$(dirname "$0")/../../../.." && pwd)
common="$root/usr/src/common/pf"
stage_tool="$root/usr/src/tools/pf_stage.py"
output=$1
cc=${PF_CC:-cc}
bison=${PF_BISON:-bison}
python=${PF_PYTHON:-python3}
# The Joyent makefile passes a wrapper relative to its working directory.
# Resolve it before linking from the output directory below.
if [[ $cc == */* ]]; then
    cc="$(cd "$(dirname "$cc")" && pwd)/$(basename "$cc")"
fi

if [[ -e $output ]]; then
    echo "pfctl build output already exists: $output" >&2
    exit 2
fi
mkdir -p "$output/include/sys" "$output/include/net" "$output/obj"
output=$(cd "$output" && pwd)
"$python" "$stage_tool" --output "$output/stage"
stage="$output/stage"

# Overlay only the upstream headers absent on illumos. Native sys/ioccom.h
# must win so non-PF ioctls keep their illumos command numbers.
for name in _null tree refcnt timeout; do
    ln -s "$stage/sys/sys/$name.h" "$output/include/sys/$name.h"
done
for name in hfsc fq_codel; do
    ln -s "$stage/sys/net/$name.h" "$output/include/net/$name.h"
done
ln -s "$common/compat/sys/syslimits.h" "$output/include/sys/syslimits.h"

"$bison" -y -d -Wno-other -o "$output/parse.c" \
    "$stage/sbin/pfctl/parse.y"

includes=(
    -I "$output/include"
    -I "$PF_PROTO_INCLUDE"
    -I "$common"
    -I "$stage/sys"
    -I "$stage/sbin/pfctl"
)
flags=(-m64 -std=gnu99 \
    "${PF_IMPLICIT_DECL_FLAG:--Werror=implicit-function-declaration}" \
    "${PF_PACKED_MEMBER_FLAG:--Wno-address-of-packed-member}")
upstream_flags=()
if [[ -n ${PF_UPSTREAM_SHADOW_FLAG:-} ]]; then
    upstream_flags+=("$PF_UPSTREAM_SHADOW_FLAG")
fi
if [[ -n ${PF_OSFP_FILE:-} ]]; then
    flags+=("-DPF_OSFP_FILE=\"$PF_OSFP_FILE\"")
fi
for name in pfctl pfctl_parser pf_print_state pfctl_osfp pfctl_radix \
    pfctl_table pfctl_optimize pf_ruleset pfctl_queue; do
    if [[ $name == pf_ruleset ]]; then
        source="$stage/sys/net/$name.c"
    else
        source="$stage/sbin/pfctl/$name.c"
    fi
    "$cc" "${flags[@]}" ${upstream_flags[@]+"${upstream_flags[@]}"} \
        -include "$common/pf_user_compat.h" \
        "${includes[@]}" -c "$source" -o "$output/obj/$name.o"
done
"$cc" "${flags[@]}" ${upstream_flags[@]+"${upstream_flags[@]}"} \
    -include "$common/pf_user_compat.h" \
    "${includes[@]}" -c "$output/parse.c" -o "$output/obj/parse.o"
"$cc" -m64 -std=gnu99 ${upstream_flags[@]+"${upstream_flags[@]}"} "${includes[@]}" \
    -c "$stage/sys/kern/subr_tree.c" \
    -o "$output/obj/subr_tree.o"
"$cc" -m64 -std=gnu99 "${includes[@]}" \
    -c "$common/pf_user_compat.c" \
    -o "$output/obj/pf_user_compat.o"
# The linker records its output name in the ELF symbol table.  Use a
# relative name so Nix builds do not retain their temporary build path.
(
    cd "$output"
    "$cc" -m64 -std=gnu99 obj/*.o \
        -lm -lsocket -lnsl -lmd -lresolv \
        -o pfctl
)
echo "built $output/pfctl"
