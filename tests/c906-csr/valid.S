/* Copyright (c) 2026-present Eclipse ThreadX contributors
 * SPDX-License-Identifier: MIT
 */
/* S-mode CSRs only, with M-mode encodings as data. */
    .text
    .global _start
_start:
    csrr    t0, sstatus
    csrw    0x105, t0
    csrr    t1, 0x5c0
    rdtime  t2
    sret
    .word   0x30200073
    .word   0x300022f3
