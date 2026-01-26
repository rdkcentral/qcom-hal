# Copyright (c) 2022, 2024 Qualcomm Innovation Center, Inc. All rights reserved.
# Licensed under the Apache License, Version 2.0
##############################################################################################

lib_LTLIBRARIES = libhal_wifi.la
libhal_wifi_la_CPPFLAGS = -I$(top_srcdir)/./include $(CPPFLAGS) -DCONFIG_SUPPORT_VENCMDTABLE -DWIFI_HAL_VERSION_3 -DQCANL_LIB_SUPPORT_SINGLE_WIPHY_MLO

libhal_wifi_la_SOURCES = wifi_hal.c
libhal_wifi_la_LDFLAGS = -lqca_tools -lqca_nl80211_wrapper 

bin_PROGRAMS = wifi_api
wifi_api_CPPFLAGS = -I$(top_srcdir)/./include $(CPPFLAGS) -DCONFIG_SUPPORT_VENCMDTABLE -DWIFI_HAL_VERSION_3 -DQCANL_LIB_SUPPORT_SINGLE_WIPHY_MLO
wifi_api_SOURCES = wifi_api.c wifi_hal.c
wifi_api_LDFLAGS = -lqca_tools -lqca_nl80211_wrapper -lpthread
