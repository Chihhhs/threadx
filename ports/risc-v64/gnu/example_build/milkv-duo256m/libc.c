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

#include <string.h>

int errno;

/* Do not let the compiler turn these loops into calls to themselves.  */
#define PLAIN __attribute__((optimize("no-tree-loop-distribute-patterns")))

PLAIN void *memcpy(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;

    if ((((size_t)a | (size_t)b) & 7) == 0)
        for (; n >= 8; n -= 8, a += 8, b += 8)
            *(unsigned long *)a = *(const unsigned long *)b;
    while (n--)
        *a++ = *b++;
    return d;
}

PLAIN void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;

    if (a <= b)
        return memcpy(d, s, n);         /* memcpy copies upward */
    while (n--)
        a[n] = b[n];
    return d;
}

PLAIN void *memset(void *d, int c, size_t n)
{
    unsigned char *a = d;

    while (n--)
        *a++ = (unsigned char)c;
    return d;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;

    for (; n; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

PLAIN size_t strlen(const char *s)
{
    size_t n = 0;

    while (s[n])
        n++;
    return n;
}

size_t strcspn(const char *s, const char *reject)
{
    size_t n = 0;

    while (s[n] && !strchr(reject, s[n]))
        n++;
    return n;
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++)
        if (*a != *b || !*a)
            return (unsigned char)*a - (unsigned char)*b;
    return 0;
}

int strcmp(const char *a, const char *b)
{
    return strncmp(a, b, (size_t)-1);
}

char *strchr(const char *s, int c)
{
    for (;; s++)
    {
        if (*s == (char)c)
            return (char *)s;
        if (!*s)
            return NULL;
    }
}

char *strstr(const char *s, const char *t)
{
    size_t n = strlen(t);

    for (; *s; s++)
        if (!strncmp(s, t, n))
            return (char *)s;
    return n ? NULL : (char *)s;
}
