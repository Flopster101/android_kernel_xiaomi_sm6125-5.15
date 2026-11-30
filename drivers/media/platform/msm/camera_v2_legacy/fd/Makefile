GCC_VERSION      := $(shell $(CONFIG_SHELL) $(srctree)/scripts/gcc-version.sh $(CROSS_COMPILE)gcc)
ccflags-y += -I $(srctree)/drivers/media/video/msm
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy/common
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy/pproc/cpp
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy/msm_buf_mgr/

obj-$(CONFIG_MSM_FD) += msm_fd_dev.o msm_fd_hw.o
