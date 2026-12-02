/*
 *
 *   Copyright (c) International Business Machines  Corp., 2001
 *
 *   This program is free software;  you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY;  without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 *   the GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program;  if not, write to the Free Software
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

/*\
 * setsid() must fail with EPERM if a process group with the caller's
 * PID still exists, even after the caller has left that group.
 */

#include <string.h>
#include <sys/wait.h>

#define TST_NO_DEFAULT_MAIN
#include "tst_test.h"

static pid_t holder;

static void cleanup(void)
{
	if (holder > 0) {
		SAFE_KILL(holder, SIGKILL);
		SAFE_WAITPID(holder, NULL, 0);
		holder = 0;
	}
}

static void run(void)
{
	char *const holder_argv[] = {"setsid01", "--hold-process-group", NULL};
	pid_t original_group = getpgrp();
	int status;

	SAFE_SETPGID(0, 0);

	/* Exec releases the vfork parent while keeping the new group alive. */
	holder = SAFE_FORK();
	if (!holder) {
		execv("/proc/self/exe", holder_argv);
		_exit(127);
	}

	if (SAFE_GETPGID(holder) != getpid())
		tst_brk(TBROK, "Child did not inherit the caller's process group");
	SAFE_SETPGID(0, original_group);

	TST_EXP_FAIL2(setsid(), EPERM);

	SAFE_KILL(holder, SIGKILL);
	SAFE_WAITPID(holder, &status, 0);
	holder = 0;
	if (!WIFSIGNALED(status) || WTERMSIG(status) != SIGKILL)
		tst_brk(TBROK, "Process group holder did not wait: %s",
			tst_strstatus(status));
}

static struct tst_test test = {
	.test_all = run,
	.cleanup = cleanup,
	.forks_child = 1,
};

int main(int argc, char *argv[])
{
	if (argc == 2 && !strcmp(argv[1], "--hold-process-group")) {
		sleep(60);
		return 1;
	}

	tst_run_tcases(argc, argv, &test);
}
