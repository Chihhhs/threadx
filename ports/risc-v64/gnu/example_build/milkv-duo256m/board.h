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

#ifndef BOARD_H
#define BOARD_H

/* TX_BOARD_VIRT selects QEMU virt. It only shows that the code is correct;
   no timing taken there supports a conclusion.  */
#ifdef TX_BOARD_VIRT
#include "board-virt.h"
#else
#include "board-milkv.h"
#endif

#define PLIC_S_CONTEXT          1       /* hart 0: M is context 0, S is 1 */
#define PLIC_PRIORITY(irq)      (PLIC_BASE + 4UL * (irq))
#define PLIC_ENABLE(word)       (PLIC_BASE + 0x2000UL + 0x80UL * PLIC_S_CONTEXT + 4UL * (word))
#define PLIC_THRESHOLD          (PLIC_BASE + 0x200000UL + 0x1000UL * PLIC_S_CONTEXT)
#define PLIC_CLAIM              (PLIC_THRESHOLD + 4)

#ifndef TX_TIMER_TICKS_PER_SECOND
#define TX_TIMER_TICKS_PER_SECOND 1000
#endif

#ifndef __ASSEMBLER__
#include <stdint.h>

/* The module manager's resident maps the devices at an offset.  */
#ifndef TX_DEVICE_ALIAS
#define TX_DEVICE_ALIAS         0UL
#endif

#define REG32(a)                (*(volatile uint32_t *)((uintptr_t)(a) + TX_DEVICE_ALIAS))

static inline uint64_t rdtime(void)
{
    uint64_t t;
    __asm__ volatile("rdtime %0" : "=r"(t));
    return t;
}

static inline uint64_t rdcycle(void)
{
    uint64_t t;
    __asm__ volatile("rdcycle %0" : "=r"(t));
    return t;
}

/* Stamps of the measurement fixtures and the traced build; no other has them.  */
#if defined(TX_TRAP_STAMP) || defined(TM_TRACE)
extern volatile uint64_t trap_entry_cycle;      /* t1, tx_initialize_low_level.S */
#endif
#ifdef TX_TRAP_STAMP
extern volatile uint64_t irq_source_cycle;      /* t2, gpio.c */
extern void (*volatile trap_done)(unsigned long cause); /* before the context restore */
#endif

/* sbi.c */
struct sbiret { long error; long value; };
struct sbiret sbi_call(long eid, long fid, long a0, long a1, long a2);
void sbi_set_timer(uint64_t deadline);

/* console.c */
void console_putc(int c);
void console_flush(void);
void console_puts(const char *s);
void console_hex(unsigned long v);
void console_dec(unsigned long v);

/* plic.c */
void plic_init(void);
void plic_attach(unsigned irq, void (*isr)(void));
void plic_dispatch(void);

/* hwtimer.c */
void hwtimer_init(void);
void hwtimer_handler(void);
extern volatile uint64_t hwtimer_deadline;      /* comparator of the last tick */

/* gpio.c: one interrupt per irq_source_fire(). A program that fires without
   having called irq_source_init() itself, such as a module whose resident did,
   has its own copy of gpio.c and calls irq_source_prepare() first.  */
void irq_source_init(void (*handler)(void));
void irq_source_prepare(void);
void irq_source_fire(void);

/* board.c */
extern char board_mode[32];
int board_arg(const char *name);
unsigned long board_arg_value(const char *name, unsigned long fallback);
void board_init(unsigned long hart, const void *fdt);
void board_begin(void);
void board_finish(int failed) __attribute__((noreturn));
#endif

#endif
