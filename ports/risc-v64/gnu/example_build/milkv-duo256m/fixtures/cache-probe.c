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

/* Miss rates of the L1 caches against working-set size and against the number
   of lines that share a physical set index: the program of RTMux's
   tests/userland/rt-latency/cache-probe.c, whose rows cache-fit.py reads.
   Addresses are physical here, so no query is needed.  */
#include "record.h"

#define LINE                    64u
#define PAGE                    4096u
#define ACCESSES                10000u
#define REPS                    30
#define MAX_WS                  (256u * 1024u)
#define MAX_WAYS                9u
#define POOL_BYTES              (512u * PAGE)

struct pool { unsigned char *base; int code, alloc; };

extern void cache_chase_i(const uintptr_t *targets);
extern void cache_chase_ret(void);
extern const unsigned char cache_chase_slot[LINE];

static const unsigned set_counts[] = {64, 128, 256, 512, 1024};
static uint32_t line_off[MAX_WS / LINE];
static uintptr_t targets[ACCESSES + 1], warm[2 * (MAX_WS / LINE) + 1];
static TX_THREAD thread;
static unsigned char *memory_start;
static uint64_t rng = 20261217;
static int no_hpm;

static uint32_t rnd(uint32_t n)
{
    rng ^= rng >> 12;
    rng ^= rng << 25;
    rng ^= rng >> 27;
    return (uint32_t)((rng * 0x2545f4914f6cdd1dULL) >> 32) % n;
}

static inline uint64_t misses(int code)
{
    uint64_t v;

    if (no_hpm)
        return 0;
    if (code)
        __asm__ volatile("csrr %0, hpmcounter3" : "=r"(v));
    else
        __asm__ volatile("csrr %0, hpmcounter4" : "=r"(v));
    return v;
}

static void value(const char *name, unsigned long v)
{
    console_puts(name);
    console_dec(v);
}

static void row(int code, const char *sweep, unsigned sets, unsigned x, int alloc, int rep, uint64_t m)
{
    console_puts("cache-probe: row cache=");
    console_putc(code ? 'i' : 'd');
    console_puts(" sweep=");
    console_puts(sweep);
    value(" sets=", sets);
    value(" x=", x);
    value(" alloc=", (unsigned long)alloc);
    value(" rep=", (unsigned long)rep);
    value(" accesses=", ACCESSES);
    value(" misses=", m);
    console_puts("\n");
}

static void print_lines(const struct pool *p, unsigned n)
{
    unsigned i, k;

    for (i = 0; i < n; i += k)
    {
        for (k = 1; i + k < n && line_off[i + k] == line_off[i] + k * LINE; k++)
            ;
        value("cache-probe: lines alloc=", (unsigned long)p->alloc);
        console_puts(p->code ? " cache=i pa=" : " cache=d pa=");
        console_hex((unsigned long)(p->base + line_off[i]));
        value(" count=", k);
        console_puts("\n");
    }
}

/* A fresh random cycle over the n lines, two passes to warm up, then ACCESSES
   accesses. Returns the misses of the last part.  */
static uint64_t chase(const struct pool *p, unsigned n)
{
    uint64_t m0;
    unsigned i;
    void **q;

    for (i = n - 1; i > 0; i--)
    {
        unsigned j = rnd(i + 1);
        uint32_t t = line_off[i];

        line_off[i] = line_off[j];
        line_off[j] = t;
    }
    if (p->code)
    {
        for (i = 0; i < 2 * n; i++)
            warm[i] = (uintptr_t)p->base + line_off[i % n];
        warm[2 * n] = (uintptr_t)cache_chase_ret;
        for (i = 0; i < ACCESSES; i++)
            targets[i] = (uintptr_t)p->base + line_off[i % n];
        targets[ACCESSES] = (uintptr_t)cache_chase_ret;
        cache_chase_i(warm);
        m0 = misses(1);
        cache_chase_i(targets);
        return misses(1) - m0;
    }
    for (i = 0; i < n; i++)
        *(void **)(p->base + line_off[i]) = p->base + line_off[(i + 1) % n];
    q = (void **)(p->base + line_off[0]);
    for (i = 0; i < 2 * n; i++)
        q = *(void *volatile *)q;
    m0 = misses(0);
    for (i = 0; i < ACCESSES; i++)
        q = *(void *volatile *)q;
    m0 = misses(0) - m0;
    __asm__ volatile("" :: "r"(q));
    return m0;
}

static void run_case(const struct pool *p, const char *sweep, unsigned sets, unsigned x, unsigned n)
{
    int rep;

    print_lines(p, n);
    for (rep = 0; rep < REPS; rep++)
    {
        uint64_t m = chase(p, n);

        row(p->code, sweep, sets, x, p->alloc, rep, m);
    }
}

static VOID entry(ULONG input)
{
    struct pool pools[4];
    unsigned i, s, k;
    int rep, code;
    uint32_t o;

    (void)input;
    for (i = 0; i < 4; i++)
    {
        pools[i].base = memory_start + i * POOL_BYTES;
        pools[i].code = i & 1;
        pools[i].alloc = i / 2;
        memset(pools[i].base, 0, POOL_BYTES);
        if (pools[i].code)
            for (o = 0; o < POOL_BYTES; o += LINE)
                memcpy(pools[i].base + o, cache_chase_slot, LINE);
    }
    __asm__ volatile("fence.i" ::: "memory");

    /* No memory access: what the counters show here is noise.  */
    for (rep = 0; rep < REPS; rep++)
        for (code = 0; code < 2; code++)
        {
            uint64_t m0 = misses(code), n = ACCESSES;

            __asm__ volatile("1: addi %0, %0, -1\n bnez %0, 1b" : "+r"(n));
            row(code, "alu", 0, 0, 0, rep, misses(code) - m0);
        }
    for (i = 0; i < 4; i++)
    {
        /* Consecutive physical pages cover the sets of any way size evenly.  */
        for (k = 4096; k <= MAX_WS; k *= 2)
        {
            for (s = 0; s < k / LINE; s++)
                line_off[s] = s * LINE;
            run_case(&pools[i], "size", 0, k, k / LINE);
        }
        for (s = 0; s < sizeof set_counts / sizeof set_counts[0]; s++)
        {
            /* Mid-page, away from the lines the program and its stack favour.  */
            unsigned sets = set_counts[s], idx = sets / 2 + 5, n = 0;
            uint32_t pick[MAX_WAYS];

            for (o = 0; o < POOL_BYTES && n < MAX_WAYS; o += LINE)
                if (((uintptr_t)pools[i].base + o) / LINE % sets == idx)
                    pick[n++] = o;
            if (n < MAX_WAYS)
                fail("lines-of-a-set", sets);
            for (k = 1; k <= MAX_WAYS; k++)
            {
                memcpy(line_off, pick, k * sizeof pick[0]);
                run_case(&pools[i], "conflict", sets, k, k);
            }
        }
    }
    board_finish(0);
}

VOID tx_application_define(VOID *memory)
{
    memory_start = (unsigned char *)(((uintptr_t)memory + PAGE - 1) & ~(uintptr_t)(PAGE - 1));
    no_hpm = board_arg("--no-hpm");
    thread_start(&thread, entry, 1);
}
