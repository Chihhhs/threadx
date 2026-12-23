#!/bin/sh
# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Test scripts/check-c906-csr.py. Exit 0: all as expected; 1: not; 2: no compiler.
cd "$(dirname "$0")" || exit 2
CC=${CROSS_COMPILE:-riscv64-elf-}gcc
command -v "$CC" >/dev/null || { echo "$CC not found" >&2; exit 2; }
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
bad=0
expect() # <status> <elf>
{
    python3 ../../scripts/check-c906-csr.py --elf "$2" --out "$t/out.tsv" >"$t/log" 2>&1
    rc=$?
    if [ $rc = "$1" ]; then echo "ok   ${2##*/} exits $rc"
    else echo "FAIL ${2##*/} exits $rc, not $1"; cat "$t/log"; bad=1; fi
}
for f in valid symbolic numeric mret; do
    for m in rv64g rv64gc; do
        "$CC" -march=$m -mabi=lp64d -nostdlib -static -o "$t/$f.$m" $f.S || exit 2
        [ $f = valid ] && expect 0 "$t/$f.$m" || expect 1 "$t/$f.$m"
    done
done
echo "not an ELF" >"$t/garbage"
expect 2 "$t/garbage"
expect 2 "$t/missing"
exit $bad
