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

/* What tm-operation.c and tm_report.c of the Thread-Metric tree need in a traced
   fixture, for code in S-mode: the plain fixtures and the resident of M7.  */
#include <stdlib.h>
#include "board.h"
#include "tm_api.h"

void tm_putchar(int c)
{
    console_putc(c);
}

void exit(int code)
{
    board_finish(code != 0);
}
