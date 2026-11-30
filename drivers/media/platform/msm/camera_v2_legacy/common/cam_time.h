/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _CAM_TIME_H_
#define _CAM_TIME_H_

#include <linux/ktime.h>
#include <linux/time_types.h>

static inline void cam_get_realtime(struct __kernel_old_timeval *tv)
{
	struct timespec64 ts;

	ktime_get_real_ts64(&ts);
	tv->tv_sec = ts.tv_sec;
	tv->tv_usec = ts.tv_nsec / NSEC_PER_USEC;
}

#endif
