/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _FP_VARIANT_H
#define _FP_VARIANT_H

#include <linux/init.h>
#include <linux/string.h>
#include <linux/types.h>

/*
 * The bootloader names the fitted sensor and both vendors ship a driver for
 * their own part, so only one of them may register.
 */
static inline bool fp_is_fpc(void)
{
	return strstr(saved_command_line, "androidboot.fpsensor=fpc") != NULL;
}

#endif /* _FP_VARIANT_H */
