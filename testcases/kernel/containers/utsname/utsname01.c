// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) 2023 SUSE LLC Andrea Cervesato <andrea.cervesato@suse.com>
 */

/*\
 * Fork two processes and check if both read the same hostname.
 */

#define _GNU_SOURCE

#include "tst_test.h"

static char hostname1[HOST_NAME_MAX];
static char hostname2[HOST_NAME_MAX];

static void child_hostname(int fd)
{
	char hostname[HOST_NAME_MAX] = {};

	if (gethostname(hostname, sizeof(hostname)) ||
	    write(fd, hostname, sizeof(hostname)) != sizeof(hostname))
		_exit(1);

	_exit(0);
}

static void read_child_hostname(char *hostname)
{
	int pipefd[2], status;
	pid_t pid;

	SAFE_PIPE(pipefd);
	pid = SAFE_FORK();
	if (!pid) {
		close(pipefd[0]);
		child_hostname(pipefd[1]);
	}

	SAFE_CLOSE(pipefd[1]);
	SAFE_WAITPID(pid, &status, 0);
	if (!WIFEXITED(status) || WEXITSTATUS(status))
		tst_brk(TBROK, "Child failed to report its hostname");

	SAFE_READ(1, pipefd[0], hostname, HOST_NAME_MAX);
	SAFE_CLOSE(pipefd[0]);
}

static void run(void)
{
	read_child_hostname(hostname1);
	read_child_hostname(hostname2);

	TST_EXP_PASS(strcmp(hostname1, hostname2));
}

static struct tst_test test = {
	.test_all = run,
	.forks_child = 1,
};
