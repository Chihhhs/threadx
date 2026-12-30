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

/* The pause between two edges, for code in any mode that may read time and
   instret: the plain fixtures and the modules.  */
#ifndef GAP_H
#define GAP_H

#include <stdint.h>
#include "board.h"

static inline uint64_t instret(void)
{
    uint64_t v;

    __asm__ volatile("rdinstret %0" : "=r"(v));
    return v;
}

/* 50 to 150 us, spun; returns the instructions it took.  */
static inline uint64_t gap_spin(void)
{
    static uint32_t rnd = 2463534242u;
    uint64_t gap, start, before = instret();

    rnd ^= rnd << 13;
    rnd ^= rnd >> 17;
    rnd ^= rnd << 5;
    gap = TIMEBASE_HZ / 20000 + rnd % (2 * (TIMEBASE_HZ / 20000));
    for (start = rdtime(); rdtime() - start < gap; )
        ;
    return instret() - before;
}

#endif
