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

#include "board.h"

static void (*handlers[PLIC_NDEV + 1])(void);

void plic_init(void)
{
    unsigned i, irq;

    for (i = 0; i <= PLIC_NDEV / 32; i++)
        REG32(PLIC_ENABLE(i)) = 0;
    REG32(PLIC_THRESHOLD) = 0;

    for (irq = 1; irq <= PLIC_NDEV; irq++)
        if (handlers[irq])
        {
            REG32(PLIC_PRIORITY(irq)) = 1;
            REG32(PLIC_ENABLE(irq / 32)) |= 1u << (irq % 32);
        }
}

/* Called before or after plic_init().  */
void plic_attach(unsigned irq, void (*isr)(void))
{
    if (irq == 0 || irq > PLIC_NDEV)
        return;
    handlers[irq] = isr;
    REG32(PLIC_PRIORITY(irq)) = 1;
    REG32(PLIC_ENABLE(irq / 32)) |= 1u << (irq % 32);
}

void plic_dispatch(void)
{
    uint32_t irq = REG32(PLIC_CLAIM);

    /* 0: the source went away between the trap and the claim.  */
    if (irq == 0)
        return;
    if (irq <= PLIC_NDEV && handlers[irq])
        handlers[irq]();
    REG32(PLIC_CLAIM) = irq;
}
