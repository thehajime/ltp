#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
output=${1:?missing output directory}
jobs=${2:?missing job count}
make -C libs/newipc -j"$jobs" HOSTCC='ccache gcc' \
	> "$output/newipc-build.log" 2>&1
arm_extra_runfile="$output/install/opt/ltp/runtest/arm-extra"
: > "$arm_extra_runfile"
while IFS='|' read -r directory target selection; do
	[ -n "$directory" ] || continue
	log=$(printf '%s' "$target" | tr / -)
	make -C "testcases/$directory" MAKE_TARGETS="$target" \
		-j"$jobs" HOSTCC='ccache gcc' \
		> "$output/arm-extra-$log-build.log" 2>&1
	make -C "testcases/$directory" MAKE_TARGETS="$target" install \
		DESTDIR="$output/install" HOSTCC='ccache gcc' \
		> "$output/arm-extra-$log-install.log" 2>&1
	printf '%s\n' "$selection" >> "$arm_extra_runfile"
done < ci/svm-arm-extra-tests

cat runtest/syscalls "$arm_extra_runfile" > "$output/install/opt/ltp/runtest/full"
