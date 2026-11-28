#include "pf_user_compat.h"

#include <grp.h>
#include <pwd.h>
#include <unistd.h>

int
uid_from_user(const char *name, uid_t *uid)
{
	struct passwd *entry = getpwnam(name);
	if (entry == NULL)
		return (-1);
	*uid = entry->pw_uid;
	return (0);
}

int
gid_from_group(const char *name, gid_t *gid)
{
	struct group *entry = getgrnam(name);
	if (entry == NULL)
		return (-1);
	*gid = entry->gr_gid;
	return (0);
}

uint64_t
pf_illumos_physmem_bytes(void)
{
	long pages = sysconf(_SC_PHYS_PAGES);
	long page_size = sysconf(_SC_PAGESIZE);

	if (pages <= 0 || page_size <= 0)
		return (0);
	return ((uint64_t)pages * (uint64_t)page_size);
}
