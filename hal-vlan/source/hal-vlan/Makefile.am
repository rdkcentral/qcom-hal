# Copyright (c) 2022, 2024 Qualcomm Innovation Center, Inc. All rights reserved.
# Licensed under the Apache License, Version 2.0
#
##############################################################################################

AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_ANSC_LITTLE_ENDIAN_

#ACLOCAL_AMFLAGS = -I m4

lib_LTLIBRARIES = libhal_vlan.la
libhal_vlan_la_CPPFLAGS = -I$(top_srcdir)/./include $(CPPFLAGS)
libhal_vlan_la_SOURCES = vlan_hal.c

bin_PROGRAMS = vlan_api
vlan_api_SOURCES = vlan_api.c vlan_hal.c
vlan_api_CPPFLAGS = -I$(top_srcdir)/./include $(CPPFLAGS)
