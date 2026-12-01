# SPDX-License-Identifier: GPL-2.0-or-later
#  Copyright (C) 2015 Cedric Hnyda chnyda@suse.com

top_srcdir		?= ../../../..

include $(top_srcdir)/include/mk/testcases.mk

CFLAGS += -Wl,-z,now

ifneq ($(filter -DLTP_SVM_PRIVATE_FORK=1,$(CPPFLAGS)),)
kcmp03: LDLIBS += -l:ld-uClibc.so.0
endif

include $(top_srcdir)/include/mk/generic_leaf_target.mk
