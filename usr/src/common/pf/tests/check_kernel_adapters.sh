#!/usr/bin/env bash
# Compile the illumos-owned PF memory adapters against a Joyent proto.
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "usage: $0 proto-include-directory [compiler]" >&2
    exit 2
fi

proto_include=$1
cc=${2:-cc}
kernel=$(cd "$(dirname "$0")/../kernel" && pwd)
root=$(cd "$(dirname "$0")/../../../../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT

for source in pf_pool pf_malloc pf_pclock; do
    "$cc" -m64 -D_KERNEL -D__amd64 -ffreestanding -fno-builtin \
        -I "$proto_include" -c "$kernel/$source.c" \
        -o "$scratch/$source.o"
done

"$cc" -m64 -std=gnu99 -pthread -I "$kernel/include" \
    "$kernel/pf_pclock.c" "$(dirname "$0")/test_pf_pclock.c" \
    -o "$scratch/pf-pclock-vector"
"$scratch/pf-pclock-vector"

python3 "$root/usr/src/tools/pf_stage.py" --output "$scratch/stage"
for source in crypto/siphash net/toeplitz; do
    "$cc" -m64 -D_KERNEL -D__amd64 -ffreestanding -fno-builtin \
        -Werror=implicit-function-declaration -I "$kernel/include" \
        -I "$scratch/stage/sys" -I "$proto_include" \
        -c "$scratch/stage/sys/$source.c" \
        -o "$scratch/$(basename "$source").o"
done

"$cc" -m64 -I "$scratch/stage/sys" \
    "$(dirname "$0")/test_pf_siphash.c" "$scratch/siphash.o" \
    -o "$scratch/siphash-vector"
"$scratch/siphash-vector"

# The OpenBSD pool calls must not export illumos's native pool names.
nm -g "$scratch/pf_pool.o" >"$scratch/pool-symbols"
if grep -E '[[:space:]]pool_(init|destroy|get|put|sethardlimit|sethiwat)$' \
    "$scratch/pool-symbols"; then
    echo "PF pool adapter exports a native illumos pool name" >&2
    exit 1
fi
grep -q 'pf_ob_pool_init$' "$scratch/pool-symbols"
grep -q 'pf_ob_pool_get$' "$scratch/pool-symbols"

echo "PF kernel memory, generation lock, and hash adapters compile; pool symbols remain private"
