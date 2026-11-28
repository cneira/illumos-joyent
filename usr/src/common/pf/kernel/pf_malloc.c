/* OpenBSD PF sized allocations on illumos. */

#include <sys/types.h>
#include <sys/null.h>
#include <sys/kmem.h>
#include "include/sys/malloc.h"

void *
pf_ob_malloc(size_t size, int flags)
{
	int sleep = (flags & M_NOWAIT) ? KM_NOSLEEP : KM_SLEEP;

	if (size == 0)
		size = 1;
	if (flags & M_ZERO)
		return (kmem_zalloc(size, sleep));
	return (kmem_alloc(size, sleep));
}

void *
pf_ob_mallocarray(size_t count, size_t size, int flags)
{
	if (count != 0 && size > (size_t)-1 / count)
		return (NULL);
	return (pf_ob_malloc(count * size, flags));
}

void
pf_ob_free(void *ptr, size_t size)
{
	if (ptr == NULL)
		return;
	kmem_free(ptr, size == 0 ? 1 : size);
}
