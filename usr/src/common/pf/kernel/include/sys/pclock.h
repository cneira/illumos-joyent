/* OpenBSD PF producer/consumer lock contract for illumos. */
#ifndef _PF_ILLUMOS_PCLOCK_H
#define _PF_ILLUMOS_PCLOCK_H

struct pc_lock {
	volatile unsigned int pcl_gen;
};

#define PC_LOCK_INITIALIZER() { .pcl_gen = 0 }

void pc_lock_init(struct pc_lock *);
unsigned int pc_sprod_enter(struct pc_lock *);
void pc_sprod_leave(struct pc_lock *, unsigned int);
unsigned int pc_mprod_enter(struct pc_lock *);
void pc_mprod_leave(struct pc_lock *, unsigned int);
void pc_cons_enter(struct pc_lock *, unsigned int *);
int pc_cons_leave(struct pc_lock *, unsigned int *);

#endif
