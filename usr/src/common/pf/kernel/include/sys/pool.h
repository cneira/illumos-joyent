/*
 * OpenBSD PF pool contract backed by illumos kmem caches.
 * This header is used only while compiling the PF kernel sources.
 */

#ifndef _PF_ILLUMOS_POOL_H
#define _PF_ILLUMOS_POOL_H

#include <sys/types.h>
#include <sys/kmem.h>

#define PR_WAITOK       0x0001
#define PR_NOWAIT       0x0002
#define PR_LIMITFAIL    0x0004
#define PR_ZERO         0x0008

struct pool_allocator;

/* OpenBSD source names must not collide with illumos kernel pool symbols. */
#define pool_init pf_ob_pool_init
#define pool_destroy pf_ob_pool_destroy
#define pool_get pf_ob_pool_get
#define pool_put pf_ob_pool_put
#define pool_sethardlimit pf_ob_pool_sethardlimit
#define pool_sethiwat pf_ob_pool_sethiwat

struct pool {
	kmem_cache_t *pr_cache;
	size_t pr_size;
	volatile uint_t pr_nout;
	volatile uint_t pr_hardlimit;
	uint_t pr_hiwat;
};

void pool_init(struct pool *, size_t, uint_t, int, int, const char *,
    struct pool_allocator *);
void pool_destroy(struct pool *);
void *pool_get(struct pool *, int);
void pool_put(struct pool *, void *);
int pool_sethardlimit(struct pool *, uint_t);
void pool_sethiwat(struct pool *, int);

#endif
