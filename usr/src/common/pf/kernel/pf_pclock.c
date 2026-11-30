/* Producer/consumer generation lock for the OpenBSD PF limit counters. */

#include <sys/errno.h>
#include "include/sys/pclock.h"

void
pc_lock_init(struct pc_lock *lock)
{
	__atomic_store_n(&lock->pcl_gen, 0, __ATOMIC_SEQ_CST);
}

unsigned int
pc_sprod_enter(struct pc_lock *lock)
{
	unsigned int gen = __atomic_load_n(&lock->pcl_gen, __ATOMIC_SEQ_CST);

	__atomic_store_n(&lock->pcl_gen, gen + 1, __ATOMIC_SEQ_CST);
	return (gen + 1);
}

void
pc_sprod_leave(struct pc_lock *lock, unsigned int gen)
{
	__atomic_store_n(&lock->pcl_gen, gen + 1, __ATOMIC_SEQ_CST);
}

unsigned int
pc_mprod_enter(struct pc_lock *lock)
{
	unsigned int gen;

	for (;;) {
		gen = __atomic_load_n(&lock->pcl_gen, __ATOMIC_SEQ_CST);
		if (gen & 1U)
			continue;
		if (__atomic_compare_exchange_n(&lock->pcl_gen, &gen, gen + 1,
		    0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
			return (gen + 1);
	}
}

void
pc_mprod_leave(struct pc_lock *lock, unsigned int gen)
{
	__atomic_store_n(&lock->pcl_gen, gen + 1, __ATOMIC_SEQ_CST);
}

void
pc_cons_enter(struct pc_lock *lock, unsigned int *genp)
{
	unsigned int gen;

	do {
		gen = __atomic_load_n(&lock->pcl_gen, __ATOMIC_SEQ_CST);
	} while (gen & 1U);
	*genp = gen;
}

int
pc_cons_leave(struct pc_lock *lock, unsigned int *genp)
{
	unsigned int gen;

	do {
		gen = __atomic_load_n(&lock->pcl_gen, __ATOMIC_SEQ_CST);
	} while (gen & 1U);
	if (gen == *genp)
		return (0);
	*genp = gen;
	return (EBUSY);
}
