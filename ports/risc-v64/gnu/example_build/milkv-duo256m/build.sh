#!/bin/sh
# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Portions of this file were generated with AI assistance.
#
# Build the Thread-Metric images of one ThreadX configuration and the metric
# fixtures. For TXM one image holds all tests as modules, another the tests of the
# module manager, and txm-reach.bin prints what the modules of the first can reach.
set -eu

usage()
{
    cat <<EOF
usage: $0 --config TX|TX100|TXnc|TXM --out <dir>
          (--wiring <wiring.tsv> | --unwired | --virt) [--trace] [--jobs <n>]

  --wiring   the GPIO loopback chosen in task C, for the board
  --unwired  board images to check compiling and linking; not to be measured
  --virt     QEMU virt images; they show correctness, never timing
  --trace    TX and TXM: the Thread-Metric images and the fixtures of M2 to M5
             and M7 with the trace points of task L, which report config=TX+t
             or TXM+t; give them an --out of their own. The one image of TXM
             with the tests then runs one test a boot

TM_ROOT is the Thread-Metric tree (default: beside the ThreadX tree).
CROSS_COMPILE is the prefix of the compiler for every part (riscv-none-elf-).
Exit status: 0 built and free of M-mode CSRs, 1 an image has one, 2 otherwise.
EOF
}
die() { echo "build: $*" >&2; exit 2; }

config= out= wiring= kind= jobs=4 trace=
while [ $# -gt 0 ]; do
    case $1 in
    --config | --out | --wiring | --jobs)
        [ $# -ge 2 ] || die "$1 needs a value"
        case $1 in
        --config) config=$2 ;; --out) out=$2 ;; --jobs) jobs=$2 ;;
        --wiring) wiring=$2; kind=${kind}wired ;;
        esac
        shift 2 ;;
    --trace) trace=1; shift ;;
    --unwired | --virt) kind=$kind${1#--}; shift ;;
    -h | --help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
    esac
done
case $config in TX | TX100 | TXnc | TXM) ;; *) die "unknown configuration '$config'" ;; esac
[ -n "$out" ] || die "--out is missing"
case $kind in wired | unwired | virt) ;; *) die "give one of --wiring, --unwired, --virt" ;; esac

case $trace$config in 1TX100 | 1TXnc) die "only TX and TXM have trace points, not $config" ;; esac

# The makefiles have defaults of their own, and Thread-Metric's takes CC and AR from
# the environment.
CROSS_COMPILE=${CROSS_COMPILE:-riscv-none-elf-}
export CROSS_COMPILE
unset CC AR
compiler=$("${CROSS_COMPILE}gcc" --version 2>/dev/null | head -n 1)
[ -n "$compiler" ] || die "no compiler ${CROSS_COMPILE}gcc; set CROSS_COMPILE"
echo "build: $compiler"

root=$(cd "$(dirname "$0")/../../../../.." && pwd)
tm=${TM_ROOT:-$root/../thread-metric-benchmark}
[ -f "$tm/include/tm_api.h" ] || die "TM_ROOT=$tm is not a Thread-Metric tree"
tm=$(cd "$tm" && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)

set -- CFG="$config" THREADX_ROOT="$root"
target=c906
case $kind in
virt) set -- "$@" BOARD=virt; target=c906-virt ;;
unwired) set -- "$@" UNWIRED=1 ;;
wired)
    [ -f "$wiring" ] || die "no $wiring"
    # The columns are those that rtmux/scripts/milkv-duo/check-wiring.py checks.
    awk -F '\t' '
        /^#/ || /^$/ { next }
        !n { for (i = 1; i <= NF; i++) c[$i] = i; n = 1; next }
        { d = $c["direction"]; seen[d]++; bit[d] = $c["bit"]; base[d] = $c["base"]; irq[d] = $c["plic_irq"] }
        END {
            if (seen["out"] != 1 || seen["in"] != 1 || base["in"] != base["out"] ||
                bit["in"] !~ /^[0-9]+$/ || bit["out"] !~ /^[0-9]+$/ || bit["in"] == bit["out"] ||
                base["in"] !~ /^0x[0-9a-fA-F]+$/ || irq["in"] !~ /^(0x)?[0-9a-fA-F]+$/) exit 1
            print "#define GPIO_BASE    " base["in"] "UL"
            print "#define GPIO_IRQ     " irq["in"]
            print "#define GPIO_OUT_BIT " bit["out"]
            print "#define GPIO_IN_BIT  " bit["in"]
        }' "$wiring" >"$out/wiring.h" || die "$wiring lacks a usable out and in row"
    set -- "$@" WIRING_H="$out/wiring.h" ;;
esac

if [ "$config" = TXM ]; then
    make -C "$tm" THREADX_ROOT="$root" threadx_module_c906_defconfig >/dev/null || die "defconfig failed"
    make -C "$tm" -j"$jobs" all "$@" ${trace:+TRACE=1} || die "$config: the modules failed to build"
    b=$tm/build/$target/$config${trace:+"+t"}
    id=$(git -C "$root" describe --always --dirty --abbrev=12 --exclude='*')-$(git -C "$tm" describe \
        --always --dirty --abbrev=12 --exclude='*' 2>/dev/null || echo unknown)
    tests="tests reach"
    [ -z "$trace" ] || tests=   # they have no trace points
    make -C "$root/ports_module/risc-v64/gnu/example_build/milkv-duo256m" -j"$jobs" \
        tm fixtures $tests ${trace:+TRACE=1} TM_ROOT="$tm" \
        BUILD="$b/resident" TM_MODULES="$b" TX_BUILD_ID="$id" "$@" || die "$config: the resident failed to build"
    python3 "$root/scripts/check-c906-csr.py" --elf "$b/resident/tm-all.elf" --out "$out/tm-all.csr.tsv" || exit
    cp "$b/resident/tm-all.elf" "$b/resident/tm-all.elf.map" "$out/"
    cp "$b/resident/tm-all.bin" "$out/kernel.bin"
    for elf in "$b"/tm_*.map; do
        elf=${elf%.map}
        cp "$elf" "$out/$(basename "$elf").elf"
        cp "$elf.map" "$out/"
    done
    cp "$b/.cflags_stamp" "$out/config"
    m6=m6-pmu m6_module=m6-pmu.module
    [ -z "$trace" ] || m6= m6_module=   # M6 is not traced
    mkdir -p "$out/fixtures"
    for n in m2-gpio m3-wake m4-ipc m5-sem $m6 m7-spin m2-gpio.module m3-wake.module \
        m4-ipc.module m4-ipc.1.module m5-sem.module $m6_module m7-spin.module; do
        case $n in
        *.module) elf=$b/resident/module/${n%.module}.elf ;;
        *) elf=$b/resident/$n.elf ;;
        esac
        python3 "$root/scripts/check-c906-csr.py" --elf "$elf" --out "$out/fixtures/$n.csr.tsv" || exit
        cp "$elf" "$out/fixtures/$n.elf"
        cp "$elf.map" "$out/fixtures/$n.elf.map"
    done
    for n in m2-gpio m3-wake m4-ipc m5-sem $m6 m7-spin; do cp "$b/resident/$n.bin" "$out/"; done
    [ -n "$tests" ] || exit 0
    # One image for both modes, which has the name of each, as the runner wants it.
    mkdir -p "$out/tests"
    for n in txm-tests txm-reach txm-context.0 txm-context.1 txm-fault txm-parameters fault-probe; do
        elf=$b/resident/$n.elf
        python3 "$root/scripts/check-c906-csr.py" --elf "$elf" --out "$out/tests/$n.csr.tsv" || exit
        cp "$elf" "$elf.map" "$out/tests/"
    done
    for n in txm-context txm-protection; do cp "$b/resident/txm-tests.bin" "$out/$n.bin"; done
    cp "$b/resident/txm-reach.bin" "$out/"
    exit 0
fi

make -C "$tm" THREADX_ROOT="$root" threadx_c906_defconfig >/dev/null || die "defconfig failed"
make -C "$tm" -j"$jobs" all "$@" ${trace:+TRACE=1} || die "$config: build failed"
b=$tm/build/$target/$config${trace:+"+t"}
status=0
for elf in "$b"/tm_*.map; do
    elf=${elf%.map}
    python3 "$root/scripts/check-c906-csr.py" --elf "$elf" \
        --out "$out/$(basename "$elf").csr.tsv" || status=$?
    cp "$elf" "$out/$(basename "$elf").elf"
    cp "$elf.map" "$out/"
done
cp "$b"/tm_*.bin "$out/"
cp "$b/.cflags_stamp" "$out/config"

# The metric fixtures; TXnc is measured with Thread-Metric only.
[ "$config" != TXnc ] || exit $status
fx=$out/fixtures
shift # CFG=
make -C "$root/ports/risc-v64/gnu/example_build/milkv-duo256m/fixtures" -j"$jobs" all \
    BUILD="$fx.build" CFG="$config" ${trace:+TRACE=1 TM_ROOT="$tm"} "$@" || die "$config: the fixtures failed to build"
mkdir -p "$fx"
for elf in "$fx.build"/*.elf; do
    n=$(basename "$elf" .elf)
    python3 "$root/scripts/check-c906-csr.py" --elf "$elf" --out "$fx/$n.csr.tsv" || status=$?
    cp "$elf" "$elf.map" "$fx/"
    cp "$fx.build/$n.bin" "$out/"
done
rm -rf "$fx.build"
exit $status
