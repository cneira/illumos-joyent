#include <sys/types.h>
#include <sys/ioccom.h>
#include "pf_ioccom.h"

/* OpenBSD encodes all 13 size bits, including the 0x100 bit illumos drops. */
typedef char pf_large_arg[0x401];
_Static_assert(PF_IOWR('D', 4, pf_large_arg) == 0xc4014404U,
    "PF ioctl encoding differs from OpenBSD");
_Static_assert((uint32_t)_IOWR('D', 4, pf_large_arg) !=
    PF_IOWR('D', 4, pf_large_arg), "PF ioctl must not use native encoding");
_Static_assert(PF_IO('D', 1) == 0x20004401U,
    "PF no-argument ioctl encoding differs from OpenBSD");

int
main(void)
{
	return (0);
}
