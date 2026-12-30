#!/usr/bin/env bash
# Runs the tests via the VM and the JIT compiler
#   pass/foo.bf   must exit 0 and print exactly foo.out
#   error/foo.bf  must exit 1
#   vm_error/foo.bf  must exit 1 in the VM, not run in the JIT because
#                    it leaves the tape by less than the JIT's slack,
#                    which the JIT doesn't detect
# Usage: run_tests.sh path/to/bf

bf=$1
if [[ ! -f $bf || ! -x $bf ]]; then
    echo "Error: no bf executable at '$bf'" >&2
    echo "Usage: $0 path/to/bf" >&2
    exit 2
fi

[[ $bf == */* ]] || bf=./$bf
dir=$(dirname "$0")
actual=$(mktemp)
trap 'rm -f "$actual"' EXIT
failed=0
total=0

check() {
    local src=$1 want=$2 flag=$3 in=/dev/null reason=
    [[ -f ${src%.bf}.in ]] && in=${src%.bf}.in

    timeout 10 "$bf" "$src" $flag <"$in" >"$actual" 2>/dev/null
    local got=$?

    if [[ $got -ne $want ]]; then
        reason="exit code $got, expected $want"
    elif [[ $want -eq 0 ]] && ! cmp -s "$actual" "${src%.bf}.out"; then
        reason="wrong output"
    fi

    total=$((total + 1))
    if [[ -n $reason ]]; then
        echo "FAIL $(basename "$src") ${flag:-vm}: $reason"
        failed=$((failed + 1))
    fi
}

for src in "$dir"/pass/*.bf; do
    check "$src" 0
    check "$src" 0 --jit
done
for src in "$dir"/error/*.bf; do
    check "$src" 1
    check "$src" 1 --jit
done
for src in "$dir"/vm_error/*.bf; do
    check "$src" 1
done

echo "$((total - failed))/$total passed"
[[ $failed -eq 0 ]]
