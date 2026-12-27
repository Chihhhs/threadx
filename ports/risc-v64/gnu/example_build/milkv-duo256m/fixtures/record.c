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

#include "record.h"

#define BLOCK                   4096u
#define STACKS                  4

struct record *records;
unsigned samples;

static ULONG64 stacks[STACKS][512];
static unsigned stacks_used;
static TX_THREAD load_thread;
static volatile uint64_t load_instret;
static int no_hpm;


int main(void)
{
    tx_kernel_enter();
    return 0;
}

void fail(const char *what, unsigned long at)
{
    __asm__ volatile("csrci sstatus, 2");
    console_puts("CASE ");
    console_puts(what);
    console_puts(" FAIL at ");
    console_dec(at);
    console_puts("\n");
    board_finish(1);
}

void must(const char *what, UINT status)
{
    if (status != TX_SUCCESS)
        fail(what, status);
}

void thread_start(TX_THREAD *thread, VOID (*entry)(ULONG), UINT priority)
{
    if (stacks_used == STACKS)
        fail("stacks", stacks_used);
    must("thread", tx_thread_create(thread, "fixture", entry, 0, stacks[stacks_used], sizeof stacks[0],
                                    priority, priority, TX_NO_TIME_SLICE, TX_AUTO_START));
    stacks_used++;
}


/* The memory is written here once, so that the first use of a record in the
   timed loop is like every other.  */
void rec_init(void *memory, unsigned default_samples)
{
    records = (struct record *)(((uintptr_t)memory + 4095) & ~4095UL);
    samples = (unsigned)board_arg_value("--samples", default_samples);
    if (samples == 0 || samples > 4000000)
        fail("samples", samples);
    memset(records, 0xff, samples * sizeof *records);
    no_hpm = board_arg("--no-hpm");
}

static uint32_t crc32(const unsigned char *p, unsigned n)
{
    uint32_t c = 0xffffffffu;
    int i;

    while (n--)
    {
        c ^= *p++;
        for (i = 0; i < 8; i++)
            c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}

static void field(const char *name, const char *value)
{
    console_puts(name);
    console_puts(value);
}

static void base64_line(const unsigned char *p, unsigned n)
{
    static const char digit[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned i;

    console_puts("R ");
    for (i = 0; i < n; i += 3)
    {
        uint32_t v = (uint32_t)p[i] << 16 | (i + 1 < n ? (uint32_t)p[i + 1] << 8 : 0) |
                     (i + 2 < n ? (uint32_t)p[i + 2] : 0);

        console_putc(digit[v >> 18]);
        console_putc(digit[v >> 12 & 63]);
        console_putc(i + 1 < n ? digit[v >> 6 & 63] : '=');
        console_putc(i + 2 < n ? digit[v & 63] : '=');
    }
    console_puts("\n");
}

void rec_print(const char *metric, const char *variant, const char *unit, unsigned count, unsigned warmup)
{
    const unsigned char *p = (const unsigned char *)records;
    unsigned long left = count * sizeof *records;
    unsigned block, n, at;
    int shift;

    field("RECORDS begin metric=", metric);
    field(" variant=", variant);
    console_puts(" count=");
    console_dec(count);
    console_puts(" warmup=");
    console_dec(warmup);
    field(" unit=", unit);
    console_puts("\n");
    for (block = 0; left; block++, p += n, left -= n)
    {
        uint32_t crc;

        n = left < BLOCK ? (unsigned)left : BLOCK;
        for (at = 0; at < n; at += 57)
            base64_line(p + at, n - at < 57 ? n - at : 57);
        crc = crc32(p, n);
        console_puts("C ");
        console_dec(block);
        console_puts(" ");
        for (shift = 28; shift >= 0; shift -= 4)        /* always 8 digits */
            console_putc("0123456789abcdef"[crc >> shift & 15]);
        console_puts("\n");
    }
    field("RECORDS end metric=", metric);
    console_puts(" blocks=");
    console_dec(block);
    console_puts("\n");
}


uint64_t masked_cycles(void)
{
    uint64_t v = 0;

    if (!no_hpm)
        __asm__ volatile("csrr %0, hpmcounter5" : "=r"(v));
    return v;
}

void print_event24(const char *metric, uint64_t total, unsigned long edges)
{
    if (no_hpm)
        return;
    field("EVENT24 metric=", metric);
    console_puts(" total=");
    console_dec(total);
    console_puts(" edges=");
    console_dec(edges);
    console_puts("\n");
}

static uint64_t instret(void)
{
    uint64_t v;

    __asm__ volatile("rdinstret %0" : "=r"(v));
    return v;
}

uint64_t random_gap(void)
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


static VOID load_entry(ULONG input)
{
    (void)input;
    for (;;)
    {
        /* instret counts the whole hart: keep only a stretch without a switch.  */
        uint64_t t = rdtime(), i = instret();
        volatile int k;

        for (k = 0; k < 64; k++)
            ;
        i = instret() - i;
        if (rdtime() - t < TIMEBASE_HZ / 100000)
            load_instret += i;
    }
}

void load_start(void)
{
    if (board_arg("--load"))
        thread_start(&load_thread, load_entry, LOAD_PRIORITY);
}

void load_report(void)
{
    if (!board_arg("--load"))
        return;
    console_puts("LOAD L1 instret=");
    console_dec(load_instret);
    console_puts("\n");
}
