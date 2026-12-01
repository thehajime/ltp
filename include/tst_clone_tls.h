/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef TST_CLONE_TLS_H__
#define TST_CLONE_TLS_H__

#include <errno.h>
#include <stdbool.h>
#include "tst_clone.h"

#ifdef LTP_SVM_PRIVATE_FORK
extern void *_dl_allocate_tls(void *);
extern void _dl_deallocate_tls(void *, bool);
#endif

static inline void ltp_free_child_tls(void **tls)
{
#ifdef LTP_SVM_PRIVATE_FORK
	if (*tls) {
		_dl_deallocate_tls(*tls, true);
		*tls = NULL;
	}
#else
	(void)tls;
#endif
}

/* The caller owns the TLS block and waits for its child before reuse. */
static inline int ltp_clone_child_tls(void **tls, unsigned long flags,
		int (*fn)(void *), void *arg, size_t size, void *stack,
		pid_t *ptid, pid_t *ctid)
{
#ifdef LTP_SVM_PRIVATE_FORK
	if (flags & CLONE_VM) {
		int pid;

		*tls = _dl_allocate_tls(NULL);
		if (!*tls) {
			errno = ENOMEM;
			return -1;
		}
		/* A private fork can change the calling thread's SVM L1 root. */
		((void **)*tls)[1] = ((void **)__builtin_thread_pointer())[1];
		pid = ltp_clone7(flags | CLONE_SETTLS, fn, arg, size, stack,
				     ptid, *tls, ctid);
		if (pid < 0) {
			int err = errno;
			ltp_free_child_tls(tls);
			errno = err;
		}
		return pid;
	}
#else
	(void)tls;
#endif
	return ltp_clone7(flags, fn, arg, size, stack, ptid, NULL, ctid);
}

#endif
