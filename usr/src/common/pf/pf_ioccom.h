/*
 * OpenBSD PF's ioctl encoding, shared by the illumos PF command and driver.
 * Keep these names separate from illumos <sys/ioccom.h>: native ioctls use
 * an 8-bit argument size while OpenBSD PF uses 13 bits.
 */
#ifndef _PF_ILLUMOS_IOCCOM_H
#define _PF_ILLUMOS_IOCCOM_H

#include <sys/types.h>

#define PF_IOCPARM_MASK 0x1fffU
#define PF_IOC_VOID 0x20000000U
#define PF_IOC_OUT 0x40000000U
#define PF_IOC_IN 0x80000000U
#define PF_IOC_INOUT (PF_IOC_IN | PF_IOC_OUT)

#define PF_IOC(dir, group, number, length) \
	((uint32_t)(dir) | (((uint32_t)(length) & PF_IOCPARM_MASK) << 16) | \
	((uint32_t)(group) << 8) | (uint32_t)(number))
#define PF_IO(group, number) PF_IOC(PF_IOC_VOID, group, number, 0)
#define PF_IOR(group, number, type) \
	PF_IOC(PF_IOC_OUT, group, number, sizeof (type))
#define PF_IOW(group, number, type) \
	PF_IOC(PF_IOC_IN, group, number, sizeof (type))
#define PF_IOWR(group, number, type) \
	PF_IOC(PF_IOC_INOUT, group, number, sizeof (type))

#endif /* _PF_ILLUMOS_IOCCOM_H */
