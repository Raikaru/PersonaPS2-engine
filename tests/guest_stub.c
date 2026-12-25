/* The guest block for tests: plain host memory. A port links src/platform/guest.c instead. */
#include <stdio.h>
#include <stdlib.h>
#include "p4pc/guest.h"

#ifndef P4_GUEST_SIZE
#error "the tests are built for a 64-bit host"
#endif

static uint8_t block[P4_GUEST_SIZE];
uint8_t *p4_guest_base = block;

void *p4_g2h_slow(uint32_t a)
{
    if (a == 0)
        return NULL;
    fprintf(stderr, "guest_stub: address 0x%08x is outside guest memory\n", a);
    abort();
}

uint32_t p4_h2g_slow(const void *p)
{
    if (p == NULL)
        return 0;
    fprintf(stderr, "guest_stub: %p is not guest memory\n", p);
    abort();
}
