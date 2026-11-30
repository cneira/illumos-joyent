/* OpenBSD scalar names used by the staged PF kernel sources on illumos. */
#ifndef _PF_ILLUMOS_KERNEL_COMPAT_H
#define _PF_ILLUMOS_KERNEL_COMPAT_H

#include <sys/types.h>
#include <sys/param.h>
#include <stdbool.h>

typedef uint8_t u_int8_t;
typedef uint16_t u_int16_t;
typedef uint32_t u_int32_t;
typedef uint64_t u_int64_t;

struct inpcb;
struct m_tag;

/* Both systems use 1024-byte path buffers; OpenBSD route labels use 32. */
#ifndef PATH_MAX
#define PATH_MAX MAXPATHLEN
#endif
#define RTLABEL_LEN 32

#endif
