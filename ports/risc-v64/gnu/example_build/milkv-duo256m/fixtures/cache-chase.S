/***************************************************************************
 * Copyright (c) 2026-present Eclipse ThreadX contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * SPDX-License-Identifier: MIT
 **************************************************************************/

// Portions of this file were generated with AI assistance.

/* Code for the instruction chase of cache-probe.c. The next target comes from
   data, so the order is free; the I-cache miss event does not count that load.  */
    .option norvc
    .option norelax
    .text

/* void cache_chase_i(const uintptr_t *targets): the last is cache_chase_ret.  */
    .global cache_chase_i
cache_chase_i:
    ld      t0, 0(a0)
    addi    a0, a0, 8
    jr      t0

    .global cache_chase_ret
cache_chase_ret:
    ret

/* One jump per 64-byte line, copied to every line of the pool.  */
    .balign 64
    .global cache_chase_slot
cache_chase_slot:
    ld      t0, 0(a0)
    addi    a0, a0, 8
    jr      t0
    .balign 64
