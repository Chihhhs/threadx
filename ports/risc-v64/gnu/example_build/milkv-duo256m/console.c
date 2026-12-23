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

/* Output through the SBI debug console, one call per line.  */
#include "board.h"

static char line[256];
static unsigned used;

void console_flush(void)
{
    unsigned done = 0;

    while (done < used)
    {
        struct sbiret r = sbi_call(0x4442434E, 0, used - done, (long)(line + done), 0);
        if (r.error)
            break;
        done += (unsigned)r.value;
    }
    used = 0;
}

void console_putc(int c)
{
    if (c == '\n')
        line[used++] = '\r';
    line[used++] = (char)c;
    if (c == '\n' || used >= sizeof line - 2)
        console_flush();
}

void console_puts(const char *s)
{
    while (*s)
        console_putc(*s++);
}

void console_hex(unsigned long v)
{
    int shift = 60;

    while (shift > 0 && (v >> shift) == 0)
        shift -= 4;
    for (; shift >= 0; shift -= 4)
        console_putc("0123456789abcdef"[(v >> shift) & 15]);
}

void console_dec(unsigned long v)
{
    char buf[20];
    int i = 0;

    do
        buf[i++] = (char)('0' + v % 10);
    while (v /= 10);
    while (i)
        console_putc(buf[--i]);
}
