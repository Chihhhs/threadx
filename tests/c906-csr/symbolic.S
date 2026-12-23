/* Copyright (c) 2026-present Eclipse ThreadX contributors
 * SPDX-License-Identifier: MIT
 */
/* A symbolic mstatus read. */
    .text
    .global _start
_start:
    csrr    t0, sstatus
    csrr    t0, mstatus
    sret
