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

/* The interrupt source of tm_cause_interrupt(): a GPIO output jumpered to an
   input on the board, the RTC alarm on QEMU virt.  */
#include "board.h"

static void (*source_handler)(void);

#ifdef TX_TRAP_STAMP
volatile uint64_t irq_source_cycle;
#define ISR_STAMP()             (irq_source_cycle = rdcycle())
#else
#define ISR_STAMP()             ((void)0)
#endif

#if defined(TX_UNWIRED)

void irq_source_init(void (*handler)(void)) { source_handler = handler; }
void irq_source_prepare(void) {}
void irq_source_fire(void) {}

#elif defined(TX_BOARD_VIRT)

#define RTC_ALARM_LOW           (RTC_BASE + 0x08)
#define RTC_ALARM_HIGH          (RTC_BASE + 0x0c)
#define RTC_IRQ_ENABLED         (RTC_BASE + 0x10)
#define RTC_CLEAR_INTERRUPT     (RTC_BASE + 0x1c)

static void source_isr(void)
{
    ISR_STAMP();
    REG32(RTC_CLEAR_INTERRUPT) = 1;
    source_handler();
}

void irq_source_init(void (*handler)(void))
{
    source_handler = handler;
    REG32(RTC_CLEAR_INTERRUPT) = 1;
    REG32(RTC_IRQ_ENABLED) = 1;
    plic_attach(RTC_IRQ, source_isr);
}

void irq_source_prepare(void) {}

void irq_source_fire(void)
{
    /* An alarm in the past goes off at once.  */
    REG32(RTC_ALARM_HIGH) = 0;
    REG32(RTC_ALARM_LOW) = 1;
}

#else

/* Synopsys DesignWare APB GPIO, port A.  */
#define GPIO_DR                 (GPIO_BASE + 0x00)
#define GPIO_DDR                (GPIO_BASE + 0x04)
#define GPIO_INTEN              (GPIO_BASE + 0x30)
#define GPIO_INTMASK            (GPIO_BASE + 0x34)
#define GPIO_INTTYPE            (GPIO_BASE + 0x38)
#define GPIO_POLARITY           (GPIO_BASE + 0x3c)
#define GPIO_DEBOUNCE           (GPIO_BASE + 0x48)
#define GPIO_EOI                (GPIO_BASE + 0x4c)

#define OUT                     (1u << GPIO_OUT_BIT)
#define IN                      (1u << GPIO_IN_BIT)

/* The data register with the output high. Raising and lowering the line are
   then one store each: a load of the register would count as latency. Nothing
   else may change an output of the bank meanwhile.  */
static uint32_t dr_high;

static void source_isr(void)
{
    ISR_STAMP();
    REG32(GPIO_EOI) = IN;
    /* The falling edge does not interrupt; it arms the next rising one.  */
    REG32(GPIO_DR) = dr_high & ~OUT;
    __asm__ volatile("fence" ::: "memory");
    source_handler();
}

void irq_source_prepare(void)
{
    dr_high = REG32(GPIO_DR) | OUT;
}

void irq_source_init(void (*handler)(void))
{
    source_handler = handler;
    REG32(GPIO_INTMASK) |= IN;
    REG32(GPIO_DR) &= ~OUT;
    REG32(GPIO_DDR) = (REG32(GPIO_DDR) | OUT) & ~IN;
    REG32(GPIO_DEBOUNCE) &= ~IN;
    REG32(GPIO_INTTYPE) |= IN;          /* edge */
    REG32(GPIO_POLARITY) |= IN;         /* rising */
    REG32(GPIO_INTEN) |= IN;
    REG32(GPIO_EOI) = IN;
    irq_source_prepare();
    plic_attach(GPIO_IRQ, source_isr);
    REG32(GPIO_INTMASK) &= ~IN;
    __asm__ volatile("fence" ::: "memory");
}

void irq_source_fire(void)
{
    REG32(GPIO_DR) = dr_high;
    __asm__ volatile("fence" ::: "memory");
}

#endif
