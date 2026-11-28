/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_CORESIGHT_STM_H_
#define __LINUX_CORESIGHT_STM_H_

#include <uapi/linux/coresight-stm.h>

#endif

/* No-op hook when STM tracing is absent. */
static inline ssize_t stm_log_inv_ts(u8 master, u8 channel, const void *data,
				     size_t len)
{
	return 0;
}
