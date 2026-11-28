#include <assert.h>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include "pf_user_compat.h"

struct item {
	int value;
	TAILQ_ENTRY(item) link;
};
TAILQ_HEAD(item_queue, item);

int
main(void)
{
	uint32_t word = 0x01020304U;
	uint64_t wide = 0x0102030405060708ULL;
	struct item_queue first, second;
	struct item a = { .value = 1 }, b = { .value = 2 };
	struct passwd *user;
	struct group *group;
	uid_t uid;
	gid_t gid;

	HTONL(word);
	assert(word == htonl(0x01020304U));
	assert(betoh64(htobe64(wide)) == wide);
	TAILQ_INIT(&first);
	TAILQ_INIT(&second);
	TAILQ_INSERT_TAIL(&first, &a, link);
	TAILQ_INSERT_TAIL(&second, &b, link);
	TAILQ_CONCAT(&first, &second, link);
	assert(TAILQ_EMPTY(&second));
	assert(TAILQ_FIRST(&first) == &a);
	assert(TAILQ_NEXT(&a, link) == &b);
	assert(TAILQ_LAST(&first, item_queue) == &b);
	user = getpwuid(getuid());
	group = getgrgid(getgid());
	assert(user != NULL && group != NULL);
	assert(uid_from_user(user->pw_name, &uid) == 0 && uid == getuid());
	assert(gid_from_group(group->gr_name, &gid) == 0 && gid == getgid());
	assert(pf_illumos_physmem_bytes() > 0);
	return (0);
}
