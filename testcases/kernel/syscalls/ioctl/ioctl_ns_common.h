/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef IOCTL_NS_COMMON_H
#define IOCTL_NS_COMMON_H

#include <errno.h>
#include <unistd.h>
#include "tst_test.h"

static inline void require_ns_file(const char *path)
{
	if (!access(path, F_OK))
		return;
	if (errno == ENOENT)
		tst_brk(TCONF, "%s is unavailable", path);
	tst_brk(TBROK | TERRNO, "access(%s)", path);
}

#endif
