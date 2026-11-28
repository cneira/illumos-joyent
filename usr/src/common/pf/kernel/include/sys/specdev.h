/*
 * PF's OpenBSD clone-minor layout. The illumos PF device adapter must
 * allocate each open instance at a multiple of 1 << CLONE_SHIFT.
 */
#ifndef _PF_ILLUMOS_SPECDEV_H
#define _PF_ILLUMOS_SPECDEV_H
#define CLONE_SHIFT 8
#define CLONE_MAPSZ 128
#endif
