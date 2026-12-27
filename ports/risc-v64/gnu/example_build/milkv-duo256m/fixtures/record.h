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

/* Sample records of the fixtures: five little-endian 32-bit words, the sequence
   number and then t1 - t0, t2 - t0, t2b - t0 and t3 - t0. An unused word is
   REC_NONE. They are printed after the timed loop as base64 with a CRC-32 per
   4096 bytes, in the format of RTMux's tests/userland/rt-latency/rt-record.h;
   its scripts/milkv-duo/decode-samples.py reads both.

   Arguments, after the mode in tx.run=: --samples=<n>, --load (L1), --no-hpm
   (do not read event 0x24, for QEMU).  */
#ifndef RECORD_H
#define RECORD_H

#include <stdint.h>
#include <string.h>
#include "board.h"
#include "tx_api.h"

#define REC_NONE                0xffffffffu
#define REC_WARMUP              1000u

struct record { uint32_t seq, d1, d2, d2b, d3; };

/* The records lie in the memory behind the image.  */
extern struct record *records;
extern unsigned samples;

void rec_init(void *memory, unsigned default_samples);
void rec_print(const char *metric, const char *variant, const char *unit, unsigned count, unsigned warmup);

static inline uint32_t rec_span(uint64_t d)
{
    return d >= REC_NONE ? REC_NONE - 1 : (uint32_t)d;
}

/* Event 0x24: cycles with an interrupt pending and masked. 0 with --no-hpm.  */
uint64_t masked_cycles(void);
void print_event24(const char *metric, uint64_t total, unsigned long edges);

/* A pause of 50 to 150 us, spun; returns the instructions it took.  */
uint64_t random_gap(void);

/* Load L1: a thread that spins at the lowest priority.  */
#define LOAD_PRIORITY           31
void load_start(void);
void load_report(void);

void must(const char *what, UINT status);
void fail(const char *what, unsigned long at) __attribute__((noreturn));
void thread_start(TX_THREAD *thread, VOID (*entry)(ULONG), UINT priority);

#endif
