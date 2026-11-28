#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/ioccom.h>
#include <net/if.h>
#include <net/pfvar.h>

_Static_assert(sizeof (struct pfioc_rule) > 255,
    "PF rule ioctl no longer exercises the 13-bit argument length");
_Static_assert(DIOCADDRULE ==
    (0xc0004404U | ((sizeof (struct pfioc_rule) & 0x1fffU) << 16)),
    "staged PF rule ioctl differs from OpenBSD encoding");
_Static_assert(DIOCADDRULE != _IOWR('D', 4, struct pfioc_rule),
    "PF rule ioctl accidentally uses the illumos size mask");

int
main(void)
{
	return (0);
}
