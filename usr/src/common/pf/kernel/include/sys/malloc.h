/* OpenBSD PF allocation calls mapped to illumos kmem. */
#ifndef _PF_ILLUMOS_MALLOC_H
#define _PF_ILLUMOS_MALLOC_H

#include <sys/types.h>

#define M_WAITOK    0x0001
#define M_NOWAIT    0x0002
#define M_CANFAIL   0x0004
#define M_ZERO      0x0008

/* Allocation tags are retained at call sites for upstream source parity. */
#define M_DEVBUF    2
#define M_RTABLE    5
#define M_PF        6

void *pf_ob_malloc(size_t, int);
void *pf_ob_mallocarray(size_t, size_t, int);
void pf_ob_free(void *, size_t);

#define malloc(size, type, flags) pf_ob_malloc((size), (flags))
#define mallocarray(count, size, type, flags) \
    pf_ob_mallocarray((count), (size), (flags))
#define free(ptr, type, size) pf_ob_free((ptr), (size))

#endif
