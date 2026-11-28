/* SPDX-License-Identifier: GPL-2.0-only */
/* No-op fastcvpd stub. */
#ifndef _LINUX_FASTCVPD_H
#define _LINUX_FASTCVPD_H

static inline int fastcvpd_video_send_cmd_hfi_queue(phys_addr_t *hfi_queue_addr,
						    size_t size)
{
	return -ENODEV;
}

static inline int fastcvpd_video_suspend(u32 flags)
{
	return -ENODEV;
}

static inline int fastcvpd_video_resume(u32 flags)
{
	return -ENODEV;
}

static inline int fastcvpd_video_shutdown(u32 flags)
{
	return -ENODEV;
}

#endif /* _LINUX_FASTCVPD_H */
