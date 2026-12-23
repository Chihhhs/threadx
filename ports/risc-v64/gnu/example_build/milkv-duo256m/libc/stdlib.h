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

#ifndef MINI_STDLIB_H
#define MINI_STDLIB_H
#include <stddef.h>
void exit(int code) __attribute__((noreturn));
/* No environment here: callers keep their compile-time defaults.  */
static inline char *getenv(const char *name) { (void)name; return NULL; }
static inline long strtol(const char *s, char **end, int base)
{
    (void)base;
    if (end)
        *end = (char *)s;
    return 0;
}
#endif
