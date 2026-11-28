/* OpenBSD PF endian operations on illumos kernel byte-order primitives. */
#ifndef _PF_ILLUMOS_ENDIAN_H
#define _PF_ILLUMOS_ENDIAN_H

#include <sys/types.h>
#include <sys/byteorder.h>
#include <sys/systm.h>

/* OpenBSD's bounds annotations are compile-time checks, not an ABI. */
#ifndef __bounded
#define __bounded(args)
#endif

#define swap16(value) BSWAP_16(value)

static inline uint64_t
pf_ob_lemtoh64(const void *source)
{
	uint64_t value;

	bcopy(source, &value, sizeof (value));
	return (LE_64(value));
}

static inline void
pf_ob_htolem64(void *destination, uint64_t value)
{
	value = LE_64(value);
	bcopy(&value, destination, sizeof (value));
}

static inline void
pf_ob_explicit_bzero(void *destination, size_t length)
{
	volatile unsigned char *cursor = destination;

	while (length-- != 0)
		*cursor++ = 0;
}

#define lemtoh64(source) pf_ob_lemtoh64(source)
#define htolem64(destination, value) pf_ob_htolem64((destination), (value))
#define explicit_bzero(destination, length) \
	pf_ob_explicit_bzero((destination), (length))

#endif
