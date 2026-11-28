/*
 * OpenBSD PF pool allocation on illumos. Keep allocation behavior in this
 * file so the imported OpenBSD sources retain their original pool calls.
 */

#include <sys/types.h>
#include <sys/atomic.h>
#include <sys/debug.h>
#include <sys/kmem.h>
#include <sys/systm.h>
#include "include/sys/pool.h"

void
pool_init(struct pool *pool, size_t size, uint_t align, int ipl, int flags,
    const char *name, struct pool_allocator *allocator)
{
	(void)ipl;
	(void)flags;
	ASSERT(allocator == NULL);
	pool->pr_size = size;
	pool->pr_nout = 0;
	pool->pr_hardlimit = 0;
	pool->pr_hiwat = 0;
	pool->pr_cache = kmem_cache_create((char *)name, size, align,
	    NULL, NULL, NULL, NULL, NULL, 0);
	VERIFY(pool->pr_cache != NULL);
}

void
pool_destroy(struct pool *pool)
{
	VERIFY3U(pool->pr_nout, ==, 0);
	kmem_cache_destroy(pool->pr_cache);
	pool->pr_cache = NULL;
}

void *
pool_get(struct pool *pool, int flags)
{
	uint_t before;
	void *item;

	do {
		before = pool->pr_nout;
		if (before == (uint_t)-1)
			return (NULL);
		if (pool->pr_hardlimit != 0 && before >= pool->pr_hardlimit)
			return (NULL);
	} while (atomic_cas_uint(&pool->pr_nout, before, before + 1) != before);

	item = kmem_cache_alloc(pool->pr_cache,
	    (flags & PR_NOWAIT) ? KM_NOSLEEP : KM_SLEEP);
	if (item == NULL) {
		atomic_dec_uint(&pool->pr_nout);
		return (NULL);
	}
	if (flags & PR_ZERO)
		bzero(item, pool->pr_size);
	return (item);
}

void
pool_put(struct pool *pool, void *item)
{
	VERIFY(item != NULL);
	kmem_cache_free(pool->pr_cache, item);
	atomic_dec_uint(&pool->pr_nout);
}

int
pool_sethardlimit(struct pool *pool, uint_t limit)
{
	if (limit != 0 && pool->pr_nout > limit)
		return (EBUSY);
	(void) atomic_swap_uint(&pool->pr_hardlimit, limit);
	return (0);
}

void
pool_sethiwat(struct pool *pool, int pages)
{
	/* kmem caches manage their own free slabs; retain the requested value. */
	pool->pr_hiwat = pages > 0 ? (uint_t)pages : 0;
}
