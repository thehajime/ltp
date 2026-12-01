// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2026 SUSE LLC Andrea Cervesato <andrea.cervesato@suse.com>
 */

/*\
 * Verify that a raw :manpage:`syscall(2)` with the invalid system call
 * number -1 fails with ENOSYS. Native 32-bit ARM kernels can signal
 * SIGILL with ILL_ILLTRP for numbers outside the ARM-private range.
 */

#define _GNU_SOURCE
#include <unistd.h>

#include "tst_test.h"

#ifdef __arm__
#include <setjmp.h>
#include <signal.h>

static sigjmp_buf env;
static volatile sig_atomic_t ill_code;

static void invalid_call(int sig LTP_ATTRIBUTE_UNUSED, siginfo_t *info,
                        void *context LTP_ATTRIBUTE_UNUSED)
{
	ill_code = info->si_code;
	siglongjmp(env, 1);
}
#endif

static void run(void)
{
#ifdef __arm__
	struct sigaction sa = {.sa_sigaction = invalid_call, .sa_flags = SA_SIGINFO};
	struct sigaction previous;

	sigemptyset(&sa.sa_mask);
	SAFE_SIGACTION(SIGILL, NULL, &previous);
	if (sigsetjmp(env, 1)) {
		SAFE_SIGACTION(SIGILL, &previous, NULL);
		TST_EXP_EQ_LI(ill_code, ILL_ILLTRP);
		return;
	}
	SAFE_SIGACTION(SIGILL, &sa, NULL);
#endif
	TST_EXP_FAIL2(syscall(-1), ENOSYS, "invalid syscall number -1");
#ifdef __arm__
	SAFE_SIGACTION(SIGILL, &previous, NULL);
#endif
}

static struct tst_test test = {
	.test_all = run,
};
