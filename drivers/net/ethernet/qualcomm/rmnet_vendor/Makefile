# SPDX-License-Identifier: GPL-2.0-only
#
# Wrap external rmnet Kbuild for built-in compilation.
#
include $(srctree)/$(src)/src/Kbuild

rmnet_core-y := $(addprefix src/,$(rmnet_core-y))
rmnet_ctl-y := $(addprefix src/,$(rmnet_ctl-y))

obj-$(CONFIG_RMNET_CORE) += rmnet_core.o
obj-$(CONFIG_RMNET_CTL) += rmnet_ctl.o

obj-m :=
