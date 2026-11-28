/* Basic OpenBSD pfctl spelling mapped to illumos libc and networking APIs. */
#ifndef _PF_ILLUMOS_USER_COMPAT_H
#define _PF_ILLUMOS_USER_COMPAT_H

#include <sys/types.h>
#include <sys/byteorder.h>
#include <sys/queue.h>
#include <netinet/in.h>
#include <stdint.h>
#include <strings.h>
#include <time.h>
#include "pf_icmp_compat.h"
#include "pf_ip_compat.h"

typedef uint8_t u_int8_t;
typedef uint16_t u_int16_t;
typedef uint32_t u_int32_t;
typedef uint64_t u_int64_t;

#ifndef RTLABEL_LEN
#define RTLABEL_LEN 32
#endif
#ifndef RT_TABLEID_MAX
#define RT_TABLEID_MAX 255
#endif
#ifndef IFQ_MAXPRIO
#define IFQ_MAXPRIO 7
#endif
#ifndef __dead
#define __dead __attribute__((__noreturn__))
#endif

/* illumos CLOCK_MONOTONIC counts elapsed time since boot. */
#ifndef CLOCK_BOOTTIME
#define CLOCK_BOOTTIME CLOCK_MONOTONIC
#endif

#ifndef HTONL
#define HTONL(value) ((value) = htonl(value))
#endif
#ifndef htobe64
#define htobe64(value) htonll(value)
#endif
#ifndef betoh64
#define betoh64(value) ntohll(value)
#endif

#ifndef TAILQ_CONCAT
#define TAILQ_CONCAT(head1, head2, field) do { \
	if (!TAILQ_EMPTY(head2)) { \
		*(head1)->tqh_last = (head2)->tqh_first; \
		(head2)->tqh_first->field.tqe_prev = (head1)->tqh_last; \
		(head1)->tqh_last = (head2)->tqh_last; \
		TAILQ_INIT(head2); \
	} \
} while (0)
#endif

int uid_from_user(const char *, uid_t *);
int gid_from_group(const char *, gid_t *);
uint64_t pf_illumos_physmem_bytes(void);

#endif /* _PF_ILLUMOS_USER_COMPAT_H */
