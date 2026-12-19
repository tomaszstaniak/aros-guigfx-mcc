/* SPDX-License-Identifier: MIT */
/* What the class and the zunekit code it uses need from a C library,
 * without one: a library has no C runtime of its own. Built with
 * -fno-tree-loop-distribute-patterns (see build.sh): otherwise GCC turns
 * the loops below into calls to memset() and memcpy(), that is, to
 * themselves. */
#include <exec/memory.h>
#include <proto/exec.h>
#include <stddef.h>

void *gg_malloc(size_t n)
{
    return n ? AllocVec(n, MEMF_ANY) : NULL;
}

void gg_free(void *p)
{
    if (p) FreeVec(p);
}

void *memset(void *d, int c, size_t n)
{
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}

void *memcpy(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    while (n--) *a++ = *b++;
    return d;
}

void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    if (a < b) while (n--) *a++ = *b++;
    else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}

int memcmp(const void *x, const void *y, size_t n)
{
    const unsigned char *a = x, *b = y;
    for (; n; n--, a++, b++)
        if (*a != *b) return *a - *b;
    return 0;
}
