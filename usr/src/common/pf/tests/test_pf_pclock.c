#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/pclock.h>

static struct pc_lock lock = PC_LOCK_INITIALIZER();
static uint64_t value;

static void *
writer(void *unused)
{
	unsigned int gen;
	int i;

	(void)unused;
	for (i = 0; i < 100000; i++) {
		gen = pc_mprod_enter(&lock);
		value++;
		pc_mprod_leave(&lock, gen);
	}
	return (NULL);
}

int
main(void)
{
	pthread_t a, b;
	unsigned int gen, writer_gen;
	uint64_t snapshot;

	pc_lock_init(&lock);
	assert(lock.pcl_gen == 0);
	gen = pc_sprod_enter(&lock);
	assert((lock.pcl_gen & 1U) != 0);
	value = 1;
	pc_sprod_leave(&lock, gen);
	assert(lock.pcl_gen == 2);

	pc_cons_enter(&lock, &gen);
	snapshot = value;
	assert(pc_cons_leave(&lock, &gen) == 0);
	assert(snapshot == 1);

	pc_cons_enter(&lock, &gen);
	writer_gen = pc_sprod_enter(&lock);
	value = 2;
	pc_sprod_leave(&lock, writer_gen);
	assert(pc_cons_leave(&lock, &gen) == EBUSY);

	assert(pthread_create(&a, NULL, writer, NULL) == 0);
	assert(pthread_create(&b, NULL, writer, NULL) == 0);
	assert(pthread_join(a, NULL) == 0);
	assert(pthread_join(b, NULL) == 0);
	assert(value == 200002);
	assert((lock.pcl_gen & 1U) == 0);
	return (0);
}
