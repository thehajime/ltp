# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (c) International Business Machines  Corp., 2001

top_srcdir		?= ../../../..

include $(top_srcdir)/include/mk/testcases.mk

CFLAGS += -Wl,-z,now

ifneq ($(filter -DLTP_SVM_PRIVATE_FORK=1,$(CPPFLAGS)),)
clone02 clone08: LDLIBS += -l:ld-uClibc.so.0
endif

include $(top_srcdir)/include/mk/generic_leaf_target.mk
