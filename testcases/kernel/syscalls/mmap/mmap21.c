// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) 2000 Juan Quintela <quintela@fi.udc.es>
 *                    Aaron Laffin <alaffin@sgi.com>
 * Copyright (C) 2025 SUSE LLC Andrea Cervesato <andrea.cervesato@suse.com>
 */

/*\
 * Verify that we can use mmap() to map a large file, write to it via memory
 * access, and read back the data from the file.
 */

#include "tst_test.h"

#define FILE_NAME "testfile"

static char *str_pages;
static long long pages = 1000;
static long long memory_size;
static char *memory_data;

static void run(void)
{
	static char buff[16384];
	int fd;
	pid_t pid;

	tst_res(TINFO, "mmap()ing file of %llu bytes", memory_size);

	fd = SAFE_OPEN(FILE_NAME, O_RDWR | O_CREAT, 0666);
	SAFE_LSEEK(fd, memory_size, SEEK_SET);
	SAFE_WRITE(SAFE_WRITE_ALL, fd, "\0", 1);

	memory_data = SAFE_MMAP(0, memory_size, PROT_WRITE, MAP_SHARED, fd, 0);

	pid = SAFE_FORK();
	if (!pid) {
		tst_res(TINFO, "Touching mapped memory");

		for (long long i = 0; i < memory_size; i++)
			memory_data[i] = (char)i;

		SAFE_EXIT(0);
	}

	tst_reap_children();

	SAFE_MSYNC(memory_data, memory_size, MS_SYNC);

	SAFE_LSEEK(fd, 0, SEEK_SET);
	for (long long offset = 0; offset < memory_size;) {
		size_t len = MIN((long long)sizeof(buff), memory_size - offset);

		SAFE_READ(1, fd, buff, len);
		for (size_t i = 0; i < len; i++) {
			if (buff[i] != (char)(offset + i)) {
				tst_res(TFAIL, "Mapped file has not been updated at byte %llu",
					(unsigned long long)offset + i);
				goto exit;
			}
		}
		offset += len;
	}

	tst_res(TPASS, "Mapped file has been updated");

exit:
	SAFE_CLOSE(fd);
	SAFE_MUNMAP(memory_data, memory_size);
	memory_data = NULL;

	SAFE_UNLINK(FILE_NAME);
}

static void setup(void)
{
	if (tst_parse_filesize(str_pages, &pages, 1, MIN((unsigned long long)SIZE_MAX, (unsigned long long)LLONG_MAX) / getpagesize()))
		tst_brk(TBROK, "Invalid number of pages: %s", str_pages);

	memory_size = pages * getpagesize();
}

static void cleanup(void)
{
	if (memory_data)
		SAFE_MUNMAP(memory_data, memory_size);
}

static struct tst_test test = {
	.test_all = run,
	.setup = setup,
	.cleanup = cleanup,
	.needs_tmpdir = 1,
	.forks_child = 1,
	.options = (struct tst_option[]) {
		{"m:", &str_pages, "Number of pages (default 1000)"},
		{}
	},
};
