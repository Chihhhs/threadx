#!/usr/bin/env python3
# Copyright (c) 2026-present Eclipse ThreadX contributors
# SPDX-License-Identifier: MIT
#
# Portions of this file were generated with AI assistance.
"""Reject M-mode instructions in an S-mode RV64 ELF.

usage: check-c906-csr.py --elf <file> --out <file>

Decodes every instruction of the executable sections and looks at the CSR
number itself, so a numeric operand is caught like a symbolic one. mret and
any CSR whose number asks for M-mode (bits 9:8 = 3) fail.

--out gets one row per CSR instruction. Exit 0: none found; 1: at least one;
2: not an RV64 ELF, or one without code.
"""

import argparse
import bisect
import struct
import sys

MRET = 0x30200073
OPS = {1: "csrrw", 2: "csrrs", 3: "csrrc", 5: "csrrwi", 6: "csrrsi", 7: "csrrci"}


class Bad(Exception):
    pass


def cstr(data, off):
    return data[off:data.index(b"\0", off)].decode("ascii", "replace")


def load(path):
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        raise Bad(str(e))
    if len(data) < 64 or data[:6] != b"\x7fELF\x02\x01" or \
            struct.unpack_from("<H", data, 18)[0] != 243:
        raise Bad(f"{path} is not a little-endian RV64 ELF")
    try:
        shoff, = struct.unpack_from("<Q", data, 40)
        shentsize, shnum = struct.unpack_from("<HH", data, 58)
        sections = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * shentsize)
                    for i in range(shnum)]
        code = [(i, s[3], data[s[4]:s[4] + s[5]]) for i, s in enumerate(sections)
                if s[1] == 1 and s[2] & 4 and s[5]]
        funcs, marks = {}, {}
        for s in sections:
            if s[1] != 2:
                continue
            for off in range(s[4], s[4] + s[5], 24):
                name, info, _, shndx, value, _ = struct.unpack_from("<IBBHQQ", data, off)
                text = cstr(data, sections[s[6]][4] + name)
                if text.startswith(("$x", "$d")):
                    marks.setdefault(shndx, []).append((value, text[1] == "d"))
                elif text and info & 15 in (0, 2):
                    funcs.setdefault(shndx, []).append((value, text))
    except (struct.error, IndexError, ValueError) as e:
        raise Bad(f"{path} is damaged: {e}")
    if not code:
        raise Bad(f"{path} has no code")
    return code, funcs, marks


def scan(code, funcs, marks):
    """Yield (address, function, instruction, csr or None, allowed)."""
    for index, base, blob in code:
        syms = sorted(funcs.get(index, []))
        mark = sorted(marks.get(index, []))
        pos = 0
        while pos + 2 <= len(blob):
            addr = base + pos
            m = bisect.bisect_right(mark, (addr, True)) - 1
            if m >= 0 and mark[m][1]:       # data inside the code
                pos = mark[m + 1][0] - base if m + 1 < len(mark) else len(blob)
                continue
            half, = struct.unpack_from("<H", blob, pos)
            if half & 3 != 3:
                pos += 2
                continue
            if pos + 4 > len(blob):
                break
            word, = struct.unpack_from("<I", blob, pos)
            pos += 4
            if word & 0x7F != 0x73:
                continue
            f = bisect.bisect_right(syms, (addr, "\x7f")) - 1
            where = syms[f][1] if f >= 0 else "?"
            if word == MRET:
                yield addr, where, "mret", None, False
            elif word >> 12 & 7 in OPS:
                csr = word >> 20
                yield addr, where, OPS[word >> 12 & 7], csr, csr >> 8 & 3 != 3


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--elf", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    try:
        rows = list(scan(*load(args.elf)))
        with open(args.out, "w") as f:
            f.write("address\tfunction\tinstruction\tcsr\tverdict\n")
            for addr, where, op, csr, ok in rows:
                f.write(f"{addr:#x}\t{where}\t{op}\t"
                        f"{'-' if csr is None else format(csr, '#05x')}\t"
                        f"{'ok' if ok else 'M-mode'}\n")
    except (Bad, OSError) as e:
        print(f"check-c906-csr: {e}", file=sys.stderr)
        return 2
    bad = [r for r in rows if not r[4]]
    for addr, where, op, csr, _ in bad:
        print(f"{args.elf}: {addr:#x} <{where}>: {op}"
              f"{'' if csr is None else f' {csr:#05x}'} needs M-mode")
    print(f"check-c906-csr: {len(rows)} CSR instructions, {len(bad)} need M-mode")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
