#!/usr/bin/env python3
"""Check the real FD opener without issuing unsupported host syscalls."""
from pathlib import Path
import subprocess
import tempfile

source = (Path(__file__).resolve().parents[1] / "lib/tst_fd.c").read_text()
opener = "static void open_memfd_secret" + source.split(
    "static void open_memfd_secret", 1)[1].split("\n}\n", 1)[0] + "\n}\n"
fixture = r'''
#include <assert.h>
#include <errno.h>
#include <signal.h>
#define __LTP__NR_INVALID_SYSCALL -1
#define TCONF 1
#define TERRNO 2
struct tst_fd { int fd; };
static int calls, reports;
static long fake_syscall(long nr, int flags)
{
    (void)flags;
    calls++;
    if (nr == -1) raise(SIGILL);
    if (FAIL_CALL) { errno = EACCES; return -1; }
    return 7;
}
#define syscall fake_syscall
static const char *tst_fd_desc(struct tst_fd *fd) { (void)fd; return "secret"; }
static void tst_res(int flags, const char *fmt, const char *desc)
{ (void)flags; (void)fmt; (void)desc; reports++; }
'''
check = r'''
int main(void)
{
    struct tst_fd fd = {0};
    open_memfd_secret(&fd);
    assert(calls == (__NR_memfd_secret != -1));
    if (__NR_memfd_secret == -1 || FAIL_CALL) {
        assert(fd.fd == -1 && reports == 1);
        assert(errno == (__NR_memfd_secret == -1 ? ENOSYS : EACCES));
    } else assert(fd.fd == 7 && reports == 0);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="ltp-fd-syscall-") as directory:
    path = Path(directory)
    (path / "test.c").write_text(fixture + opener + check)
    for nr, fail in [(-1, 0), (447, 0), (447, 1)]:
        subprocess.run(["cc", f"-D__NR_memfd_secret={nr}", f"-DFAIL_CALL={fail}",
                        str(path / "test.c"), "-o", str(path / "test")], check=True)
        subprocess.run([str(path / "test")], check=True)
print("memfd_secret FD: unavailable, supported, and runtime error checks PASS")
