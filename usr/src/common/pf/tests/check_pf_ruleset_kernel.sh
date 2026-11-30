#!/usr/bin/env bash
# Compile the upstream PF ruleset implementation in illumos kernel mode.
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "usage: $0 proto-include-directory [compiler]" >&2
    exit 2
fi

proto_include=$1
cc=${2:-cc}
pf=$(cd "$(dirname "$0")/.." && pwd)
root=$(cd "$pf/../../../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT

python3 "$root/usr/src/tools/pf_stage.py" --output "$scratch/stage"
"$cc" -m64 -D_KERNEL -D__amd64 -DPF_ILLUMOS_KERNEL \
    -ffreestanding -fno-builtin -Werror \
    -include "$pf/kernel/include/pf_kernel_compat.h" \
    -I "$pf/kernel/include" -I "$pf" -I "$scratch/stage/sys" \
    -I "$proto_include" \
    -c "$scratch/stage/sys/net/pf_ruleset.c" -o "$scratch/pf_ruleset.o"

nm -g "$scratch/pf_ruleset.o" | grep -q ' pf_init_ruleset$'
echo "OpenBSD PF ruleset compiles as an illumos kernel object"
