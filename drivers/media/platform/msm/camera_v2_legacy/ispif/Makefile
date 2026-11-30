ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy/common
ccflags-y += -I $(srctree)/drivers/media/platform/msm/camera_v2_legacy/sensor/io
ifeq ($(CONFIG_MSM_ISP_V1),y)
obj-$(CONFIG_MSM_CSID) += msm_ispif_32.o
else
obj-$(CONFIG_MSM_CSID) += msm_ispif.o
endif
