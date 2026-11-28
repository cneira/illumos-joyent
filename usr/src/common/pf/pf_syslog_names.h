/* OpenBSD's SYSLOG_NAMES priority table, absent from illumos syslog.h. */
#ifndef _PF_ILLUMOS_SYSLOG_NAMES_H
#define _PF_ILLUMOS_SYSLOG_NAMES_H

#include <stddef.h>
#include <syslog.h>

#define INTERNAL_NOPRI 0x10
typedef struct pf_syslog_code {
	const char *c_name;
	int c_val;
} CODE;

static CODE prioritynames[] = {
	{ "alert", LOG_ALERT },
	{ "crit", LOG_CRIT },
	{ "debug", LOG_DEBUG },
	{ "emerg", LOG_EMERG },
	{ "err", LOG_ERR },
	{ "error", LOG_ERR },
	{ "info", LOG_INFO },
	{ "none", INTERNAL_NOPRI },
	{ "notice", LOG_NOTICE },
	{ "panic", LOG_EMERG },
	{ "warn", LOG_WARNING },
	{ "warning", LOG_WARNING },
	{ NULL, -1 },
};

#endif /* _PF_ILLUMOS_SYSLOG_NAMES_H */
