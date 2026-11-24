# Makefile for the focaltech touchscreen drivers.


obj-$(CONFIG_TOUCHSCREEN_FTS_C3J) += ft8719_spi_c3j.o

ft8719_spi_c3j-y := focaltech_core.o \
	focaltech_ex_fun.o \
	focaltech_ex_mode.o \
	focaltech_gesture.o \
	focaltech_esdcheck.o \
	focaltech_point_report_check.o \
	focaltech_spi.o \
	focaltech_flash.o \
	focaltech_test/focaltech_test.o \
	focaltech_test/focaltech_test_ini.o \
	focaltech_test/supported_ic/focaltech_test_ft8719.o

