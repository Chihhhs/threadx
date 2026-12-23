/* Copyright (c) 2026-present Eclipse ThreadX contributors
 * SPDX-License-Identifier: MIT
 */
/* The same read by number. */
    .text
    .global _start
_start:
    csrr    t0, sstatus
    csrr    t0, 0x300
    sret
