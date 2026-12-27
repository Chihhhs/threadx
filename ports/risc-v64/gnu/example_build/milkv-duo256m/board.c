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

/* Boot arguments, identity lines and the PASS or FAIL verdict that
   scripts/milkv-duo/run.sh of RTMux reads.  */
#include <string.h>
#include "board.h"

#ifndef TX_MODE
#define TX_MODE "none"
#endif
#ifndef TX_CONFIG_NAME
#define TX_CONFIG_NAME "TX"
#endif
#ifndef TX_BUILD_ID
#define TX_BUILD_ID "unknown"
#endif

#define SBI_C906                0x09C906A0

char board_mode[32] = TX_MODE;
static char run_args[256];              /* tx.run=<mode>[,<arg>]... */

static uint32_t be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* The bootargs property of /chosen, or NULL.  */
static const char *fdt_bootargs(const uint8_t *fdt)
{
    const uint8_t *p, *end;
    const char *strings;
    int depth = 0, chosen = 0;

    if (!fdt || ((uintptr_t)fdt & 3) || be32(fdt) != 0xd00dfeed)
        return NULL;
    p = fdt + be32(fdt + 8);
    end = p + be32(fdt + 36);
    strings = (const char *)fdt + be32(fdt + 12);
    while (p + 4 <= end)
    {
        uint32_t token = be32(p);

        p += 4;
        if (token == 1)                 /* begin node */
        {
            depth++;
            if (depth == 2)
                chosen = !strcmp((const char *)p, "chosen");
            p += (strlen((const char *)p) + 4) & ~3UL;
        }
        else if (token == 2)            /* end node */
            depth--;
        else if (token == 3)            /* property */
        {
            uint32_t len = be32(p);

            if (depth == 2 && chosen && len && p[8 + len - 1] == 0 &&
                !strcmp(strings + be32(p + 4), "bootargs"))
                return (const char *)p + 8;
            p += 8 + ((len + 3) & ~3u);
        }
        else if (token != 4)            /* not a nop */
            break;
    }
    return NULL;
}

/* 1 when tx.run= carries this argument after the mode.  */
int board_arg(const char *name)
{
    size_t n = strlen(name);
    const char *p = run_args;

    while ((p = strchr(p, ',')))
    {
        p++;
        if (!strncmp(p, name, n) && (p[n] == 0 || p[n] == ','))
            return 1;
    }
    return 0;
}

/* The number of an argument like --samples=10000, or fallback. */
unsigned long board_arg_value(const char *name, unsigned long fallback)
{
    size_t n = strlen(name);
    const char *p = run_args;

    while ((p = strchr(p, ',')))
    {
        unsigned long v = 0;

        p++;
        if (strncmp(p, name, n) || p[n] != '=' || p[n + 1] < '0' || p[n + 1] > '9')
            continue;
        for (p += n + 1; *p >= '0' && *p <= '9'; p++)
            v = v * 10 + (unsigned long)(*p - '0');
        if (*p == 0 || *p == ',')
            return v;
    }
    return fallback;
}

static void counters_init(void)
{
#ifndef TX_BOARD_VIRT
    struct sbiret r;
    unsigned long sx;

    if (board_arg("noprefetch"))
    {
        r = sbi_call(SBI_C906, 0, 0, 0, 0);
        if (r.error)
            console_puts("CASE noprefetch FAIL\n");
    }
    if (board_arg("noclintee"))
    {
        r = sbi_call(SBI_C906, 1, 0, 0, 0);
        if (r.error)
            console_puts("CASE noclintee FAIL\n");
    }
    __asm__ volatile("csrr %0, 0x5c0" : "=r"(sx));      /* SXSTATUS */
    console_puts("sxstatus=");
    console_hex(sx);
    console_puts(" clintee=");
    console_putc('0' + (int)(sx >> 17 & 1));
    r = sbi_call(SBI_C906, 2, 0, 0, 0);
    console_puts(" mhint=");
    if (r.error)
        console_puts("unknown");
    else
        console_hex((unsigned long)r.value);
    console_puts("\n");
#endif
}

void board_init(unsigned long hart, const void *fdt)
{
    const char *args = fdt_bootargs(fdt), *run = args;
    size_t n = 0;

    /* Match the token, not a longer one that ends the same way.  */
    while (run && (run = strstr(run, "tx.run=")) && run != args && run[-1] != ' ')
        run++;
    if (run)
    {
        run += 7;
        while (run[n] && run[n] != ' ' && n < sizeof run_args - 1)
        {
            run_args[n] = run[n];
            n++;
        }
        n = strcspn(run_args, ",");
        if (n >= sizeof board_mode)
            n = sizeof board_mode - 1;
        memcpy(board_mode, run_args, n);
        board_mode[n] = 0;
    }

    console_puts("\nimage: config=" TX_CONFIG_NAME " build=" TX_BUILD_ID "\n");
    console_puts("boot: hart=");
    console_dec(hart);
    console_puts(" tick_hz=");
    console_dec(TX_TIMER_TICKS_PER_SECOND);
    console_puts(" timebase=");
    console_dec(TIMEBASE_HZ);
    console_puts(" args=");
    console_puts(run_args);
    console_puts("\n");
    counters_init();
    board_begin();
}

void board_begin(void)
{
    console_puts("ThreadX ");
    console_puts(board_mode);
    console_puts(": BEGIN\n");
    /* One image runs one test, except that of the module manager, which checks
       the mode itself.  */
    if (strcmp(TX_MODE, "any") && strcmp(board_mode, TX_MODE))
    {
        console_puts("CASE mode-in-image FAIL this image runs " TX_MODE "\n");
        board_finish(1);
    }
}

void board_finish(int failed)
{
    __asm__ volatile("csrci sstatus, 2");
    if (failed == 2)                    /* an output line reported an error */
        console_puts("CASE output-errors FAIL\n");
    console_puts("ThreadX ");
    console_puts(board_mode);
    console_puts(failed ? ": FAIL\n" : ": PASS\n");
    console_flush();
#ifdef TX_BOARD_VIRT
    sbi_call(0x53525354, 0, 0, 0, 0);   /* power QEMU off */
#endif
    /* On the board run.sh cuts the power; a reset would look like a crash.  */
    for (;;)
        __asm__ volatile("wfi");
}
