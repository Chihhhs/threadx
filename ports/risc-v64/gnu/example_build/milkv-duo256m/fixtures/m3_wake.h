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


/* How a run of M3 ends that missed a release, here and on TXM.  */
#ifndef M3_WAKE_H
#define M3_WAKE_H

#include "record.h"

/* The wake at now was for the release at due, but the last tick was that at
   deadline. Out of line, to stay away from the timed loop.  */
static void __attribute__((cold, noinline, noreturn))
missing_release(unsigned long k, uint64_t now, uint64_t due, uint64_t deadline, uint64_t period)
{
    int late = now >= due;

    console_puts("release ");
    console_dec(k);
    console_puts(late ? ": late by " : ": early by ");
    console_dec(late ? now - due : due - now);
    console_puts(" ticks, ");
    console_dec(deadline > due ? (deadline - due) / period : 0);
    console_puts(" releases missed\n");
    fail("missing-release", k);
}

#endif
