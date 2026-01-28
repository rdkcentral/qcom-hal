/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2015 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**********************************************************************************************
   Changes from Qualcomm Innovation Center, Inc. are provided under the following license:
   Copyright (c) 2022, 2024 Qualcomm Innovation Center, Inc. All rights reserved.

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

   http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

**********************************************************************************************/

#include <assert.h>
#include <time.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <wifi_hal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <err.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/types.h>
#include <netinet/in.h>
#include <linux/if.h>
#include <linux/wireless.h>
#include <pthread.h>
#include <sys/sysinfo.h>
#include <sys/syscall.h>
#include <linux/un.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <signal.h>
#include <linux/version.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "eloop.h"
#include <math.h>

// Adapted from ieee80211_linux.h
/*
 * Copyright (c) 2003-2005 Sam Leffler, Errno Consulting
 * All rights reserved.
 *
 * Licensed under the BSD-3 License
 */

#ifndef _LITTLE_ENDIAN
#define _LITTLE_ENDIAN  1234    /* LSB first: i386, vax */
#endif
#ifndef _BIG_ENDIAN
#define _BIG_ENDIAN     4321    /* MSB first: 68000, ibm, net */
#endif
#include <asm/byteorder.h>
#if defined(__LITTLE_ENDIAN)
#define _BYTE_ORDER     _LITTLE_ENDIAN
#elif defined(__BIG_ENDIAN)
#define _BYTE_ORDER     _BIG_ENDIAN
#else
#error "Please fix asm/byteorder.h"
#endif
// End of adapted code from ieee80211_linux.h

#include <ieee80211_external.h>
#include <qcatools_lib.h>

#ifndef AP_PREFIX
#define AP_PREFIX       "ath"
#endif

#ifndef RADIO_PREFIX
#define RADIO_PREFIX    "wifi"
#endif

#define MAX_DBM 30
#define HWMODE_SIZE 4
#define HTCAP_SIZE 150
#define VHTCAP_SIZE 300
#define HTCAP_FILE_SIZE 100
#define VHTCAP_FILE_SIZE 250

#define MAX_BUF_SIZE 300
#define MAX_CMD_SIZE 1024
#define MAX_CONF_SIZE 256
#define MACADDRESS_SIZE 6

//#define MAX_NUM_RADIOS 3
#define MAX_2G_INTERFACES 17
#define MAX_5G_INTERFACES 17
#define MAX_6G_INTERFACES 17
#define MAX_VAP_PER_RADIO_INTERFACES 17
#ifdef _PLATFORM_IPQ807x
#define VAP_RADIO_2G (int[]){0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30,32}
#define VAP_RADIO_5G (int[]){1,3,5,7,9,11,13,15,17,19,21,23,25,27,29,31,33}
#define VAP_RADIO_6G (int[]){40,41,42,43,44,45,46,47,50}
#define MAX_INTERFACES (MAX_2G_INTERFACES + MAX_5G_INTERFACES)
#else
#define VAP_RADIO_2G (int[]){0,2,4,6,8,10,12,14,24,26,28,30,32,34,36,38,48}
#define VAP_RADIO_5G (int[]){1,3,5,7,9,11,13,15,25,27,29,31,33,35,37,39,49}
#define VAP_RADIO_6G (int[]){16,17,18,19,20,21,22,23,40,41,42,43,44,45,46,47,50}
#define MAX_INTERFACES (MAX_2G_INTERFACES + MAX_5G_INTERFACES + MAX_6G_INTERFACES)
#endif
#define GLOBAL_BUF_SIZE (32*1024)
#define QCA_MAX_PHYMODE 45
#define BASIC_RATE_MODE_MAX 22
#define MAX_ACS_CHAN 12
#define WIFI_HAL_LOG_FILE_SIZE (2*1024*1024)
#define MAX_6G_VAP_IDX 23
#define MIN_6G_ADD_VAP_IDX 40
#define MAX_6G_ADD_VAP_IDX 47
#define AP_MODE "__ap"

#define DEFAULT_HOSTAPD_AP_CONF "/usr/ccsp/wifi/hostapd"
#define HOSTAPD_AP_CONF "/nvram/hostapd"
#define WIFI_HAL_DBG_FILE "/tmp/wifi_hal.dbg"
#define WIFI_HAL_LOG_FILE0 "/rdklogs/logs/wifi_hal.log.0"
#define WIFI_HAL_LOG_FILE1 "/rdklogs/logs/wifi_hal.log.1"
#define ctrl_interface_6G "/var/run/hostapd-wifi1"
#define NL_CMD_MAX 64
#define MAX_MACACL_GROUPS 64
#define VAP_STATUS_FILE "/tmp/vap-status"
#define LED_FILE_PATH "/sys/class/leds/led0_2g/trigger"
#define QCA_HAL_WMM_MAX_CLASS 3
#define  ARRAY_SZ(x)    (sizeof(x) / sizeof((x)[0]))

#define PRIMARY_BRIDGE "brlan0"
#define LIST_STATION_ALLOC_SIZE 32*1024
#define LIST_STATION_IOC_ALLOC_SIZE (24*1024)
//MESH
#define MAP_BSS_TYPE_TEARDOWN  0x10
#define MAP_BSS_TYPE_FRONTHAUL 0x20
#define MAP_BSS_TYPE_BACKHAUL  0x40
#define MAP_BSS_TYPE_BACKHAUL_TS_ENABLED 0x48
#define MAP_BSS_TYPE_BSTA      0x80
#define MAP2_R1_BSTA_ASSOC_DISALLOW 0x08
#define MAP2_R2_ABOVE_BSTA_ASSOC_DISALLOW 0x04
//MLO
#define MULTI_LINK_MLO 3
#define SINGLE_LINK_MLO 1
#define MLO_ENABLE 1
#define MLO_DISABLE 0
#define NULL_MAC "00:00:00:00:00:00"
#define MAC_LEN 19

/*
HK BOARD   WKK BOARD	MIAMI BOARD
2G = wifi1    wifi0	  wifi0
5G = wifi0    wifi2	  wifi1
6G = wifi2    wifi1	  wifi2
*/

/** @brief Wifi Radio's count, name and index**/

typedef struct wifi_radios_index
{
    int count;
    char names[20];
    int index_2g;
    int index_5g;
    int index_6g;
    u_int8_t radio_2g_enabled;
    u_int8_t radio_5g_enabled;
    u_int8_t radio_6g_enabled;
    u_int8_t ezmesh_enabled;
}wifi_radios_index_t;

wifi_radios_index_t wifi_radios = { 0, {'\0'}, -1, -1, -1 };
int qca_getRadiosIndex();
int check_duplicate(char *buf, char *match);
bool disable_vaps_before_radio (int radioindex, int vaps[], int maxInterface);
int wifi_getApAssociatedDeviceCapableSpatialStream(int apIndex, char *clientMacAddress, unsigned int *output_int);

typedef struct wifi_mlo_info
{
    char mld_name[10];
    char vap_id[10];
    char mlo_ssid[20];
    mac_address_t mld_mac;
    char mld_del[MAX_CMD_SIZE];
}wifi_mlo_info_t;

enum qca_MLO {
      QCA_MLOGRP_NAME             = 0,
      QCA_MLOVAP_ID               = 1,
      QCA_MLO_SSID                = 2,
      QCA_MLO_MACADDR             = 3,
      QCA_MLO_ENABLE              = 4,
      QCA_MLO_DISABLE             = 5,
      /* keep it last */
      QCA_MLO_INVALID                /**< Invalid MLO configuration */
 };


 static const uint8_t *MLO_map[] = {
     [QCA_MLOGRP_NAME]            = (uint8_t *)"mlogrp_name",
     [QCA_MLOVAP_ID]              = (uint8_t *)"vap_id",
     [QCA_MLO_SSID]               = (uint8_t *)"mlo_ssid",
     [QCA_MLO_MACADDR]            = (uint8_t *)"mlo_macaddr" ,
     [QCA_MLO_ENABLE]             = (uint8_t *)"mlo_enable" ,
     [QCA_MLO_DISABLE]            = (uint8_t *)"mlo_disable" ,
     [QCA_MLO_INVALID]            = NULL ,
 };

struct operatingStdCosaHalMap
{
    wifi_ieee80211Variant_t halWifiStd;
    char operatingStdName[4];
};

struct  operatingStdCosaHalMap operatingStdMap[] =
{
    {WIFI_80211_VARIANT_A,  "a"},
    {WIFI_80211_VARIANT_B,  "b"},
    {WIFI_80211_VARIANT_G,  "g"},
    {WIFI_80211_VARIANT_N,  "n"},
    {WIFI_80211_VARIANT_H,  "h"},
    {WIFI_80211_VARIANT_AC, "ac"},
    {WIFI_80211_VARIANT_AD, "ad"},
    {WIFI_80211_VARIANT_AX, "ax"},
    {WIFI_80211_VARIANT_BE, "be"}
};

//QC FEATURED API
INT qca_wifi_setAdvanceDFSConfiguration(int radioIndex, char *buff);
INT qca_wifi_setApWmmParams(INT apIndex, char *buff);
INT qca_wifi_handle_adv_configs(char *buff, char *vap_id, char *ssid);
INT qca_wifi_setWDSExt(BOOL enable);
#ifndef _PLATFORM_IPQ807x
INT qca_wifi_11be_Preamble_puncturing(INT radioIndex, char *buff);
INT qca_wifi_setAdvanceMLOConfiguration(char *option, char *vap_id, char *ssid);
#endif

//QC Feature Handling
typedef enum {
	QCA_SYSCFG_WMMPARAMS,
	QCA_SYSCFG_DFSPARAMS,
	QCA_SYSCFG_AFCPARAMS,
	QCA_SYSCFG_WDS_EXTPARAMS,
#ifndef _PLATFORM_IPQ807x
	QCA_SYSCFG_11BE_PREAMBLE_PUNCTURE,
    QCA_SYSCFG_MLOPARAMS
#endif
}feature_type;

struct param {
	feature_type type;
	char param_name[10];
};

struct param qca_syscfg_adv_configs [] = {
    {QCA_SYSCFG_WMMPARAMS, "wmm"},
    {QCA_SYSCFG_DFSPARAMS, "dfs"},
    {QCA_SYSCFG_AFCPARAMS, "afc"},
    {QCA_SYSCFG_WDS_EXTPARAMS, "wds"},
#ifndef _PLATFORM_IPQ807x
    {QCA_SYSCFG_11BE_PREAMBLE_PUNCTURE, "puncture"},
    {QCA_SYSCFG_MLOPARAMS, "mlo"}
#endif
};

//Advance DFS Handling
typedef enum
{
        QCA_DFS_RCAC_ENABLE,
        QCA_DFS_RCAC_FREQUENCY,
}advance_dfs;

struct adv_dfs_param
{
        advance_dfs type;
        char param_name[20];
};

struct adv_dfs_param adv_dfs_options[] = {
        {QCA_DFS_RCAC_ENABLE, "rolling_cac"},
        {QCA_DFS_RCAC_FREQUENCY,"rolling_cac_freq"},
};

//11be Preamble puncturing
typedef enum
{
        QCA_PREAMBLE_PUNCTURE_STRICT_ENABLE,
        QCA_PREAMBLE_PUNCTURE_SET_BITMAP,
        QCA_PREAMBLE_PUNCTURE_GET_BITMAP,
}preamble_puncturing;

struct preamble_puncturing_param
{
        preamble_puncturing type;
        char param_name[20];
};

struct preamble_puncturing_param  preamble_puncturing_options[] = {
        {QCA_PREAMBLE_PUNCTURE_STRICT_ENABLE, "puncture_strict"},
        {QCA_PREAMBLE_PUNCTURE_GET_BITMAP,"get_bitmap"},
        {QCA_PREAMBLE_PUNCTURE_SET_BITMAP,"punct_bitmap"},
};


int g_puncture_bitmap_flag = 0;   /*global varible for puncture bitmap*/
int global_init = 1;
int global_6g_acs_flag = 1;
int global_5g_acs_flag = 1;
int global_2g_acs_flag = 1;
int global_acs_syscfg_enable  = 0;
int global_boot_time_trigger = 1;

int g_max_pwr = 0;
int g_max_pwr_2g = 0;
int g_max_pwr_5g = 0;
int g_max_pwr_6g = 0;

int is_hal_sae =0;
int vlan_ipc_reload = 0;
static char old_mode[MAX_BUF_SIZE] = {0};
static int dpp_enabled_vap[MAX_INTERFACES] = {0} ;

static const char *event_log = "/rdklogs/logs/events.txt";
static char *macaddr_to_str(u_int8_t *addr);
void write_to_file(const char *file_name, char *fmt, ...)
{
    FILE *fp = NULL;
    va_list args;

    fp = fopen(file_name, "a+");
    if (fp == NULL) {
        return;
    }

    va_start(args, fmt);
    vfprintf(fp, fmt, args);
    va_end(args);

    fflush(fp);
    fclose(fp);
}

typedef  enum
{
    COSA_DML_WIFI_SECURITY_None                            = 0x00000001,
    COSA_DML_WIFI_SECURITY_WEP_64                          = 0x00000002,
    COSA_DML_WIFI_SECURITY_WEP_128                         = 0x00000004,
    COSA_DML_WIFI_SECURITY_WPA_Personal                    = 0x00000008,
    COSA_DML_WIFI_SECURITY_WPA2_Personal                   = 0x00000010,
    COSA_DML_WIFI_SECURITY_WPA_WPA2_Personal               = 0x00000020,
    COSA_DML_WIFI_SECURITY_WPA_Enterprise                  = 0x00000040,
    COSA_DML_WIFI_SECURITY_WPA2_Enterprise                 = 0x00000080,
    COSA_DML_WIFI_SECURITY_WPA_WPA2_Enterprise             = 0x00000100,
    COSA_DML_WIFI_SECURITY_WPA3_Personal                   = 0x00000200,
    COSA_DML_WIFI_SECURITY_WPA3_Personal_Transition        = 0x00000400,
    COSA_DML_WIFI_SECURITY_WPA3_Enterprise                 = 0x00000800
} COSA_DML_WIFI_SECURITY;
typedef enum
{
    WIFI_HAL_VERBOSE = 0,
    WIFI_HAL_DBG = 1,
    WIFI_HAL_INFO = 2,
    WIFI_HAL_ERR = 3,
}WIFI_HAL_LOG_LEVEL;

typedef enum
{
    PRI_2G = 0,
    PRI_5G = 1,
    HOME_2G = 2,
    HOME_5G = 3,
    PUB_2G_HOTSPOT_OPEN = 4,
    PUB_5G_HOTSPOT_OPEN = 5,
    GUEST_2G = 14,
    GUEST_5G = 15,
    PRI_6G = 16,
}AP_INDEX;

typedef enum
{
    RDK_2G_RADIO = 0,
    RDK_5G_RADIO = 1,
    RDK_6G_RADIO = 2,
}RDK_RADIO_INDEX;

#ifdef _PLATFORM_IPQ53xx //miami
typedef enum
{
    QCA_2G_RADIO = 0,
    QCA_5G_RADIO = 1,
    QCA_6G_RADIO = 2,
}QCA_RADIO_INDEX;
#elif _PLATFORM_IPQ807x //hk
typedef enum
{
    QCA_2G_RADIO = 1,
    QCA_5G_RADIO = 0,
    QCA_6G_RADIO = 2,
}QCA_RADIO_INDEX;
#else //wkk
typedef enum
{
    QCA_2G_RADIO = 0,
    QCA_5G_RADIO = 2,
    QCA_6G_RADIO = 1,
}QCA_RADIO_INDEX;
#endif

struct basic_rateset {
    int     num;
    char*   basic_rates[4];
};

static struct {
    char *g_ieee80211_phymode_str[QCA_MAX_PHYMODE];
    struct basic_rateset m_basic_rate[BASIC_RATE_MODE_MAX];
} global_params = {
  .g_ieee80211_phymode_str = {
         "IEEE80211_MODE_AUTO",                /* 0 */
          "IEEE80211_MODE_11A",
          "IEEE80211_MODE_11B",
          "IEEE80211_MODE_11G",
          "IEEE80211_MODE_FH",
          "IEEE80211_MODE_TURBO_A",            /* 5 */
          "IEEE80211_MODE_TURBO_G",
          "IEEE80211_MODE_11NA_HT20",
          "IEEE80211_MODE_11NG_HT20",
          "IEEE80211_MODE_11NA_HT40PLUS",
          "IEEE80211_MODE_11NA_HT40MINUS",     /* 10 */
          "IEEE80211_MODE_11NG_HT40PLUS",
          "IEEE80211_MODE_11NG_HT40MINUS",
          "IEEE80211_MODE_11NG_HT40",
          "IEEE80211_MODE_11NA_HT40",
          "IEEE80211_MODE_11AC_VHT20",         /* 15 */
          "IEEE80211_MODE_11AC_VHT40PLUS",
          "IEEE80211_MODE_11AC_VHT40MINUS",
          "IEEE80211_MODE_11AC_VHT40",
          "IEEE80211_MODE_11AC_VHT80",
          "IEEE80211_MODE_11AC_VHT160",        /* 20 */
          "IEEE80211_MODE_11AC_VHT80_80",
          "IEEE80211_MODE_11AXA_HE20",
          "IEEE80211_MODE_11AXG_HE20",
          "IEEE80211_MODE_11AXA_HE40PLUS",
          "IEEE80211_MODE_11AXA_HE40MINUS",    /* 25 */
          "IEEE80211_MODE_11AXG_HE40PLUS",
          "IEEE80211_MODE_11AXG_HE40MINUS",
          "IEEE80211_MODE_11AXA_HE40",
          "IEEE80211_MODE_11AXG_HE40",
          "IEEE80211_MODE_11AXA_HE80",         /* 30 */
          "IEEE80211_MODE_11AXA_HE160",
          "IEEE80211_MODE_11AXA_HE80_80",
          "IEEE80211_MODE_11BEA_EHT20",
          "IEEE80211_MODE_11BEG_EHT20",
          "IEEE80211_MODE_11BEA_EHT40PLUS",    /* 35 */
          "IEEE80211_MODE_11BEA_EHT40MINUS",
          "IEEE80211_MODE_11BEG_EHT40PLUS",
          "IEEE80211_MODE_11BEG_EHT40MINUS ",
          "IEEE80211_MODE_11BEA_EHT40",
          "IEEE80211_MODE_11BEG_EHT40",        /* 40 */
          "IEEE80211_MODE_11BEA_EHT80",
          "IEEE80211_MODE_11BEA_EHT160",
          "IEEE80211_MODE_11BEA_EHT320",
          "IEEE80211_MODE_INVALID",            /* 44 */
    },
    .m_basic_rate = {
        { 0, {} },                                /* IEEE80211_MODE_AUTO */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11A */
        { 2, { " 2,", " 4,"         } },          /* IEEE80211_MODE_11B */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_11G (mixed b/g) */
        { 0, {} },                                /* IEEE80211_MODE_FH */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_TURBO_A */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_TURBO_G (mixed b/g) */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11NA_HT20 */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_11NG_HT20 (mixed b/g) */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11NA_HT40PLUS */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11NA_HT40MINUS */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_11NG_HT40PLUS (mixed b/g) */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_11NG_HT40MINUS (mixed b/g) */
        { 4, { " 2,", " 4,", " 11,", " 22," } },  /* IEEE80211_MODE_11NG_HT40 2Ghz, Auto HT40 */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11NA_HT40 5Ghz, Auto HT40 */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT20 5Ghz, VHT20 */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT40PLUS 5Ghz, VHT40 (Ext ch +1) */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT40MINUS 5Ghz, VHT40 (Ext ch -1) */
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT40  5Ghz, VHT40*/
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT80  5Ghz, VHT80*/
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT160*/
        { 3, { " 12,", " 24,", " 48,"     } },    /* IEEE80211_MODE_11AC_VHT80_80*/

    },
};

int g_test = 1;
int g_testget = 1;
int g_testset = 1;
char g_5g_default_mode[MAX_BUF_SIZE] = "11AHE160";
bool g_reload_oneshot = 0;

typedef struct {
    uint8_t  wps_state;
    char hw_mode[HWMODE_SIZE];
    int ieee80211n;
    int ieee80211ac;
    int ieee80211ax;
    int ieee80211be;
    char ht_capabs[HTCAP_SIZE];
    char vht_capabs[VHTCAP_SIZE];
    int vht_oper_chwidth;
    int vht_oper_centr_freq_seg0_idx;
    int he_oper_chwidth;
    int he_oper_centr_freq_seg0_idx;
    int op_class;
    uint8_t eht_oper_chwidth;
    uint16_t eht_oper_centr_freq_seg0_idx;
    uint16_t puncture_bitmap;
    uint32_t ccfs;
} qca_hapd_param_t;


enum qca_phymode {
      QCA_HAL_IEEE80211_PHYMODE_AUTO             = 0,  /**< autoselect */
      QCA_HAL_IEEE80211_PHYMODE_11A              = 1,  /**< 5GHz, OFDM */
      QCA_HAL_IEEE80211_PHYMODE_11B              = 2,  /**< 2GHz, CCK */
      QCA_HAL_IEEE80211_PHYMODE_11G              = 3,  /**< 2GHz, OFDM */
      QCA_HAL_IEEE80211_PHYMODE_FH               = 4,  /**< 2GHz, GFSK */
      QCA_HAL_IEEE80211_PHYMODE_TURBO_A          = 5,  /**< 5GHz dyn turbo*/
      QCA_HAL_IEEE80211_PHYMODE_TURBO_G          = 6,  /**< 2GHz dyn turbo*/
      QCA_HAL_IEEE80211_PHYMODE_11NA_HT20        = 7,  /**< 5GHz, HT20 */
      QCA_HAL_IEEE80211_PHYMODE_11NG_HT20        = 8,  /**< 2GHz, HT20 */
      QCA_HAL_IEEE80211_PHYMODE_11NA_HT40PLUS    = 9,  /**< 5GHz, HT40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11NA_HT40MINUS   = 10, /**< 5GHz, HT40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS    = 11, /**< 2GHz, HT40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS   = 12, /**< 2GHz, HT40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11NG_HT40        = 13, /**< 2GHz, HT40 auto */
      QCA_HAL_IEEE80211_PHYMODE_11NA_HT40        = 14, /**< 5GHz, HT40 auto */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20       = 15, /**< 5GHz, VHT20 */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40PLUS   = 16, /**< 5GHz, VHT40 (Ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40MINUS  = 17, /**< 5GHz  VHT40 (Ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40       = 18, /**< 5GHz, VHT40 */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80       = 19, /**< 5GHz, VHT80 */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT160      = 20, /**< 5GHz, VHT160 */
      QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80    = 21, /**< 5GHz, VHT80_80 */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20       = 22, /**< 5GHz, HE20 */
      QCA_HAL_IEEE80211_PHYMODE_11AXG_HE20       = 23, /**< 2GHz, HE20 */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS   = 24, /**< 5GHz, HE40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS  = 25, /**< 5GHz, HE40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40PLUS   = 26, /**< 2GHz, HE40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40MINUS  = 27, /**< 2GHz, HE40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40       = 28, /**< 5GHz, HE40 */
      QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40       = 29, /**< 2GHz, HE40 */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80       = 30, /**< 5GHz, HE80 */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE160      = 31, /**< 5GHz, HE160 */
      QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80    = 32, /**< 5GHz, HE80_80 */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT20      = 33, /**< 5GHz, EHT20 */
      QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20      = 34, /**< 2GHz, EHT20 */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40PLUS  = 35, /**< 5GHz, EHT40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40MINUS = 36, /**< 5GHz, EHT40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40PLUS  = 37, /**< 2GHz, EHT40 (ext ch +1) */
      QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40MINUS = 38, /**< 2GHz, EHT40 (ext ch -1) */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40      = 39, /**< 2GHz, EHT40 */
      QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40      = 40, /**< 2GHz, EHT40 */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT80      = 41, /**< 5GHz, EHT80 */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT160     = 42, /**< 5GHz, EHT160 */
      QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320     = 43, /**< 5GHz, EHT320 */

      /* keep it last */
      QCA_HAL_IEEE80211_PHYMODE_INVALID                /**< Invalid Phymode */
 };

 static const uint8_t *phymode_strings[] = {
     [QCA_HAL_IEEE80211_PHYMODE_AUTO]             = (uint8_t *)"AUTO",
     [QCA_HAL_IEEE80211_PHYMODE_11A]              = (uint8_t *)"11A",
     [QCA_HAL_IEEE80211_PHYMODE_11B]              = (uint8_t *)"11B",
     [QCA_HAL_IEEE80211_PHYMODE_11G]              = (uint8_t *)"11G" ,
     [QCA_HAL_IEEE80211_PHYMODE_FH]               = (uint8_t *)"FH" ,
     [QCA_HAL_IEEE80211_PHYMODE_TURBO_A]               = (uint8_t *)"TA" ,
     [QCA_HAL_IEEE80211_PHYMODE_TURBO_G]               = (uint8_t *)"TG" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NA_HT20]        = (uint8_t *)"11NAHT20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NG_HT20]        = (uint8_t *)"11NGHT20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NA_HT40PLUS]    = (uint8_t *)"11NAHT40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NA_HT40MINUS]   = (uint8_t *)"11NAHT40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS]    = (uint8_t *)"11NGHT40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS]   = (uint8_t *)"11NGHT40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NG_HT40]   = (uint8_t *)"11NGHT40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11NA_HT40]   = (uint8_t *)"11NAHT40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20]  = (uint8_t *)"11ACVHT20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40PLUS]  = (uint8_t *)"11ACVHT40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40MINUS]  = (uint8_t *)"11ACVHT40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40]  = (uint8_t *)"11ACVHT40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80]  = (uint8_t *)"11ACVHT80" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT160]  = (uint8_t *)"11ACVHT160" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80]  = (uint8_t *)"11ACVHT80_80" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20] = (uint8_t *) "11AHE20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXG_HE20] = (uint8_t *) "11GHE20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS] = (uint8_t *) "11AHE40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS] = (uint8_t *) "11AHE40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40PLUS] = (uint8_t *) "11GHE40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40MINUS]   = (uint8_t *) "11GHE40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40] = (uint8_t *) "11AHE40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40] = (uint8_t *) "11GHE40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80] = (uint8_t *) "11AHE80" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE160] = (uint8_t *) "11AHE160" ,
     [QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80] = (uint8_t *) "11AHE80_80" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT20] = (uint8_t *) "11AEHT20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20] = (uint8_t *) "11GEHT20" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40PLUS] = (uint8_t *) "11AEHT40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40MINUS] = (uint8_t *) "11AEHT40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40PLUS] = (uint8_t *) "11GEHT40PLUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40MINUS]   = (uint8_t *) "11GEHT40MINUS" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40] = (uint8_t *) "11AEHT40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40] = (uint8_t *) "11GEHT40" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT80] = (uint8_t *) "11AEHT80" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT160] = (uint8_t *) "11AEHT160" ,
     [QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320] = (uint8_t *) "11AEHT320" ,

     [QCA_HAL_IEEE80211_PHYMODE_INVALID]          = NULL ,
 };

typedef struct acsreport
{
    int freq;
    int channel;
    int BSS;
    int minrssi;
    int maxrssi;
    int NF;
    int Chload;
    int Specload;
    int Sechan;

} acsreport_s;
typedef struct wifi_enum_to_str_map
{
        int enum_val;
        const char *str_val;
} wifi_enum_to_str_map_t;

struct wifiCountryEnumStrMap
{
    wifi_countrycode_type_t countryCode;
    char countryStr[4];
};

int qca_map_str2enum_fromTable(char *istr, unsigned int *ivar, char *delim,
        struct wifi_enum_to_str_map *aTable)
{
        char *tmp_str, *tok, *rest;
        int i;

        tmp_str = strdup(istr);
        *ivar = 0;
        tok = strtok_r(tmp_str, delim, &rest);
        while (tok) {
                for (i = 0; aTable[i].str_val != NULL; i++) {
                        if (!(strcmp(aTable[i].str_val, tok))) {
                                /* match */
                                *ivar |= aTable[i].enum_val;
                                break;
                        }
                }
                tok = strtok_r(NULL, delim, &rest);
        }
        free(tmp_str);

        return RETURN_OK;
}

/* rate string to wifi_bitrate_t */
static struct wifi_enum_to_str_map wifi_bitrate_infoTable[] =
{
        /* brate        rateStr */
        {WIFI_BITRATE_1MBPS,    "10"},
        {WIFI_BITRATE_2MBPS,    "20"},
        {WIFI_BITRATE_5_5MBPS,  "55"},
        {WIFI_BITRATE_6MBPS,    "60"},
        {WIFI_BITRATE_9MBPS,    "90"},
        {WIFI_BITRATE_11MBPS,   "110"},
        {WIFI_BITRATE_12MBPS,   "120"},
        {WIFI_BITRATE_18MBPS,   "180"},
        {WIFI_BITRATE_24MBPS,   "240"},
        {WIFI_BITRATE_36MBPS,   "360"},
        {WIFI_BITRATE_48MBPS,   "480"},
        {WIFI_BITRATE_54MBPS,   "540"},
       {0,  NULL}
};

wifi_enum_to_str_map_t security_mode_table[] = {
        {wifi_security_mode_none,                               "None"},
        {wifi_security_mode_wep_64,                             "WEP-64"},
        {wifi_security_mode_wep_128,                            "WEP-128"},
        {wifi_security_mode_wpa_personal,                       "WPA-Personal"},
        {wifi_security_mode_wpa2_personal,                      "WPA2-Personal"},
        {wifi_security_mode_wpa_wpa2_personal,                  "WPA-WPA2-Personal"},
        {wifi_security_mode_wpa_enterprise,                     "WPA-Enterprise"},
        {wifi_security_mode_wpa2_enterprise,                    "WPA2-Enterprise"},
        {wifi_security_mode_wpa_wpa2_enterprise,                "WPA-WPA2-Enterprise"},
        {wifi_security_mode_wpa3_personal,                      "WPA3-Personal"},
        {wifi_security_mode_wpa3_transition,            "WPA3-Personal-Transition"},
        {wifi_security_mode_wpa3_enterprise,                    "WPA3-Enterprise"},
        {0xff,                                                  NULL}
};

wifi_enum_to_str_map_t mfp_table[] = {
        {wifi_mfp_cfg_disabled,         "Disabled"},
        {wifi_mfp_cfg_optional,         "Optional"},
        {wifi_mfp_cfg_required,         "Required"},
        {0xff,                          NULL}
};

wifi_enum_to_str_map_t encryption_table[] = {
	{wifi_encryption_none,          "None"},
        {wifi_encryption_tkip,          "TKIPEncryption"},
        {wifi_encryption_aes,           "AESEncryption"},
        {wifi_encryption_aes_tkip,      "TKIPandAESEncryption"},
        {0xff,                          NULL}
};

wifi_enum_to_str_map_t wps_config_method_table[] = {
	{WIFI_ONBOARDINGMETHODS_LABEL, "Label"},
	{WIFI_ONBOARDINGMETHODS_DISPLAY, "Display"},
	{WIFI_ONBOARDINGMETHODS_PUSHBUTTON, "PushButton"},
	{WIFI_ONBOARDINGMETHODS_PIN, "Keypad"},
	{0xff, NULL}
};

struct wifiCountryEnumStrMap wifiCountryMap[] =
{
    {wifi_countrycode_AC,"AC"}, /**< ASCENSION ISLAND */
    {wifi_countrycode_AD,"AD"}, /**< ANDORRA */
    {wifi_countrycode_AE,"AE"}, /**< UNITED ARAB EMIRATES */
    {wifi_countrycode_AF,"AF"}, /**< AFGHANISTAN */
    {wifi_countrycode_AG,"AG"}, /**< ANTIGUA AND BARBUDA */
    {wifi_countrycode_AI,"AI"}, /**< ANGUILLA */
    {wifi_countrycode_AL,"AL"}, /**< ALBANIA */
    {wifi_countrycode_AM,"AM"}, /**< ARMENIA */
    {wifi_countrycode_AN,"AN"}, /**< NETHERLANDS ANTILLES */
    {wifi_countrycode_AO,"AO"}, /**< ANGOLA */
    {wifi_countrycode_AQ,"AQ"}, /**< ANTARCTICA */
    {wifi_countrycode_AR,"AR"}, /**< ARGENTINA */
    {wifi_countrycode_AS,"AS"}, /**< AMERICAN SAMOA */
    {wifi_countrycode_AT,"AT"}, /**< AUSTRIA */
    {wifi_countrycode_AU,"AU"}, /**< AUSTRALIA */
    {wifi_countrycode_AW,"AW"}, /**< ARUBA */
    {wifi_countrycode_AZ,"AZ"}, /**< AZERBAIJAN */
    {wifi_countrycode_BA,"BA"}, /**< BOSNIA AND HERZEGOVINA */
    {wifi_countrycode_BB,"BB"}, /**< BARBADOS */
    {wifi_countrycode_BD,"BD"}, /**< BANGLADESH */
    {wifi_countrycode_BE,"BE"}, /**< BELGIUM */
    {wifi_countrycode_BF,"BF"}, /**< BURKINA FASO */
    {wifi_countrycode_BG,"BG"}, /**< BULGARIA */
    {wifi_countrycode_BH,"BH"}, /**< BAHRAIN */
    {wifi_countrycode_BI,"BI"}, /**< BURUNDI */
    {wifi_countrycode_BJ,"BJ"}, /**< BENIN */
    {wifi_countrycode_BM,"BM"}, /**< BERMUDA */
    {wifi_countrycode_BN,"BN"}, /**< BRUNEI DARUSSALAM */
    {wifi_countrycode_BO,"BO"}, /**< BOLIVIA */
    {wifi_countrycode_BR,"BR"}, /**< BRAZIL */
    {wifi_countrycode_BS,"BS"}, /**< BAHAMAS */
    {wifi_countrycode_BT,"BT"}, /**< BHUTAN */
    {wifi_countrycode_BV,"BV"}, /**< BOUVET ISLAND */
    {wifi_countrycode_BW,"BW"}, /**< BOTSWANA */
    {wifi_countrycode_BY,"BY"}, /**< BELARUS */
    {wifi_countrycode_BZ,"BZ"}, /**< BELIZE */
    {wifi_countrycode_CA,"CA"}, /**< CANADA */
    {wifi_countrycode_CC,"CC"}, /**< COCOS (KEELING) ISLANDS */
    {wifi_countrycode_CD,"CD"}, /**< CONGO,THE DEMOCRATIC REPUBLIC OF THE */
    {wifi_countrycode_CF,"CF"}, /**< CENTRAL AFRICAN REPUBLIC */
    {wifi_countrycode_CG,"CG"}, /**< CONGO */
    {wifi_countrycode_CH,"CH"}, /**< SWITZERLAND */
    {wifi_countrycode_CI,"CI"}, /**< COTE D'IVOIRE */
    {wifi_countrycode_CK,"CK"}, /**< COOK ISLANDS */
    {wifi_countrycode_CL,"CL"}, /**< CHILE */
    {wifi_countrycode_CM,"CM"}, /**< CAMEROON */
    {wifi_countrycode_CN,"CN"}, /**< CHINA */
    {wifi_countrycode_CO,"CO"}, /**< COLOMBIA */
    {wifi_countrycode_CP,"CP"}, /**< CLIPPERTON ISLAND */
    {wifi_countrycode_CR,"CR"}, /**< COSTA RICA */
    {wifi_countrycode_CU,"CU"}, /**< CUBA */
    {wifi_countrycode_CV,"CV"}, /**< CAPE VERDE */
    {wifi_countrycode_CY,"CY"}, /**< CYPRUS */
    {wifi_countrycode_CX,"CX"}, /**< CHRISTMAS ISLAND */
    {wifi_countrycode_CZ,"CZ"}, /**< CZECH REPUBLIC */
    {wifi_countrycode_DE,"DE"}, /**< GERMANY */
    {wifi_countrycode_DJ,"DJ"}, /**< DJIBOUTI */
    {wifi_countrycode_DK,"DK"}, /**< DENMARK */
    {wifi_countrycode_DM,"DM"}, /**< DOMINICA */
    {wifi_countrycode_DO,"DO"}, /**< DOMINICAN REPUBLIC */
    {wifi_countrycode_DZ,"DZ"}, /**< ALGERIA */
    {wifi_countrycode_EC,"EC"}, /**< ECUADOR */
    {wifi_countrycode_EE,"EE"}, /**< ESTONIA */
    {wifi_countrycode_EG,"EG"}, /**< EGYPT */
    {wifi_countrycode_EH,"EH"}, /**< WESTERN SAHARA */
    {wifi_countrycode_ER,"ER"}, /**< ERITREA */
    {wifi_countrycode_ES,"ES"}, /**< SPAIN */
    {wifi_countrycode_ET,"ET"}, /**< ETHIOPIA */
    {wifi_countrycode_FI,"FI"}, /**< FINLAND */
    {wifi_countrycode_FJ,"FJ"}, /**< FIJI */
    {wifi_countrycode_FK,"FK"}, /**< FALKLAND ISLANDS (MALVINAS) */
    {wifi_countrycode_FM,"FM"}, /**< MICRONESIA FEDERATED STATES OF */
    {wifi_countrycode_FO,"FO"}, /**< FAROE ISLANDS */
    {wifi_countrycode_FR,"FR"}, /**< FRANCE */
    {wifi_countrycode_GA,"GA"}, /**< GABON */
    {wifi_countrycode_GB,"GB"}, /**< UNITED KINGDOM */
    {wifi_countrycode_GD,"GD"}, /**< GRENADA */
    {wifi_countrycode_GE,"GE"}, /**< GEORGIA */
    {wifi_countrycode_GF,"GF"}, /**< FRENCH GUIANA */
    {wifi_countrycode_GG,"GG"}, /**< GUERNSEY */
    {wifi_countrycode_GH,"GH"}, /**< GHANA */
    {wifi_countrycode_GI,"GI"}, /**< GIBRALTAR */
    {wifi_countrycode_GL,"GL"}, /**< GREENLAND */
    {wifi_countrycode_GM,"GM"}, /**< GAMBIA */
    {wifi_countrycode_GN,"GN"}, /**< GUINEA */
    {wifi_countrycode_GP,"GP"}, /**< GUADELOUPE */
    {wifi_countrycode_GQ,"GQ"}, /**< EQUATORIAL GUINEA */
    {wifi_countrycode_GR,"GR"}, /**< GREECE */
    {wifi_countrycode_GS,"GS"}, /**< SOUTH GEORGIA AND THE SOUTH SANDWICH ISLANDS */
    {wifi_countrycode_GT,"GT"}, /**< GUATEMALA */
    {wifi_countrycode_GU,"GU"}, /**< GUAM */
    {wifi_countrycode_GW,"GW"}, /**< GUINEA-BISSAU */
    {wifi_countrycode_GY,"GY"}, /**< GUYANA */
    {wifi_countrycode_HR,"HR"}, /**< CROATIA */
    {wifi_countrycode_HT,"HT"}, /**< HAITI */
    {wifi_countrycode_HM,"HM"}, /**< HEARD ISLAND AND MCDONALD ISLANDS */
    {wifi_countrycode_HN,"HN"}, /**< HONDURAS */
    {wifi_countrycode_HK,"HK"}, /**< HONG KONG */
    {wifi_countrycode_HU,"HU"}, /**< HUNGARY */
    {wifi_countrycode_IS,"IS"}, /**< ICELAND */
    {wifi_countrycode_IN,"IN"}, /**< INDIA */
    {wifi_countrycode_ID,"ID"}, /**< INDONESIA */
    {wifi_countrycode_IR,"IR"}, /**< IRAN, ISLAMIC REPUBLIC OF */
    {wifi_countrycode_IQ,"IQ"}, /**< IRAQ */
    {wifi_countrycode_IE,"IE"}, /**< IRELAND */
    {wifi_countrycode_IL,"IL"}, /**< ISRAEL */
    {wifi_countrycode_IM,"IM"}, /**< MAN, ISLE OF */
    {wifi_countrycode_IT,"IT"}, /**< ITALY */
    {wifi_countrycode_IO,"IO"}, /**< BRITISH INDIAN OCEAN TERRITORY */
    {wifi_countrycode_JM,"JM"}, /**< JAMAICA */
    {wifi_countrycode_JP,"JP"}, /**< JAPAN */
    {wifi_countrycode_JE,"JE"}, /**< JERSEY */
    {wifi_countrycode_JO,"JO"}, /**< JORDAN */
    {wifi_countrycode_KE,"KE"}, /**< KENYA */
    {wifi_countrycode_KG,"KG"}, /**< KYRGYZSTAN */
    {wifi_countrycode_KH,"KH"}, /**< CAMBODIA */
    {wifi_countrycode_KI,"KI"}, /**< KIRIBATI */
    {wifi_countrycode_KM,"KM"}, /**< COMOROS */
    {wifi_countrycode_KN,"KN"}, /**< SAINT KITTS AND NEVIS */
    {wifi_countrycode_KP,"KP"}, /**< KOREA, DEMOCRATIC PEOPLE'S REPUBLIC OF */
    {wifi_countrycode_KR,"KR"}, /**< KOREA, REPUBLIC OF */
    {wifi_countrycode_KW,"KW"}, /**< KUWAIT */
    {wifi_countrycode_KY,"KY"}, /**< CAYMAN ISLANDS */
    {wifi_countrycode_KZ,"KZ"}, /**< KAZAKHSTAN */
    {wifi_countrycode_LA,"LA"}, /**< LAO PEOPLE'S DEMOCRATIC REPUBLIC */
    {wifi_countrycode_LB,"LB"}, /**< LEBANON */
    {wifi_countrycode_LC,"LC"}, /**< SAINT LUCIA */
    {wifi_countrycode_LI,"LI"}, /**< LIECHTENSTEIN */
    {wifi_countrycode_LK,"LK"}, /**< SRI LANKA */
    {wifi_countrycode_LR,"LR"}, /**< LIBERIA */
    {wifi_countrycode_LS,"LS"}, /**< LESOTHO */
    {wifi_countrycode_LT,"LT"}, /**< LITHUANIA */
    {wifi_countrycode_LU,"LU"}, /**< LUXEMBOURG */
    {wifi_countrycode_LV,"LV"}, /**< LATVIA */
    {wifi_countrycode_LY,"LY"}, /**< LIBYAN ARAB JAMAHIRIYA */
    {wifi_countrycode_MA,"MA"}, /**< MOROCCO */
    {wifi_countrycode_MC,"MC"}, /**< MONACO */
    {wifi_countrycode_MD,"MD"}, /**< MOLDOVA, REPUBLIC OF */
    {wifi_countrycode_ME,"ME"}, /**< MONTENEGRO */
    {wifi_countrycode_MG,"MG"}, /**< MADAGASCAR */
    {wifi_countrycode_MH,"MH"}, /**< MARSHALL ISLANDS */
    {wifi_countrycode_MK,"MK"}, /**< MACEDONIA, THE FORMER YUGOSLAV REPUBLIC OF */
    {wifi_countrycode_ML,"ML"}, /**< MALI */
    {wifi_countrycode_MM,"MM"}, /**< MYANMAR */
    {wifi_countrycode_MN,"MN"}, /**< MONGOLIA */
    {wifi_countrycode_MO,"MO"}, /**< MACAO */
    {wifi_countrycode_MQ,"MQ"}, /**< MARTINIQUE */
    {wifi_countrycode_MR,"MR"}, /**< MAURITANIA */
    {wifi_countrycode_MS,"MS"}, /**< MONTSERRAT */
    {wifi_countrycode_MT,"MT"}, /**< MALTA */
    {wifi_countrycode_MU,"MU"}, /**< MAURITIUS */
    {wifi_countrycode_MV,"MV"}, /**< MALDIVES */
    {wifi_countrycode_MW,"MW"}, /**< MALAWI */
    {wifi_countrycode_MX,"MX"}, /**< MEXICO */
    {wifi_countrycode_MY,"MY"}, /**< MALAYSIA */
    {wifi_countrycode_MZ,"MZ"}, /**< MOZAMBIQUE */
    {wifi_countrycode_NA,"NA"}, /**< NAMIBIA */
    {wifi_countrycode_NC,"NC"}, /**< NEW CALEDONIA */
    {wifi_countrycode_NE,"NE"}, /**< NIGER */
    {wifi_countrycode_NF,"NF"}, /**< NORFOLK ISLAND */
    {wifi_countrycode_NG,"NG"}, /**< NIGERIA */
    {wifi_countrycode_NI,"NI"}, /**< NICARAGUA */
    {wifi_countrycode_NL,"NL"}, /**< NETHERLANDS */
    {wifi_countrycode_NO,"NO"}, /**< NORWAY */
    {wifi_countrycode_NP,"NP"}, /**< NEPAL */
    {wifi_countrycode_NR,"NR"}, /**< NAURU */
    {wifi_countrycode_NU,"NU"}, /**< NIUE */
    {wifi_countrycode_NZ,"NZ"}, /**< NEW ZEALAND */
    {wifi_countrycode_MP,"MP"}, /**< NORTHERN MARIANA ISLANDS */
    {wifi_countrycode_OM,"OM"}, /**< OMAN */
    {wifi_countrycode_PA,"PA"}, /**< PANAMA */
    {wifi_countrycode_PE,"PE"}, /**< PERU */
    {wifi_countrycode_PF,"PF"}, /**< FRENCH POLYNESIA */
    {wifi_countrycode_PG,"PG"}, /**< PAPUA NEW GUINEA */
    {wifi_countrycode_PH,"PH"}, /**< PHILIPPINES */
    {wifi_countrycode_PK,"PK"}, /**< PAKISTAN */
    {wifi_countrycode_PL,"PL"}, /**< POLAND */
    {wifi_countrycode_PM,"PM"}, /**< SAINT PIERRE AND MIQUELON */
    {wifi_countrycode_PN,"PN"}, /**< PITCAIRN */
    {wifi_countrycode_PR,"PR"}, /**< PUERTO RICO */
    {wifi_countrycode_PS,"PS"}, /**< PALESTINIAN TERRITORY,OCCUPIED */
    {wifi_countrycode_PT,"PT"}, /**< PORTUGAL */
    {wifi_countrycode_PW,"PW"}, /**< PALAU */
    {wifi_countrycode_PY,"PY"}, /**< PARAGUAY */
    {wifi_countrycode_QA,"QA"}, /**< QATAR */
    {wifi_countrycode_RE,"RE"}, /**< REUNION */
    {wifi_countrycode_RO,"RO"}, /**< ROMANIA */
    {wifi_countrycode_RS,"RS"}, /**< SERBIA */
    {wifi_countrycode_RU,"RU"}, /**< RUSSIAN FEDERATION */
    {wifi_countrycode_RW,"RW"}, /**< RWANDA */
    {wifi_countrycode_SA,"SA"}, /**< SAUDI ARABIA */
    {wifi_countrycode_SB,"SB"}, /**< SOLOMON ISLANDS */
    {wifi_countrycode_SD,"SD"}, /**< SUDAN */
    {wifi_countrycode_SE,"SE"}, /**< SWEDEN */
    {wifi_countrycode_SC,"SC"}, /**< SEYCHELLES */
    {wifi_countrycode_SG,"SG"}, /**< SINGAPORE */
    {wifi_countrycode_SH,"SH"}, /**< SAINT HELENA */
    {wifi_countrycode_SI,"SI"}, /**< SLOVENIA */
    {wifi_countrycode_SJ,"SJ"}, /**< SVALBARD AND JAN MAYEN */
    {wifi_countrycode_SK,"SK"}, /**< SLOVAKIA */
    {wifi_countrycode_SL,"SL"}, /**< SIERRA LEONE */
    {wifi_countrycode_SM,"SM"}, /**< SAN MARINO */
    {wifi_countrycode_SN,"SN"}, /**< SENEGAL */
    {wifi_countrycode_SO,"SO"}, /**< SOMALIA */
    {wifi_countrycode_SR,"SR"}, /**< SURINAME */
    {wifi_countrycode_ST,"ST"}, /**< SAO TOME AND PRINCIPE */
    {wifi_countrycode_SV,"SV"}, /**< EL SALVADOR */
    {wifi_countrycode_SY,"SY"}, /**< SYRIAN ARAB REPUBLIC */
    {wifi_countrycode_SZ,"SZ"}, /**< SWAZILAND */
    {wifi_countrycode_TA,"TA"}, /**< TRISTAN DA CUNHA */
    {wifi_countrycode_TC,"TC"}, /**< TURKS AND CAICOS ISLANDS */
    {wifi_countrycode_TD,"TD"}, /**< CHAD */
    {wifi_countrycode_TF,"TF"}, /**< FRENCH SOUTHERN TERRITORIES */
    {wifi_countrycode_TG,"TG"}, /**< TOGO */
    {wifi_countrycode_TH,"TH"}, /**< THAILAND */
    {wifi_countrycode_TJ,"TJ"}, /**< TAJIKISTAN */
    {wifi_countrycode_TK,"TK"}, /**< TOKELAU */
    {wifi_countrycode_TL,"TL"}, /**< TIMOR-LESTE (EAST TIMOR) */
    {wifi_countrycode_TM,"TM"}, /**< TURKMENISTAN */
    {wifi_countrycode_TN,"TN"}, /**< TUNISIA */
    {wifi_countrycode_TO,"TO"}, /**< TONGA */
    {wifi_countrycode_TR,"TR"}, /**< TURKEY */
    {wifi_countrycode_TT,"TT"}, /**< TRINIDAD AND TOBAGO */
    {wifi_countrycode_TV,"TV"}, /**< TUVALU */
    {wifi_countrycode_TW,"TW"}, /**< TAIWAN, PROVINCE OF CHINA */
    {wifi_countrycode_TZ,"TZ"}, /**< TANZANIA, UNITED REPUBLIC OF */
    {wifi_countrycode_UA,"UA"}, /**< UKRAINE */
    {wifi_countrycode_UG,"UG"}, /**< UGANDA */
    {wifi_countrycode_UM,"UM"}, /**< UNITED STATES MINOR OUTLYING ISLANDS */
    {wifi_countrycode_US,"US"}, /**< UNITED STATES */
    {wifi_countrycode_UY,"UY"}, /**< URUGUAY */
    {wifi_countrycode_UZ,"UZ"}, /**< UZBEKISTAN */
    {wifi_countrycode_VA,"VA"}, /**< HOLY SEE (VATICAN CITY STATE) */
    {wifi_countrycode_VC,"VC"}, /**< SAINT VINCENT AND THE GRENADINES */
    {wifi_countrycode_VE,"VE"}, /**< VENEZUELA */
    {wifi_countrycode_VG,"VG"}, /**< VIRGIN ISLANDS, BRITISH */
    {wifi_countrycode_VI,"VI"}, /**< VIRGIN ISLANDS, U.S. */
    {wifi_countrycode_VN,"VN"}, /**< VIET NAM */
    {wifi_countrycode_VU,"VU"}, /**< VANUATU */
    {wifi_countrycode_WF,"WF"}, /**< WALLIS AND FUTUNA */
    {wifi_countrycode_WS,"WS"}, /**< SAMOA */
    {wifi_countrycode_YE,"YE"}, /**< YEMEN */
    {wifi_countrycode_YT,"YT"}, /**< MAYOTTE */
    {wifi_countrycode_YU,"YU"}, /**< YUGOSLAVIA */
    {wifi_countrycode_ZA,"ZA"}, /**< SOUTH AFRICA */
    {wifi_countrycode_ZM,"ZM"}, /**< ZAMBIA */
    {wifi_countrycode_ZW,"ZW"}, /**< ZIMBABWE */
    {wifi_countrycode_AX,"AX"}, /**< ALAND_ISLANDS */
    {wifi_countrycode_BL,"BL"}, /**< SAINT_BARTHELEMY */
    {wifi_countrycode_CW,"CW"}, /**< CURACAO */
    {wifi_countrycode_MF,"MF"}, /**< SAINT_MARTIN */
    {wifi_countrycode_SX,"SX"}, /**< SINT_MAARTEN */
    {0,  NULL}
};

typedef struct _qca_sta_events {
    wifi_apAuthEvent_callback auth_cb;
    wifi_apAssociatedDevice_callback associated_cb;
    wifi_apAuthenticatedEvent_callback authenticated_cb;
    wifi_apDeAuthEvent_callback deauth_cb;
    wifi_apDisassociatedDevice_callback disassociated_cb;
    wifi_newApAssociatedDevice_callback newapassociated_cb;
} qca_wifi_driver_sta_events_t;

typedef struct _qca_driver_events {
    qca_wifi_driver_sta_events_t sta_ev;
    wifi_chan_eventCB_t chan_ev;
    wifi_scanResults_callback scanResults_cb;
    wifi_vapstatus_callback vapstatus_cb;
    wifi_steering_eventCB_t steering_cb;
    wifi_steerTriggered_callback steerTriggered_cb;
} qca_wifi_driver_events_t;

//QCA NL driver events
typedef struct {
    qca_wifi_driver_events_t qca_driver_events;
    int qca_nl_sockfd;
    struct sockaddr_nl qca_nl_sockaddr;
    wifi_cfg80211_context *g_cfg80211_ctx;
} qca_hal_driver_data_t;

qca_hal_driver_data_t qca_nl_drv_ctx = { .qca_nl_sockfd = -1 };
int g_acl_entries = 0;
u_int8_t g_acl_list[128][MACADDRESS_SIZE] = {0};

/*
 * MACAddData - MAC Address data octets
 */
#define MACAddData(_arg) __Midx(_arg, 0), __Midx(_arg, 1), __Midx(_arg, 2), __Midx(_arg, 3), __Midx(_arg, 4), __Midx(_arg, 5)
#define __Midx(_arg, _i) (((u_int8_t *)_arg)[_i])
#define MACAddFmt(_sep) "%02X" _sep "%02X" _sep "%02X" _sep "%02X" _sep "%02X" _sep "%02X"

extern int device_deauthenticated(int ap_index, char *mac, int reason);
extern int device_disassociated(int ap_index, char *mac, int event_type);
extern int device_associated(int apIndex,wifi_associated_dev_t *associated_dev);

typedef  enum
{
    COSA_DML_WIFI_STD_a             = 1,
    COSA_DML_WIFI_STD_b             = 2,
    COSA_DML_WIFI_STD_g             = 4,
    COSA_DML_WIFI_STD_n             = 8,
    COSA_DML_WIFI_STD_ac            = 16,
    COSA_DML_WIFI_STD_ax            = 32,
}COSA_DML_WIFI_STD;

#ifdef _PLATFORM_IPQ807x
int RADIO_VAPS_2G [] = {0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30,32};
int RADIO_VAPS_5G [] = {1,3,5,7,9,11,13,15,17,19,21,23,25,27,29,31,33};
int RADIO_VAPS_6G [] = {40,41,42,43,44,45,46,47,50};
#else
int RADIO_VAPS_2G [] = {0,2,4,6,8,10,12,14,24,26,28,30,32,34,36,38,48};
int RADIO_VAPS_5G [] = {1,3,5,7,9,11,13,15,25,27,29,31,33,35,37,39,49};
int RADIO_VAPS_6G [] = {16,17,18,19,20,21,22,23,40,41,42,43,44,45,46,47,50};
#endif

static int _syscmd(char *cmd, char *retBuf, int retBufSize)
{
    FILE *f;
    char *ptr = retBuf;
    int bufSize=retBufSize, bufbytes=0, readbytes=0, cmd_ret=0;
    wifi_hal_dbg_print(WIFI_HAL_DBG, "Executing command : %s", cmd);
    if((f = popen(cmd, "r")) == NULL)
    {
        fprintf(stderr,"\npopen %s error\n", cmd);
        return RETURN_ERR;
    }
    while(!feof(f))
    {
        *ptr = 0;
        if(bufSize>=128)
        {
            bufbytes=128;
        }
        else
        {
            bufbytes=bufSize-1;
        }
        fgets(ptr,bufbytes,f);
        readbytes=strlen(ptr);
        if(!readbytes)
        {
            break;
        }
        bufSize-=readbytes;
        ptr += readbytes;
    }

    cmd_ret = pclose(f);
    retBuf[retBufSize-1]=0;
    return cmd_ret >> 8;
}

int findradio(int c) {
        int ans = -1;
        for(int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++) {
                if (c == VAP_RADIO_2G[i]) {
                        ans = wifi_radios.index_2g ;
                        break;
                } else if (c == VAP_RADIO_5G[i]){
                        ans = wifi_radios.index_5g;
                        break;
                } else if (c == VAP_RADIO_6G[i]){
                        ans = wifi_radios.index_6g;
                        break;
                }
        }
               return ans;
}

void get_formatted_time(char *time)
{
    struct tm *tm_info;
    struct timeval tv_now;
    char tmp[128];

    gettimeofday(&tv_now, NULL);
    tm_info = localtime(&tv_now.tv_sec);
    strftime(tmp, 128, "%y%m%d-%T", tm_info);
    snprintf(time, 128, "%s.%06d", tmp, (int)tv_now.tv_usec);
}

void tostring(char *str, int num)
{
	int i,rem,len = 0,n;
	n = num;
	while( n != 0)
	{
		len++;
		n /= 10;
	}
	for(i =0; i < len; i++)
	{
		rem = num % 10;
		num = num / 10;
		str[len - (i+1)] = rem + '0';

	}
	str[len] = '\0';
}
void wifi_hal_logger(char *buffer)
{
    char time[128] = {0};

    FILE *fp_log = NULL;
    struct stat st;

    stat(WIFI_HAL_LOG_FILE0, &st);
    if(st.st_size >= WIFI_HAL_LOG_FILE_SIZE)
    {
        rename(WIFI_HAL_LOG_FILE0, WIFI_HAL_LOG_FILE1);
        fp_log = fopen(WIFI_HAL_LOG_FILE0, "w");
    }
    else
    {
        fp_log = fopen(WIFI_HAL_LOG_FILE0, "a+");
    }
    if (fp_log == NULL)
    {
        return;
    }

    get_formatted_time(time);
    fprintf(fp_log, "%s: [wifi_hal] ", time);
    fprintf(fp_log, "%s\n", buffer);
    fclose(fp_log);
}
void wifi_hal_dbg_print(int level, char *format, ...)
{
    char buffer[4096] = {0};
    va_list list;
    FILE *fp_dbg = NULL;
    int stored_level;

    va_start(list, format);
    vsnprintf(buffer, sizeof(buffer), format, list);
    va_end(list);

    fp_dbg = fopen(WIFI_HAL_DBG_FILE, "r");
    if(fp_dbg == NULL)
    {
        if(level >= WIFI_HAL_INFO)
        {
            wifi_hal_logger(buffer);
        }
    }
    else
    {
        fscanf(fp_dbg, "%d", &stored_level);
        fclose(fp_dbg);
        if(level >= stored_level)
        {
            wifi_hal_logger(buffer);
        }
    }
}



u_int8_t qca_syscfg_get_radio_enabled (int radioIndex)
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int ret = -1;

    snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radioIndex);
    ret =  _syscmd(cmd, buf, sizeof(buf));
    if((ret != 0) || (strlen(buf) == 0)) {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"WiFi radios are not detected %s:%d \n",__func__, __LINE__);
            return RETURN_ERR;
    }

     return atoi(buf);
}
/*Initialize the structure globally to store the radio's index details and
used across the functions */

void qca_mapAgentRestart ()
{
       system("systemctl restart qca-ezmesh &");
       system("systemctl restart qca-wsplcd &");
}

int qca_getRadiosIndex()
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int frequency;
    char radio[10];
    int ret;


    wifi_radios.radio_2g_enabled = 0;
    wifi_radios.radio_5g_enabled = 0;
    wifi_radios.radio_6g_enabled = 0;

    // To get number of radios present in target device
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Entered into the function %s:%d \n",__func__, __LINE__);
    snprintf(cmd, sizeof(cmd), "ls /sys/class/net/ | grep '^wifi' | wc -l");
    ret =  _syscmd(cmd, buf, sizeof(buf));
    if((ret != 0) || (strlen(buf) == 0)) {
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"WiFi radios are not detected %s:%d \n",__func__, __LINE__);
	    return RETURN_ERR;
    }
    wifi_radios.count = atoi(buf);

    // To get name of all the radios present in tarwifi_radios.get devices
    snprintf(cmd, sizeof(cmd), "ls /sys/class/net/ | grep '^wifi' | cut -d ':' -f1 | cut -d ' ' -f 2");
    ret = _syscmd(cmd, buf, sizeof(buf));
    if((ret != 0) || (strlen(buf) == 0)) {
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"WiFi radios are not detected %s:%d \n",__func__, __LINE__);
	    return RETURN_ERR;
    }
    snprintf(wifi_radios.names, sizeof(wifi_radios.names), buf);

    // To get the radio index from the frequency in wifi_radioswhich the radio operating
    for (int index = 0; index < wifi_radios.count; index++){
	    snprintf(radio, sizeof(radio), "wifi%d", index);
	    if (strstr(wifi_radios.names, radio) != NULL){
		    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/supported_bands", radio);
		    ret = _syscmd(cmd, buf, sizeof(buf));
		    if((ret != 0) || (strlen(buf) == 0)) {
			    wifi_hal_dbg_print(WIFI_HAL_DBG,"Could not get the frequency of the radio : %s, %s:%d \n",radio ,__func__, __LINE__);
			    return RETURN_ERR;
		    }
		    frequency = atoi(buf);

		    if (frequency == 2) {
			    wifi_radios.index_2g = index;
                            wifi_radios.radio_2g_enabled = qca_syscfg_get_radio_enabled(wifi_radios.index_2g);
		    }
		    else if (frequency == 5) {
			    wifi_radios.index_5g = index;
                            wifi_radios.radio_5g_enabled = qca_syscfg_get_radio_enabled(wifi_radios.index_5g);
		    }
		    else if (frequency == 6) {
			    wifi_radios.index_6g = index;
                            wifi_radios.radio_6g_enabled = qca_syscfg_get_radio_enabled(wifi_radios.index_6g);
		    }
	    }
    }

    snprintf(cmd, sizeof(cmd), "syscfg get ezmesh.config.Enable");
    ret = _syscmd(cmd, buf, sizeof(buf));
    wifi_radios.ezmesh_enabled = atoi(buf);

    return RETURN_OK;
}

int qca_getDefaultApIndex(int radioIndex)
{
    if(radioIndex == wifi_radios.index_2g)
    {
        return PRI_2G;
    }
    else if(radioIndex == wifi_radios.index_5g)
    {
        return PRI_5G;
    }
    else if(radioIndex == wifi_radios.index_6g)
    {
        return PRI_6G;
    }
}

struct chan_change_evt_t {
    u_int8_t channel;
    u_int16_t freq;
    u_int16_t puncture_bitmap;
    u_int16_t reg_punc_bitmap;
};

int isValidAPIndex(int apIndex)
{
    char ap_dir[MAX_BUF_SIZE] = {0};

    snprintf(ap_dir, sizeof(ap_dir), "/sys/class/net/%s%d", AP_PREFIX, apIndex);

    if((access(ap_dir, F_OK ) != -1) && (apIndex >= PRI_2G &&
        apIndex < MAX_INTERFACES))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}


uint16_t qca_mapbsstype_status (const uint16_t apIndex) {

	uint16_t MapBSSType = 0;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};

	if (!isValidAPIndex(apIndex)) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Vap is not enabled %s:%d apIndex:%d\n",__func__, __LINE__,apIndex);
		return RETURN_OK;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d apIndex:%d\n",__func__, __LINE__,apIndex);

	snprintf(cmd, sizeof(cmd), "syscfg get wireless.ath%d.MapBSSType",apIndex);
	_syscmd(cmd, buf, sizeof(buf));
	buf[strcspn(buf, "\n")] = '\0';

	if (buf[0] == '\0' || buf[0] == ' ' || buf[0] == '\n') {
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));

		//set as FH at default.
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.ath%d.MapBSSType %d",apIndex,MAP_BSS_TYPE_FRONTHAUL);
		_syscmd(cmd, buf, sizeof(buf));
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d MapBSSType:%d\n",__func__, __LINE__,MAP_BSS_TYPE_FRONTHAUL);
		return RETURN_OK;
	}
	MapBSSType = atoi(buf);
	if (!MapBSSType) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Return Err %s:%d apIndex:%d\n",__func__, __LINE__,apIndex);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"return ok %s:%d MapBSSType:%d apIndex=%d\n",__func__, __LINE__,MapBSSType,apIndex);
	return MapBSSType;
}

int qca_hostapdRaw_Rem_Add(int apIndex)
{
	int ret = -1;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int radio = 0, enable = 0;

	wifi_getApRadioIndex(apIndex, &radio);
	snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
	_syscmd(cmd, buf, sizeof(buf));
	enable = atoi(buf);
	if((strlen(buf) != 0) && (enable !=0))
	{
            ret = qca_mapbsstype_status(apIndex);
            if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) {   // MESH skip bringing up of teardown vaps
                  return RETURN_OK;
            }

	    snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE %s%d", AP_PREFIX, apIndex);
	    ret = _syscmd(cmd, buf, sizeof(buf));
	    if (ret != 0)
	    {
		    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
		    return RETURN_ERR;
	    }

	    snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw ADD bss_config=%s%d:/nvram/hostapd%d.conf", AP_PREFIX, apIndex, apIndex);
	    ret = _syscmd(cmd, buf, sizeof(buf));

	    if ((ret != 0) && (strlen(buf) == 0))
            {
                    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
                    return RETURN_ERR;
            }
	}

	return RETURN_OK;
}

int isValidRadioIndex(int radioIndex)
{
    char wifi_dir[MAX_BUF_SIZE] = {0};

    snprintf(wifi_dir, sizeof(wifi_dir), "/sys/class/net/%s%d", RADIO_PREFIX,
             radioIndex);

    if(access(wifi_dir, F_OK ) != -1) {
        return 1;
    }
    else
    {
        return 0;
    }
}

int qca_nl_cfg80211_init()
{
    int ret;

    qca_nl_drv_ctx.g_cfg80211_ctx =  (wifi_cfg80211_context *)malloc(sizeof(wifi_cfg80211_context));
    if (!qca_nl_drv_ctx.g_cfg80211_ctx) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s: Memmory allocation failed\n",__func__);
        return RETURN_ERR;
    }

    /* Fill the private socket id for command and events */
    qca_nl_drv_ctx.g_cfg80211_ctx->pvt_cmd_sock_id = DEFAULT_NL80211_CMD_SOCK_ID;
    qca_nl_drv_ctx.g_cfg80211_ctx->pvt_event_sock_id = 0;

    /*Initializing event related members to zero for not event supporting module*/
    qca_nl_drv_ctx.g_cfg80211_ctx->event_thread_running = 0;
    qca_nl_drv_ctx.g_cfg80211_ctx->event_sock = NULL;

    ret = wifi_init_nl80211((qca_nl_drv_ctx.g_cfg80211_ctx));
    if (ret) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d inside NL init failure \n", __func__,  __LINE__);
        return -EIO;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d inside NL init success \n", __func__,  __LINE__);

    return 0;
}

static void qca_handle_iw_event(const u_int8_t *data, u_int32_t dataLen, int sysIndex)
{
        struct iw_event event;
        const u_int8_t *dataEnd = data + dataLen;
        char ifname[IFNAMSIZ + 1];
        char log_buf[1024] = {0};
        char mac[MAX_BUF_SIZE] = {0};
        int reason;
	u_int8_t channel_no = 0;
	u_int8_t apIndex = 0;
        char buf[MAX_BUF_SIZE] = {0};
        char cmd[MAX_CMD_SIZE] = {0};
	int radioIndex = -1;
	int ret;

    while (data + IW_EV_LCP_LEN <= dataEnd) {
        memcpy(&event, data, IW_EV_LCP_LEN);  // copy in to ensure alignment

        if (event.len <= IW_EV_LCP_LEN || data + event.len > dataEnd) {
            //wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d Malformed event length %u (available %zu) \n", __func__, event.len, dataEnd - data);
            break;
        }

        if((if_indextoname (sysIndex, (char*)ifname) != NULL)) {
            switch (event.cmd) {
                case IWEVCUSTOM:
                    {
                        if (event.len >= IW_EV_POINT_LEN) {
                                memcpy((char *)&event.u.data.length,data + IW_EV_LCP_LEN, sizeof(struct iw_event) - ((char *)&event.u.data.length - ((char *) &event)));

                                switch (event.u.data.flags) {
                                //wifi_apAuthenticatedEvent_callback_register
                                //wifi_apAuthEvent_callback_register
                                    case IEEE80211_EV_AUTH_IND_AP:
                                            {
                                                    struct ev_msg *leave_msg_auth;
                                                    leave_msg_auth = (struct ev_msg *)(data + IW_EV_POINT_LEN);
                                                    wifi_apAuthenticatedEvent_callback authenticated_cb = qca_nl_drv_ctx.qca_driver_events.sta_ev.authenticated_cb;
                                                    strlcat(mac, macaddr_to_str(leave_msg_auth->addr), 18);
                                                    snprintf(log_buf, sizeof(log_buf), "IEEE80211_EV_AUTH_IND_AP MAC address : %s\n",mac);
                                                    write_to_file(event_log, log_buf);
                                                    if(authenticated_cb != NULL) {
                                                            int apIndex = -1;
                                                            wifi_getIndexFromName(ifname, &apIndex);
                                                            (*authenticated_cb)(apIndex, mac);
                                                    }
                                            }
                                            break;
                                //wifi_apDeAuthEvent_callback_register
                                case IEEE80211_EV_DEAUTH_IND_AP:
                                            {
                                                    struct ev_msg *msg_deauth;
                                                    msg_deauth = (struct ev_msg *)(data + IW_EV_POINT_LEN);
                                                    wifi_apDeAuthEvent_callback deauth_cb = qca_nl_drv_ctx.qca_driver_events.sta_ev.deauth_cb;
                                                    strlcat(mac, macaddr_to_str(msg_deauth->addr), 18);
                                                    snprintf(log_buf, sizeof(log_buf), "IEEE80211_EV_DEAUTH_IND_AP MAC address : %s\n",mac);
                                                    write_to_file(event_log, log_buf);
                                                    if(deauth_cb != NULL)
                                                    {
                                                            int apIndex = -1;
                                                            wifi_getIndexFromName(ifname, &apIndex);
                                                            (*deauth_cb)(apIndex, mac,reason);
                                                    }
                                            }
                                            break;
                                    //wifi_chan_eventRegister
                                case IEEE80211_EV_CHAN_CHANGE:

#if 0
					if (event.u.data.length == sizeof(struct chan_change_evt_t) &&
                                            data + IW_EV_POINT_LEN + event.u.data.length <= dataEnd) {
                                        struct chan_change_evt_t chan_det = {0};

                                        memcpy(&chan_det, data + IW_EV_POINT_LEN, event.u.data.length);
                                        event.u.freq.m = chan_det.channel;
                                    }
#endif
                                    break;
                                    //wifi_chan_eventRegister
                                case IEEE80211_EV_RADAR_DETECTED:
                                    if (event.u.data.length == sizeof(u_int16_t) &&
                                            data + IW_EV_POINT_LEN + event.u.data.length <= dataEnd) {
#if 0
                                        wlanif_radarEvent_t radar;
                                        u_int16_t freq;

                                        memcpy(&freq, data + IW_EV_POINT_LEN, event.u.data.length);
                                        radar.freq = freq;
                                        radar.sysIndex = sysIndex;
#endif
                                    }
                                    break;

                                case IEEE80211_EV_ASSOC_IND_AP:
                                    {
                                            struct ev_msg *msg_assoc;
                                            wifi_associated_dev_t assoc_dev;
                                            msg_assoc = (struct ev_msg *)(data + IW_EV_POINT_LEN);
                                            memset(&assoc_dev, 0, sizeof(wifi_associated_dev_t));
                                            wifi_newApAssociatedDevice_callback assoc_cb = qca_nl_drv_ctx.qca_driver_events.sta_ev.newapassociated_cb;
                                            memcpy(assoc_dev.cli_MACAddress, msg_assoc->addr,sizeof(msg_assoc->addr));
					    assoc_dev.cli_Active = TRUE;
                                            strlcat(mac, macaddr_to_str(msg_assoc->addr), 18);
                                            snprintf(log_buf, sizeof(log_buf), "IEEE80211_EV_ASSOC_IND_AP MAC address : %s\n",mac);
                                            write_to_file(event_log, log_buf);
                                            if(assoc_cb != NULL)
                                            {
                                                    int apIndex = -1;
                                                    wifi_getIndexFromName(ifname, &apIndex);
                                                    (*assoc_cb)(apIndex,&assoc_dev);
                                            }
                                    }
                                    break;
                                    //wifi_apAssociatedDevice_callback_register
                                    //wifi_newApAssociatedDevice_callback_register
                                    //wifi_vapstatus_callback_register
                                    //wifi_scanResults_callback_register
                            }
                        }
                    }

                case IWEVEXPIRED:
                   if (event.len == IW_EV_LCP_LEN + sizeof(event.u))
                   {
                           struct sockaddr *saddr;
                           struct ev_msg leave_msg;
                           char mac[MAX_BUF_SIZE] = {0};
                           const struct iw_event *disassocEvent;
                           int reason;

                           wifi_apDisassociatedDevice_callback callback = qca_nl_drv_ctx.qca_driver_events.sta_ev.disassociated_cb;
                           saddr = (struct sockaddr *)(data + IW_EV_LCP_LEN);
                           if (saddr->sa_family == ARPHRD_ETHER) {
                                   memcpy(leave_msg.addr, saddr->sa_data, sizeof(mac_address_t));
                                   strlcat(mac, macaddr_to_str(leave_msg.addr), 18);
                           }
                           snprintf(log_buf, sizeof(log_buf), "IWEVEXPIRED MAC address : %s\n",mac);
                           write_to_file(event_log, log_buf);
                           memcpy(&event.u, data + IW_EV_LCP_LEN, sizeof(event.u));
                           disassocEvent = (const struct iw_event *)&event;
                           reason = disassocEvent->u.data.flags;
                           if ( callback != NULL) {
                                   int apIndex = -1;
                                   wifi_getIndexFromName(ifname, &apIndex);
                                   (*callback)(apIndex, mac, reason);
                           }
                   }
                           break;
                default:
                    {
                        // We do not need to handle any other events.
                        //    wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: Unhandled event %u len %u \n", __func__, event.cmd, event.len);
                    }
                    break;
            }
        }
        data += event.len;
    }
}

static int qca_handle_driver_events(struct nlmsghdr *hdr)
{
    struct ifinfomsg *ifi = NLMSG_DATA(hdr);

    if (hdr->nlmsg_type!= RTM_NEWLINK)
        return 0;

    if (hdr->nlmsg_len > NLMSG_ALIGN(sizeof(struct ifinfomsg)))
    {
        int attrlen = hdr->nlmsg_len - NLMSG_ALIGN(sizeof(struct ifinfomsg));
        //struct rtattr *attr = (void *) ((char *) ifi + NLMSG_ALIGN(sizeof(struct ifinfomsg)));
        struct rtattr *attr = IFLA_RTA(ifi);
        const size_t RTATTR_LEN = RTA_ALIGN(sizeof(*attr));
        char *ifname = NULL;

        while (RTA_OK(attr, attrlen))
        {
            if(attr->rta_type == IFLA_WIRELESS)
            {
                const u_int8_t *data = ((const u_int8_t *) attr) + RTATTR_LEN;
                qca_handle_iw_event(data, attr->rta_len - RTATTR_LEN, ifi->ifi_index);
            }

            attr = RTA_NEXT(attr, attrlen);
        }
    }
}

static void qc_netlink_receive(int sock, void *eloop_ctx, void *sock_ctx)
{
    struct sockaddr_nl from;
    socklen_t fromlen;
    char buff[8192] = {0};
    struct nlmsghdr *nlhdr;
    int max_events = 10, left;

try_again:
    fromlen = sizeof(from);
    left = recvfrom(sock, buff, sizeof(buff), MSG_DONTWAIT, (struct sockaddr *) &from, &fromlen);

    if (left < 0) {
        if (errno != EINTR && errno != EAGAIN) {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d netlink recieve failed : %s \n", __func__, __LINE__, strerror(errno));
            return;
        }
    }

    nlhdr = (struct nlmsghdr *)buff;

    while (NLMSG_OK(nlhdr, left)) {
        switch(nlhdr->nlmsg_type) {
            case RTM_NEWLINK:
            //case RTM_DELLINK:
                qca_handle_driver_events(nlhdr);
                break;
            default:
                break;
        }
        nlhdr = NLMSG_NEXT(nlhdr, left);
    }

    if (left > 0) {
         wifi_hal_dbg_print(WIFI_HAL_DBG,"netlink: %d extra bytes in the end of "
                "netlink message \n", left);
     }

     if (--max_events > 0) {
         /*
          * Try to receive all events in one eloop call in order to
          * limit race condition on cases where AssocInfo event, Assoc
          * event, etc.. are received more or less at the
          * same time.
          **/
         goto try_again;
     }
}

static void* qca_nl_eloop_run_thread(void *data)
{
    eloop_run();

    pthread_detach(pthread_self());
    pthread_exit(0);
}

static int qca_nl_driver_event_framework()
{
    if (eloop_init(NULL))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d eloop init failure\n", __func__,  __LINE__);
        return -1;
    }

    qca_nl_drv_ctx.qca_nl_sockfd = socket (PF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (qca_nl_drv_ctx.qca_nl_sockfd < 0) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d NL event sock init failure \n", __func__,  __LINE__);
        goto out;
    }

    if (fcntl(qca_nl_drv_ctx.qca_nl_sockfd, F_SETFL, fcntl(qca_nl_drv_ctx.qca_nl_sockfd, F_GETFL) | O_NONBLOCK)) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d NL event sock non block set failure \n", __func__,  __LINE__);
        goto err;
    }

    memset (&qca_nl_drv_ctx.qca_nl_sockaddr, 0, sizeof(qca_nl_drv_ctx.qca_nl_sockaddr));
    qca_nl_drv_ctx.qca_nl_sockaddr.nl_family = AF_NETLINK;
    //qca_nl_drv_ctx.qca_nl_sockaddr.nl_pid = getpid();
    qca_nl_drv_ctx.qca_nl_sockaddr.nl_groups = RTMGRP_LINK;

    if (bind(qca_nl_drv_ctx.qca_nl_sockfd, (struct sockaddr *)&qca_nl_drv_ctx.qca_nl_sockaddr, sizeof(qca_nl_drv_ctx.qca_nl_sockaddr)) <0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d NL event sock bind failure\n", __func__,  __LINE__);
        return -1;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d qca nl eloop run starting... \n", __func__,  __LINE__);

    if (eloop_register_read_sock(qca_nl_drv_ctx.qca_nl_sockfd, qc_netlink_receive, NULL, NULL))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d eloop register read sock failure\n", __func__,  __LINE__);
        goto eloop_err;
    }

    pthread_t tid;
    if (pthread_create(&tid, NULL, qca_nl_eloop_run_thread, NULL))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d: failing creating eloop run \n", __func__, __LINE__);
    }
    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d qca nl eloop completed \n", __func__,  __LINE__);

    return 0;

eloop_err:
    eloop_destroy();
err:
    close(qca_nl_drv_ctx.qca_nl_sockfd);
out:
    return -1;
}

void qca_nl_wifi_deinit()
{
    if (qca_nl_drv_ctx.g_cfg80211_ctx != NULL) {
        wifi_destroy_nl80211(qca_nl_drv_ctx.g_cfg80211_ctx);
        free(qca_nl_drv_ctx.g_cfg80211_ctx);
        qca_nl_drv_ctx.g_cfg80211_ctx = NULL;
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]:[%d] NL deinit success \n", __func__,__LINE__);
}

void cfg80211_aclgetmac_cb(struct cfg80211_data *buffer)
{
    memcpy(&g_acl_list[g_acl_entries * MACADDRESS_SIZE], (char *)buffer->data, MACADDRESS_SIZE);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"%s mac: "MACAddFmt(":") "\n", __func__, MACAddData(g_acl_list[g_acl_entries * MACADDRESS_SIZE]));
    g_acl_entries++;
}

static char *macaddr_to_str(u_int8_t *addr)
{
    static char string[3 * ETHER_ADDR_LEN];

    memset(string, 0, sizeof(string));
    if (addr) {
        snprintf(string, sizeof(string),
             "%02x:%02x:%02x:%02x:%02x:%02x",
             addr[0], addr[1], addr[2],
             addr[3], addr[4], addr[5]);
    }

    return string;
}

int send_command_set_cfg80211( wifi_cfg80211_context *cfgCtx, const char *ifname, int op, int ven_sub_cmd, int cmd, int *data, size_t buflen)
{
    int ret;
    struct cfg80211_data buffer;
    buffer.data = data;
    if(op == IEEE80211_WMMPARAMS_NOACKPOLICY)
    {
            buffer.length = buflen;
            buffer.flags  = data[2];
    } else if(cmd == QCA_NL80211_VENDORSUBCMD_AC_PARAMS)
    {
	    buffer.length = data[0];
            buffer.flags = data[3];
	    op = data[1];
    }
    else
    {
            buffer.length = buflen;
    }
    buffer.parse_data = 0;
    if (cmd == QCA_NL80211_VENDOR_SUBCMD_GET_ACLMAC) {
        buffer.callback = &cfg80211_aclgetmac_cb;
    } else {
        buffer.callback = NULL;
    }

    buffer.parse_data = 0;
    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d get ifname:%s op:%d\n", __func__,  __LINE__, ifname, op);
    if((ret=wifi_cfg80211_user_send_generic_command(cfgCtx,
                    /*QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION,*/ ven_sub_cmd,
                    /*QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,*/ cmd,
                    op,
                    (const char *)ifname,
                    (char *)&buffer, buflen)) < 0)
    {
        return -EIO;
    }

    return 0;
}

int send_command_get_cfg80211( wifi_cfg80211_context *cfgCtx, const char *ifname, int op, int ven_sub_cmd, int cmd, int *data, size_t buflen)
{
    int ret;
    struct cfg80211_data buffer;
    buffer.data = data;
    buffer.length = buflen;
    buffer.parse_data = 0;
    buffer.callback = NULL;
    buffer.parse_data = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d get ifname:%s op:%d\n", __func__,  __LINE__, ifname, op);
    if((ret=wifi_cfg80211_user_send_generic_command(cfgCtx,
                    /*QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION,*/ ven_sub_cmd,
                    /*QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,*/ cmd,
                    op,
                    (const char *)ifname,
                    (char *)&buffer, buflen)) < 0)
    {
        return -EIO;
    }

    return 0;
}

/* For Getting Current Interface Name from corresponding hostapd configuration  */
void GetInterfaceName(char *interface_name, char *conf_file)
{
    char path[MAX_BUF_SIZE] = {0},output_string[MAX_BUF_SIZE] = {0};
    char fname[MAX_BUF_SIZE] = {0};
    int count = 0;
    char *interface = NULL;
    FILE *fp = NULL;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    fp = fopen(conf_file, "r");
    if(fp == NULL)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"conf_file %s not exists \n", conf_file);
        return;
    }
    fclose(fp);

    snprintf(fname,sizeof(fname),"%s%s%s","cat ",conf_file," | "
             "grep interface=");
    fp = popen(fname,"r");
    if(fp == NULL)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to run command in Function %s\n",__FUNCTION__);
        interface_name = NULL;
        return;
    }
    if(fgets(path, sizeof(path)-1, fp) != NULL)
    {
       interface = strchr(path,'=');

       if(interface != NULL)
       {
           strlcpy(output_string, interface+1, sizeof(output_string));
       }
    }

    for(count = 0;output_string[count]!='\n';count++)
    {
        interface_name[count] = output_string[count];
    }
    interface_name[count]='\0';
    pclose(fp);
}

struct hostapd_params
{
    char * name;
    char * value;
};

static int qca_FileParamRead(char *conf_file, char *param, char *output,
                           int output_size)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
    int ret = 0;
    snprintf(cmd, sizeof(cmd), "cat %s | grep \"^%s=\" | cut -d \"=\"  -f 2 | "
             "head -n1 | tr -d \"\\n\"", conf_file, param);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    snprintf(output, output_size, "%s", buf);
    return RETURN_OK;
}

static int qca_FileParamWrite(char *conf_file, struct hostapd_params *list,
                            int item_count)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
    int ret = 0;
    int i = 0;

    for(i=0; i<item_count; i++)
    {
	if ((list[i].name == NULL || list[i].value == NULL || (strlen(list[i].value) == 0)))
	{
	    wifi_hal_dbg_print(WIFI_HAL_ERR,"Error NULL parameter returned");
	    return RETURN_ERR;
	}
#if 0
        ret = qca_FileParamRead(conf_file,list[i].name,buf,sizeof(buf));

        if(ret == RETURN_ERR)
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error reading '%s' param from %s",
			       list[i].name, conf_file);
            return RETURN_ERR;
        }
#endif

	snprintf(cmd, sizeof(cmd), "grep -w %s %s", list[i].name, conf_file);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (strlen(buf) == 0) /* Insert */
        {
           snprintf(cmd, sizeof(cmd), "echo \"%s=%s\" >> %s", list[i].name,
                    list[i].value, conf_file);
        }
        else /* Update */
        {
            snprintf(cmd, sizeof(cmd), "sed -i \"s/^%s=.*/%s=%s/\" %s",
                     list[i].name, list[i].name, list[i].value, conf_file);
        }

        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error writing '%s' param into %s",
                               list[i].name, conf_file);
            return RETURN_ERR;
        }
    }
    return RETURN_OK;
}

/* Replacing qca_FileParamWrite For Updating parameters with Special Characters to corresponding hostapd configuration */
int qca_FileParamUpdate(char *conf_file, char *key, char *value)
{
    char buf[128] = {0}, tmp[128] = {0};
    char *tempFile = strdup("tmpfileXXXXXX");
    int tempFileDescriptor = mkstemp(tempFile);
    FILE *tempStream = fdopen(tempFileDescriptor, "w");
    FILE *fp = fopen(conf_file, "r");

    if(fp == NULL) {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Unable to open conf file Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_ERR;
    }

    if (tempStream == NULL) {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Unable to create temp file %s:%d\n",__func__, __LINE__);
	fclose(fp);
	return RETURN_ERR;
    }

    while(fgets(buf, sizeof(buf), fp) != NULL)
    {
        if(strncmp(buf, key, strlen(key)) == 0)
	{
            snprintf(tmp, sizeof(tmp), "%s=%s\n", key, value);
        }
        else
        {
            strlcpy(tmp, buf, sizeof(buf));
        }
        if(tmp != NULL || tmp != "\n") {
                fprintf(tempStream, "%s", tmp);
	}
    }

    fclose(fp);
    fclose(tempStream);

    remove(conf_file);
    rename(tempFile, conf_file);

    free(tempFile);

    return RETURN_OK;
}

static int qca_hostapdProcessUpdate(int index, char *conf_file,
                                    struct hostapd_params *list, int item_count)
{
    char cmd[MAX_CMD_SIZE] = {0}, output[32] = {0}, ifname[32] = {0};
    char buf[MAX_BUF_SIZE] = {0}, ctrl_interface[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int i = 0;

    GetInterfaceName(ifname,conf_file);

    ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
                          sizeof(ctrl_interface));

    if(ret == RETURN_ERR)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error reading 'ctrl_interface' param "
                           "from %s", conf_file);
	return RETURN_ERR;
    }

    for(i=0; i<item_count; i++)
    {
        snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s SET %s %s",
                 ctrl_interface, ifname, list[i].name, list[i].value);
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Executing command : %s", cmd);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to Execute command : %s", cmd);
            return RETURN_ERR;
        }
    }
    return RETURN_OK;
}

static int qca_reloadAp(int index, char *conf_file)
{
    char cmd[MAX_CMD_SIZE] = {0}, buf[MAX_BUF_SIZE] = {0};
    char ifname[32] = {0}, ctrl_interface[MAX_BUF_SIZE] = {0};
    int ret = 0;

    ret = qca_FileParamRead(conf_file, "ctrl_interface", ctrl_interface,
                          sizeof(ctrl_interface));

    if(ret == RETURN_ERR)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error reading 'ctrl_interface' param "
                           "from %s", conf_file);
        return RETURN_ERR;
    }

    GetInterfaceName(ifname,conf_file);

    snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s reload", ctrl_interface,
             ifname);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Executing command : %s", cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to Execute command : %s", cmd);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s disable",ctrl_interface,
             ifname);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Executing command : %s", cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to Execute command : %s", cmd);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s enable", ctrl_interface,
             ifname);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Executing command : %s", cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to Execute command : %s", cmd);
        return RETURN_ERR;
    }

    return RETURN_OK;
}

static int qca_EnableInterface(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0, enable = 0;
    int radio = 0;

    wifi_getApRadioIndex(apIndex, &radio);
    snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
    _syscmd(cmd, buf, sizeof(buf));
    enable = atoi(buf);
    if((strlen(buf) != 0) && (enable !=0))
    {
        ret = qca_mapbsstype_status(apIndex);
        if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) {   // MESH skip bringing up of teardown vaps
               return RETURN_OK;
        }

        wifi_hal_dbg_print(WIFI_HAL_DBG," Inside %s apIndex: %d", __func__, apIndex);
        snprintf(cmd, sizeof(cmd), "ifconfig %s%d up", AP_PREFIX, apIndex);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s apIndex: %d", __func__, apIndex);
            return RETURN_ERR;
        }
    }
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s apIndex: %d", __func__, apIndex);
    return RETURN_OK;
}

static int qca_DisableInterface(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    snprintf(cmd, sizeof(cmd), "ifconfig %s%d down", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

#ifndef _PLATFORM_IPQ807x
  void qca_reload6G( ) {
       for (int j = 0; j<MAX_6G_INTERFACES; j++)
       {
               if(isValidAPIndex(VAP_RADIO_6G[j]))
               {
                       qca_EnableInterface(VAP_RADIO_6G[j]);
               }
       }
  }
#endif

bool is_vap_in_radio (int vapindex, int radioindex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    char radioname[10] = {0};

    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/ath%d/parent", vapindex);
    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && strlen(buf) == 0)
    {
       return RETURN_ERR;
    }

    snprintf(radioname, sizeof(radioname), "wifi%d", radioindex);
    if (!strcmp(buf, radioname) == 0)
    {
       return RETURN_ERR;
    }
    return RETURN_OK;
}

bool disable_vaps_before_radio (int radioindex, int vaps[], int maxInterface)
{
    int i = 0;
    int ret = 0;
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};

    for (i = 0; i < maxInterface; i++)
    {
       if(is_vap_in_radio(vaps[i], radioindex))
       {
           snprintf(cmd,sizeof(cmd), "ifconfig %s%d down", AP_PREFIX, vaps[i]);
           ret = _syscmd(cmd, buf, sizeof(buf));
           if ((ret != 0) && strlen(buf) == 0)
           {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to disable vap ath%d \n",vaps[i]);
           }
           wifi_hal_dbg_print(WIFI_HAL_DBG,"Disabling vap ath%d \n",vaps[i]);
       }
       else
       {
           continue;
       }
    }
    return RETURN_OK;
}

static int qca_EnableWiFi(int radioIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0, i = 0, enable = 0;

    snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable", radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    enable = atoi(buf);
    if((strlen(buf) != 0) && (enable ==0))
    {
        snprintf(cmd, sizeof(cmd), "syscfg set wireless.wifi%d.enable 1", radioIndex);
        _syscmd(cmd, buf, sizeof(buf));
        snprintf(cmd, sizeof(cmd), "syscfg commit");_syscmd(cmd, buf, sizeof(buf));

    }
    snprintf(cmd, sizeof(cmd), "ifconfig %s%d up", RADIO_PREFIX, radioIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    return RETURN_OK;
}

static int qca_DisableWiFi(int radioIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    // Fixed freeze issue by ensuring respective VAPS are disabled before disabling the radio
    if(radioIndex == wifi_radios.index_2g)
    {
         disable_vaps_before_radio(radioIndex, VAP_RADIO_2G, ARRAY_SZ(VAP_RADIO_2G));
    }
    else if(radioIndex == wifi_radios.index_5g)
    {
         disable_vaps_before_radio(radioIndex, VAP_RADIO_5G, ARRAY_SZ(VAP_RADIO_5G));
    }
    else if(radioIndex == wifi_radios.index_6g)
    {
         disable_vaps_before_radio(radioIndex, VAP_RADIO_6G, ARRAY_SZ(VAP_RADIO_6G));
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: unable to disable radio: %d", __func__, radioIndex);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "ifconfig %s%d down", RADIO_PREFIX, radioIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    snprintf(cmd, sizeof(cmd), "syscfg set wireless.wifi%d.enable 0", radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "syscfg commit");
    _syscmd(cmd, buf, sizeof(buf));

    return RETURN_OK;
}

int qca_getRadioIndexFromRDKIndex(int radioIndex)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(radioIndex == RDK_2G_RADIO)
    {
       radioIndex = wifi_radios.index_2g;
    }
    else if(radioIndex == RDK_5G_RADIO)
    {
       radioIndex = wifi_radios.index_5g;
    }
    else if(radioIndex == RDK_6G_RADIO)
    {
        radioIndex = wifi_radios.index_6g;
    }

    if(!isValidRadioIndex(radioIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Radio Index value rdk radio index radioIndex = %d\n",radioIndex);
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return radioIndex;
}

/*Function for creating MLD interface*/
int qca_createMLD(char* mlo_name, char* mac)
{
    char cmd[MAX_CMD_SIZE]={'\0'}, buf[MAX_BUF_SIZE]={'\0'};
    int ret = 0;

    //Fetching slaves to ensure no other VAPs are already present inside mld.
    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/bonding/slaves", mlo_name);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';
    if(strlen(buf) != 0)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Returning error, MLD:%s configuring has VAPs:%s\n", __func__, __LINE__, mlo_name, buf);
	return RETURN_ERR;
    }
    qca_destroyMLD(mlo_name);

    snprintf(cmd,sizeof(cmd),"iw phy mld-phy0 interface add %s type %s mld_addr %s",mlo_name,AP_MODE,mac);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret != 0)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid MAC address is passed for mld-%s %s\n", mlo_name, mac);
	return RETURN_ERR;
    }
    snprintf(cmd,sizeof(cmd),"ifconfig %s up",mlo_name);
    _syscmd(cmd, buf, sizeof(buf));

    return RETURN_OK;
}

/*Function for destroying MLD interface*/
int qca_destroyMLD(char* mlo_name)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};

    snprintf(cmd,sizeof(cmd), "ifconfig %s down", mlo_name);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd), "iw dev %s del", mlo_name);
    _syscmd(cmd, buf, sizeof(buf));

    return RETURN_OK;
}

/*Function for creating an MLO VAP under a MLD interface*/
int qca_createMLOVap(int apIndex, char* mac, char* mode)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
    int phyIndex = 0, radioIndex = 0;

    snprintf(cmd,sizeof(cmd),"cat /sys/class/net/%s%d/phy80211/index",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';
    phyIndex = strtol(buf, NULL, 10);
    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d destroy",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    wifi_getApRadioIndex(apIndex, &radioIndex);
    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d wlanmode ap -cfg80211",AP_PREFIX,apIndex,RADIO_PREFIX,radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"iw phy phy%d interface add %s%d type %s mld_addr %s",phyIndex,AP_PREFIX,apIndex,AP_MODE,mac);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, mode);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d disablecoext 1", AP_PREFIX, apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"syscfg set nl80211-phyMode-%s%d-mode %s", AP_PREFIX, apIndex, mode);
    _syscmd(cmd, buf, sizeof(buf));

    return RETURN_OK;
}

/*Function for destroying an MLO VAP and creating it NON-MLO vap*/
int qca_destroyMLOVap(int apIndex, char* mode)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
    int radioIndex = 0;

    snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE %s%d",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"ifconfig %s%d down",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"iw %s%d del",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    wifi_getApRadioIndex(apIndex, &radioIndex);
    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d  wlanmode ap ppe_vp ds -cfg80211",RADIO_PREFIX,radioIndex,AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"iw dev %s%d interface add %s%d type %s",RADIO_PREFIX,radioIndex,AP_PREFIX,apIndex,AP_MODE);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "sed -i '/mld_link_macs/d' /nvram/hostapd%d.conf", apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "sed -i '/mld_link_ids/d' /nvram/hostapd%d.conf", apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "sed -i '/mld_mac_addr/d' /nvram/hostapd%d.conf", apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "sed -i \"s/^ssid=.*/ssid=rdkb_alder%d/\" /nvram/hostapd%d.conf", apIndex, apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, mode);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"syscfg set nl80211-phyMode-%s%d-mode %s", AP_PREFIX, apIndex, mode);
    _syscmd(cmd, buf, sizeof(buf));

    return RETURN_OK;
}

/*Function for generating random MAC buy modifying the first 3 nibbles for assiging to MLD interface*/
void generate_macaddr(char *basemac, char *gen_mac, char *match_mac)
{
    int i = 0, nibble0 = 0, nibble1 = 0, nibble3 = 0;
    unsigned char possible_hex[] = "0123456789abcdef";
    unsigned char la_hex[] = "26ae";
    
    srand(time(NULL));
    
    for (i = 0; i < sizeof(possible_hex); i++) {
    	nibble0 = rand() % 16;
    	nibble3 = rand() % 16;
    	if ((basemac[0] != possible_hex[nibble0]) && (basemac[3] != possible_hex[nibble3]) &&
            (match_mac[0] != possible_hex[nibble0]) && (match_mac[3] != possible_hex[nibble3])) {
    	    gen_mac[0] = possible_hex[nibble0];
    	    gen_mac[3] = possible_hex[nibble3];
    	    break;
    	}
    }
    
    gen_mac[2] = basemac[2];
    
    for (i = 0; i < sizeof(la_hex); i++) {
        nibble1 = rand() % 4;
        if ((basemac[1] != la_hex[nibble1]) && (match_mac[1] != la_hex[nibble1])) {
            gen_mac[1] = la_hex[nibble1];
            break;
        }
    }
    
    for (i = 4; i < MAC_LEN-1; i++) {
    	gen_mac[i] = basemac[i];
    }
    
    gen_mac[MAC_LEN-1] = 0;
}

/*Function to ensure that the MAC generated is not already available inside the board*/
int get_unique_mac(char *basemac, char *gen_mac)
{
    FILE *fp = NULL;
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAC_LEN] = {0};
    char macaddr[MAX_INTERFACES][MAC_LEN] = {0};
    char match_mac[MAC_LEN] = {0};
    int i = 0, macid = 0;
    int flag = 1, ret = 0;
    
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    
    snprintf(cmd, sizeof(cmd), "iw dev |  grep -w addr | cut -d ' ' -f2");
    fp = popen(cmd, "r");
    
    if (fp == NULL) {
        perror("Unable to get the mac addresses of interfaces\n");
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Unable to get the mac addresses of interfaces\n");
        return RETURN_ERR;
    }
    
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        if (strncmp(NULL_MAC, buf, MAC_LEN-2) == 0) {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"%s NULL MAC is skipped\n",__func__);
        } else {
            if (i < MAX_INTERFACES) {
                strlcpy(macaddr[i], buf, MAC_LEN-1);
                i++;
            }
        }
    }
    
    strlcpy(match_mac, basemac, MAC_LEN-1);
    
    while (flag) {
	generate_macaddr(basemac, gen_mac, match_mac);
	for (macid = 0; (macid < MAX_INTERFACES) && macaddr[macid] != NULL; macid++) {
	    if (strncmp(gen_mac, macaddr[macid], MAC_LEN-2) == 0) {
	        wifi_hal_dbg_print(WIFI_HAL_DBG,"%s match found\n",__func__);
	        flag = 0;
		strlcpy(match_mac, macaddr[macid], MAC_LEN-1);
	        break;
	    }
	}
	if (flag == 0) {
            /* Not likely still checking */
            flag = 1;
	} else {
	    flag = 0;
	}
    }
    
    pclose(fp);
    
    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_mlo_hostapd_config_update(int apIndex, char *mld_link_macs, char *mld_link_ids, char *mlo_macaddr, char *mlo_ssid)
{
    int param_count = 0, ret = 0;
    char hostapd_file[MAX_BUF_SIZE];
    struct hostapd_params list[10] = {'\0'};

    if (mld_link_macs != NULL && strlen(mld_link_macs) != 0) {
        list[param_count].name = "mld_link_macs";
        list[param_count].value = mld_link_macs;
        param_count++;
    }

    if (mld_link_ids != NULL && strlen(mld_link_ids) != 0) {
        list[param_count].name = "mld_link_ids";
        list[param_count].value = mld_link_ids;
        param_count++;
    }

    if (mlo_macaddr != NULL && strlen(mlo_macaddr) != 0) {
        list[param_count].name = "mld_mac_addr";
        list[param_count].value = mlo_macaddr;
        param_count++;
    }

    if (mlo_ssid != NULL && strlen(mlo_ssid) != 0) {
        list[param_count].name = "ssid";
        list[param_count].value = mlo_ssid;
        param_count++;
    }

    if(isValidAPIndex(apIndex)) {
        snprintf(hostapd_file,sizeof(hostapd_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
        ret = qca_FileParamWrite(hostapd_file, list, param_count);
	 if(ret == RETURN_ERR)
	 {
	     wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error in writing hostapd params\n", __func__, __LINE__);
	     return RETURN_ERR;
	 }
    }
    return RETURN_OK;
}

int qca_handle_mlo_vaps(char* mld_name, char *vaps)
{
    char cmd[MAX_CMD_SIZE] = {'\0'}, buf[MAX_BUF_SIZE] = {'\0'};
    char *token = NULL, *vap_ids = NULL;
    char mld_link_macs [256] = {'\0'}, mld_link_ids [10] = {'\0'};
    int vap_id[3] = {'\0'};
    int apIndex = 0, radioIndex = 0, count = 0, i = 0, ret = 0;

    token = strtok_r(vaps, " ", &vap_ids);
    while (token != NULL)
    {
        sscanf(token, "ath%d", &apIndex);
        vap_id[count] = apIndex;
        count++;
        token = strtok_r(NULL, " ", &vap_ids);
    }

    for(i = 0; i < count; i++)
    {
	snprintf(cmd,sizeof(cmd),"ifconfig %s%d | grep HWaddr | awk '{print $NF}'", AP_PREFIX, vap_id[i]);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
	    return RETURN_ERR;
	}
	buf[strcspn(buf, "\n")] = '\0';

	strlcat(mld_link_macs, buf,sizeof(mld_link_macs));
	strlcat(mld_link_macs, " ", sizeof(mld_link_macs));
	wifi_getApRadioIndex(vap_id[i], &radioIndex);
	snprintf(cmd,sizeof(cmd),"%d ",radioIndex);
	strlcat(mld_link_ids,cmd,sizeof(mld_link_ids));
    }
    mld_link_macs[strlen(mld_link_macs) - 1] = '\0';
    mld_link_ids[strlen(mld_link_ids) - 1] = '\0';

    for(i = 0; i < count; i++)
    {
	ret = qca_mlo_hostapd_config_update(vap_id[i], &mld_link_macs, &mld_link_ids, NULL, NULL);
	if(ret != RETURN_OK)
	{
	    wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error in writing hostapd params for apIndex:%d\n", __func__, __LINE__, apIndex);
	}
	if(qca_hostapdRaw_Rem_Add(vap_id[i]) == RETURN_ERR)
	{
	    wifi_hal_dbg_print(WIFI_HAL_ERR,"Error: Exiting %s:%d\n",__func__, __LINE__);
	    return RETURN_ERR;
	}
    }
    set_mlo_vap_id(count, vap_id, mld_name);
    return RETURN_OK;
}

int qca_process_single_link_mlo(int apIndex, int mld_last_idx, char *mode)
{
    int radioIndex = 0, ret = 0;
    char cmd[MAX_CMD_SIZE] = {'\0'}, buf[MAX_BUF_SIZE] = {'\0'};
    char mld[10], mlo_macaddr[19] = {'\0'};
    char mld_link_macs [256] = {'\0'}, mld_link_ids [10] = {'\0'};

    //Generating unique mac using the phy mac
    snprintf(mld,sizeof(mld),"mld%d", mld_last_idx);
    wifi_getApRadioIndex(apIndex, &radioIndex);
    snprintf(cmd,sizeof(cmd),"cat /sys/class/net/wifi%d/address", radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';
    get_unique_mac(buf, mlo_macaddr);

    //syscfg handling for reboot persist
    snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s-mac %s", mld, mlo_macaddr);
    system(cmd);
    snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s%d-mld %s", AP_PREFIX, apIndex, mld);
    system(cmd);
    snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s-vap_ids %d", mld, apIndex);
    system(cmd);
    set_mlogrp_name(radioIndex, mld);

    //creating MLD interface
    ret = qca_createMLD(mld, mlo_macaddr);
    if(ret != RETURN_OK)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"MLD creation error\n");
        return RETURN_ERR;
    }

    //creating MLO vap
    qca_createMLOVap(apIndex, mlo_macaddr, mode);

    //Updating MLO related parameters in hostapd config file
    snprintf(cmd,sizeof(cmd),"ifconfig %s%d | grep HWaddr | awk '{print $NF}'",AP_PREFIX,apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';
    strlcat(mld_link_macs, buf,sizeof(mld_link_macs));
    snprintf(cmd,sizeof(cmd),"%d",radioIndex);
    strlcat(mld_link_ids,cmd,sizeof(mld_link_ids));
    ret = qca_mlo_hostapd_config_update(apIndex, &mld_link_macs, &mld_link_ids, &mlo_macaddr, NULL);
    if(ret != RETURN_OK)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error in writing hostapd params for apIndex:%d\n", __func__, __LINE__, apIndex);
    }

    //Adding the newly created MLD interface into primary bridge
    snprintf(cmd,sizeof(cmd),"brctl addif brlan0 %s", mld);
    system(cmd);
    snprintf(cmd,sizeof(cmd),"syscfg commit");
    system(cmd);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_process_multi_link_mlo(wifi_mlo_info_t *mlo_info)
{
    char vap_indexes[256] = {'\0'}, mlo_macaddr[19] = {'\0'};
    int vap_id[3] = {0};
    int i = 0, count = 0, radioIndex = 0, ret = 0;
    char *vap = NULL, *out_token = NULL;
    unsigned char flag_2g = 0, flag_5g = 0, flag_6g = 0;
    char cmd[MAX_CMD_SIZE] = {'\0'}, buf[MAX_BUF_SIZE] = {'\0'}, security_mode[MAX_CMD_SIZE] = {'\0'};
    char mld_link_macs [256] = {'\0'}, mld_link_ids [10] = {'\0'}, mlo_ssid[20] = {'\0'}, old_mld_name[IFNAMSIZ] = {'\0'};
    struct hostapd_params params;
    char conf_file[MAX_CONF_SIZE] = {0};

    //Splitting the vap_indexes string into an array and calculating the count of MLO link
    strlcpy(vap_indexes, mlo_info->vap_id, sizeof(vap_indexes));
    vap = vap_indexes;
    out_token = strtok_r(vap,",",&vap);
    while(out_token != NULL)
    {
	vap_id[count] = atoi(out_token);
	out_token = strtok_r(NULL, ",", &vap);
	ret = qca_mapbsstype_status(vap_id[count]);
	if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) { // MESH skip bringing up of teardown vaps
	    wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Error: MESH skip bringing up of teardown vaps  vap_id:%d in MLO grp \n", __func__,  __LINE__, vap_id[count]);
	    return RETURN_ERR;
	}
	wifi_getApRadioIndex(vap_id[count], &radioIndex);
	if ((radioIndex == wifi_radios.index_2g) && (flag_2g != TRUE)) {
	    flag_2g = TRUE;
	}
	else if ((radioIndex == wifi_radios.index_5g) && (flag_5g != TRUE)) {
	    flag_5g = TRUE;
	}
	else if ((radioIndex == wifi_radios.index_6g) && (flag_6g != TRUE)) {
	    flag_6g = TRUE;
	}
	else
	{
	    wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Error: same radio Vaps are enterd for a single MLO grp \n", __func__,  __LINE__);
	    return RETURN_ERR;
	}
	count++;
    }

    strlcat(mlo_macaddr,mlo_info->mld_mac,sizeof(mlo_macaddr));

    //Updating MLO related parameters in hostapd config file
    ret = qca_createMLD(mlo_info->mld_name, mlo_macaddr);
    if(ret != RETURN_OK)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"MLD creation error\n");
        return RETURN_ERR;
    }

    //Updating MLO related parameters in hostapd config file
    for(i = 0; i < count; i++)
    {
        snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, vap_id[i]);
        _syscmd(cmd, buf, sizeof(buf));

        qca_destroyMLOVap(vap_id[i], buf);
        qca_createMLOVap(vap_id[i], mlo_info->mld_mac, buf);

        snprintf(cmd,sizeof(cmd),"ifconfig %s%d | grep HWaddr | awk '{print $NF}'", AP_PREFIX, vap_id[i]);
        _syscmd(cmd, buf, sizeof(buf));
        buf[strcspn(buf, "\n")] = '\0';

        strlcat(mld_link_macs, buf,sizeof(mld_link_macs));
        strlcat(mld_link_macs, " ", sizeof(mld_link_macs));
        wifi_getApRadioIndex(vap_id[i], &radioIndex);
        snprintf(cmd,sizeof(cmd),"%d ",radioIndex);
        strlcat(mld_link_ids,cmd,sizeof(mld_link_ids));
    }

    mld_link_macs[strlen(mld_link_macs) - 1] = '\0';
    mld_link_ids[strlen(mld_link_ids) - 1] = '\0';
    snprintf(mlo_ssid, sizeof(mlo_ssid), "%s", mlo_info->mlo_ssid);

    for (i = 0; i<count; i++){

        if(!isValidAPIndex(vap_id[i]))
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
            return RETURN_ERR;
        }

	snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF, vap_id[i]);
	qca_mlo_hostapd_config_update(vap_id[i], &mld_link_macs, &mld_link_ids, &mlo_macaddr, &mlo_ssid);
	ret = wifi_getApSecurityModeEnabled(vap_id[i],security_mode);
        if(ret != RETURN_OK)
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApSecurityModeEnabled failed\n");
            return RETURN_ERR;
        }

	if (strncmp(security_mode, "WPA3-Personal", strlen("WPA3-Personal")) == 0 || strncmp(security_mode, "WPA3-Personal-Transition", strlen("WPA3-Personal-Transition")) == 0) {

            params.name = "sae_pwe";
	    params.value = "1";
	    ret = qca_FileParamWrite(conf_file, &params, 1);
	    if (ret == RETURN_ERR)
	    {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Failed to write %s in %s %s:%d\n", params.name, conf_file, __func__, __LINE__);
		return RETURN_ERR;
	    }
	}
    }

    //RAW remove and add the corresponding VAP and updating the mld interface to primary bridge
    for (i = 0; i<count; i++) {
        if(qca_hostapdRaw_Rem_Add(vap_id[i]) == RETURN_ERR) {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error: Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }

        snprintf(cmd,sizeof(cmd),"ifconfig %s%d up",AP_PREFIX,vap_id[i]);
        _syscmd(cmd, buf, sizeof(buf));

        wifi_getApRadioIndex(vap_id[i], &radioIndex);
        if ((radioIndex == wifi_radios.index_6g))
            qca_reload6G();

        snprintf(cmd,sizeof(cmd),"brctl addif brlan0 %s", mlo_info->mld_name);
        _syscmd(cmd, buf, sizeof(buf));
    }

    for(i = 0; i < count; i++)
    {
        //fetching old mld name for bringing up left out VAP
        snprintf(cmd,sizeof(cmd),"syscfg get mlo-%s%d-mld", AP_PREFIX, vap_id[i]);
        ret = _syscmd(cmd, old_mld_name, sizeof(old_mld_name));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
        old_mld_name[strcspn(old_mld_name, "\n")] = '\0';

        //Bringing up remaining VAP(s).
        snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/bonding/slaves", old_mld_name);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
        buf[strcspn(buf, "\n")] = '\0';

        if(strlen(buf) > 0)
        {
            ret = qca_handle_mlo_vaps(old_mld_name, buf);
            if(ret != RETURN_OK)
            {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Returning error\n",__func__, __LINE__);
                return RETURN_ERR;
            }
        }
    }

    //syscfg handling for reboot persist
    wifi_getApRadioIndex(vap_id[count-1], &radioIndex);
    set_mlogrp_name(radioIndex, mlo_info->mld_name);
    set_mlo_vap_id(count, vap_id, mlo_info->mld_name);
    snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s-mac %s", mlo_info->mld_name, mlo_macaddr);
    system(cmd);
    for(i = 0; i < count; i++)
    {
	snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s%d-mld %s", AP_PREFIX, vap_id[i], mlo_info->mld_name);
	system(cmd);
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s%d.ssid %s", AP_PREFIX, vap_id[i], mlo_info->mlo_ssid);
	system(cmd);
    }

    snprintf(cmd,sizeof(cmd),"syscfg commit");
    system(cmd);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

/*Function for checking the MLD related entries. Creates and deleted MLD interface and VAPs based on the input*/
int qca_ProcessMLO(int link, wifi_mlo_info_t *mlo_info, int enable, char* mode)
{
    char mld[10];
    int radioIndex = 0, param_count = 0,ret = 0, apIndex = 0, i = 0;
    char cmd[MAX_CMD_SIZE] = {'\0'};
    char buf[MAX_BUF_SIZE] = {'\0'};
    char mld_link_macs [256] = {'\0'};
    char mld_link_ids [10] = {'\0'};
    char mlo_macaddr[19] = {'\0'};
    char hostapd_file[MAX_BUF_SIZE];
    struct hostapd_params list[10] = {'\0'};
    char *out_token = NULL;
    int count = 0, mld_last_idx = 0;
    char vap_indexes[256] = {'\0'};
    int vap_id[3] = {0};
    unsigned char flag_2g = 0, flag_5g = 0, flag_6g = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    if(enable == MLO_ENABLE)
    {
        if(link == SINGLE_LINK_MLO)
	{
	    snprintf(cmd,sizeof(cmd),"syscfg get mlo-mld-last-idx");
	    _syscmd(cmd, buf, sizeof(buf));
	    buf[strcspn(buf, "\n")] = '\0';
	    mld_last_idx = atoi(buf);

	    apIndex = strtol(mlo_info->vap_id, NULL, 10);
	    ret = qca_process_single_link_mlo(apIndex, mld_last_idx, mode);
	    if(ret != RETURN_OK)
	    {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d MLD creation error\n", __func__, __LINE__);
		return RETURN_ERR;
	    }
	    mld_last_idx++;
	    snprintf(cmd,sizeof(cmd),"syscfg set mlo-mld-last-idx %d", mld_last_idx);
	    system(cmd);
	    snprintf(cmd,sizeof(cmd),"syscfg commit");
	    system(cmd);
	}
	else if(link == MULTI_LINK_MLO)
	{
	    ret = qca_process_multi_link_mlo(mlo_info);
	    if(ret != RETURN_OK)
	    {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d MLD creation error\n", __func__, __LINE__);
		return RETURN_ERR;
	    }
	}
    }
    else
    {
	if(link == SINGLE_LINK_MLO)
	{
	    apIndex = strtol(mlo_info->vap_id, NULL, 10);
	    qca_destroyMLOVap(apIndex, mode);
	    snprintf(cmd,sizeof(cmd),"brctl addif brlan0 %s%d", AP_PREFIX, apIndex);
	    system(cmd);
	    snprintf(cmd,sizeof(cmd),"syscfg commit");
	    system(cmd);
	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

//================== SPRINT-2 APIs =================================

int wifi_getApAclDevices(int apIndex, CHAR *macArray, uint buf_size)
{
    int ret = 0;
    int mac_mode = 0;
    char accept[MAX_BUF_SIZE] = {0};
    char deny[MAX_BUF_SIZE] = {0};
    FILE *file = NULL;
    u_int8_t mac[MACADDRESS_SIZE] = {0};
    int mac_count = 0;
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};

    if (!isValidAPIndex(apIndex)) {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret=wifi_getApMacAddressControlMode(apIndex, &mac_mode);
    if (ret == RETURN_ERR)
    {
	return RETURN_ERR;
    }

    if (mac_mode == 1 || mac_mode == 2)
    {
	snprintf(accept, sizeof(accept), "/nvram/hostapd%d.accept", apIndex);
     	snprintf(cmd, sizeof(cmd), "cat %s | uniq", accept);
        ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
        {
    	    return RETURN_ERR;
        }
    }
    else if (mac_mode == 0)
    {
        snprintf(deny, sizeof(deny), "/nvram/hostapd%d.deny", apIndex);
        snprintf(cmd, sizeof(cmd), "cat %s | uniq", deny);
        ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
    }
    strlcpy(macArray, buf, sizeof(buf));

    return RETURN_OK;
}


//Deprecated
int wifi_getApSecurityModesSupported(int apIndex, CHAR *output)
{
        return RETURN_ERR;
}

//Deprecated
int wifi_getSSIDNameStatus(int apIndex, CHAR *output_string)
{
        return RETURN_ERR;
}

int wifi_getApEnable(int apIndex, BOOL *output_bool)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int value = 0;

    if(!output_bool)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        return RETURN_ERR;
    }
    /*
    snprintf(cmd, sizeof(cmd), "ifconfig %s%d | grep RUNNING | tr -s ' ' | cut "
             "-d ' ' -f4", AP_PREFIX, apIndex);
    */
    snprintf(cmd, sizeof(cmd), "ip link show up | grep -i \"state up\" | grep -c %s%d:", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    *output_bool = 0;
    value = atoi(buf);
    if(value > 0)
    {
	    *output_bool = 1;
    }

    return RETURN_OK;
}

int wifi_getApRadioIndex(int apIndex, int *output_int)
{
    if(!output_int)
    {
        return RETURN_ERR;
    }
#ifndef _PLATFORM_IPQ807x
    if((apIndex >=PRI_6G && apIndex <= MAX_6G_VAP_IDX) || (apIndex >= MIN_6G_ADD_VAP_IDX && apIndex <= MAX_6G_ADD_VAP_IDX)
                    || (apIndex == MAX_ADDITIONAL_VAP_IDX))
    {
        *output_int = wifi_radios.index_6g;
    }

    else if(apIndex % 2)
#else
    if (apIndex % 2)
#endif
    {
        *output_int = wifi_radios.index_5g;
    }
    else
    {
        *output_int = wifi_radios.index_2g;
    }

    return RETURN_OK;
}

int wifi_getApRDKRadioindex(int apIndex, int *output_int)
{
    if(!output_int)
    {
        return RETURN_ERR;
    }
#ifndef _PLATFORM_IPQ807x
    if((apIndex >=PRI_6G && apIndex <= MAX_6G_VAP_IDX) || (apIndex >= MIN_6G_ADD_VAP_IDX && apIndex <= MAX_6G_ADD_VAP_IDX)
                    || (apIndex == MAX_ADDITIONAL_VAP_IDX))
    {
        *output_int = RDK_6G_RADIO;
    }
    else if(apIndex % 2)
#else
    if (apIndex % 2)
#endif
    {
        *output_int = RDK_5G_RADIO;
    }
    else
    {
        *output_int = RDK_2G_RADIO;
    }

    return RETURN_OK;
}

/* Output string is either Not configured or Configured, max 32 characters */
int wifi_getApWpsConfigurationState(int apIndex, CHAR *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "wps_state", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(output_string, 64, "Not configured");
    if(strlen(buf) > 0)
    {
        snprintf(output_string, 64, "Configured");
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

/* This API is not Supported by qti WiFi Driver */
int wifi_getRadioCarrierSenseThresholdInUse(int radioIndex, int *output)
{
    return RETURN_ERR;
}

int wifi_getRadioIfName(int radioIndex, CHAR *output_string)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(output_string, 64, "%s%d", RADIO_PREFIX, radioIndex);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioStatus(int radioIndex, BOOL *output_bool)
{
    if(!output_bool)
    {
        return RETURN_ERR;
    }

    return wifi_getRadioEnable(radioIndex, output_bool);
}

int wifi_getSSIDRadioIndex(int ssidIndex, int *radioIndex)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       ssidIndex);

    if(!radioIndex)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(ssidIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid SSID Index value \n",__func__);
        return RETURN_ERR;
    }

#ifndef _PLATFORM_IPQ807x
    if((ssidIndex >=PRI_6G && ssidIndex <= MAX_6G_VAP_IDX) || (ssidIndex >= MIN_6G_ADD_VAP_IDX && ssidIndex <= MAX_6G_ADD_VAP_IDX) || (ssidIndex == MAX_ADDITIONAL_VAP_IDX))
    {
        *radioIndex = QCA_6G_RADIO;
    }
    else if(ssidIndex % 2)
#else
    if(ssidIndex % 2)
#endif
    {
        *radioIndex = QCA_5G_RADIO;
    }
    else
    {
        *radioIndex = QCA_2G_RADIO;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int File_Reading(CHAR *file, char *Value)
{
    FILE *fp = NULL;
    char buf[MAX_CMD_SIZE] = {0}, copy_buf[MAX_CMD_SIZE] ={0};
    int count = 0;
    fp = popen(file,"r");

    if(fp == NULL)
    {
        return RETURN_ERR;
    }

    if(fgets(buf,sizeof(buf) -1,fp) != NULL)
    {
        for(count=0;buf[count]!='\n';count++)
        {
            copy_buf[count]=buf[count];
        }
        copy_buf[count]='\0';
    }
    strlcpy(Value,copy_buf, sizeof(Value));
    pclose(fp);
    return RETURN_OK;
}

int wifi_getApSecurityModeEnabled(int apIndex, char *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    char securityType[32];
    char authMode[32];

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApBeaconType(apIndex, securityType);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = wifi_getApBasicAuthenticationMode(apIndex, authMode);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (strncmp(securityType,"None", strlen("None")) == 0)
    {
        strlcpy(output,"None", strlen("None")+1);
    }
    else if (strncmp(securityType,"WPAand11i", strlen("WPAand11i")) == 0)
    {
        if(strncmp(authMode,"EAPAuthentication", strlen("EAPAuthentication")) == 0)
        {
            snprintf(output, 128, "WPA-WPA2-Enterprise");
        }
        else
        {
            snprintf(output, 128, "WPA-WPA2-Personal");
        }
    }
    else if (strncmp(securityType,"WPA", strlen("WPA")) == 0)
    {
        if(strncmp(authMode,"EAPAuthentication", strlen("EAPAuthentication")) == 0)
        {
            snprintf(output, 128, "WPA-Enterprise");
        }
        else
        {
            snprintf(output, 128, "WPA-Personal");
        }
    }
    else if (strncmp(securityType,"11i", strlen("11i")) == 0)
    {
        if(strncmp(authMode,"EAPAuthentication", strlen("EAPAuthentication")) == 0)
        {
            snprintf(output, 128, "WPA2-Enterprise");
        }
	else if(strncmp(authMode,"SAEAuthentication", strlen("SAEAuthentication")) == 0)
        {
            snprintf(output, 128, "WPA3-Personal");
        }
	else if(strncmp(authMode, "SAETAuthentication", strlen("SAETAuthentication")) == 0)
	{
            snprintf(output, 128, "WPA3-Personal-Transition");
	}
        else
        {
           snprintf(output, 128, "WPA2-Personal");
        }
    }
    else
    {
        strlcpy(output,"None", strlen("None"));
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d return value: %s\n",__func__, __LINE__, output);
    return RETURN_OK;
}

void qca_setHostapdRadioChannel(int radioIndex, ULONG channel)
{
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d, Channel:%lu",__func__, __LINE__,
			radioIndex,channel);
	struct hostapd_params params;
	int apIndex = 0, ret = 0;
	char channel_no[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	if (channel == 0)
	{
		strlcpy(channel_no, "auto", strlen("auto"));
	}

	snprintf(channel_no, sizeof(channel_no), "%lu", channel);
	params.name = "channel";
	params.value = channel_no;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Channel: %s for %s%d ", channel_no, AP_PREFIX, apIndex);
	if (radioIndex == wifi_radios.index_2g)
	{
		for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
					, __FUNCTION__, AP_PREFIX, RADIO_VAPS_2G[apIndex]);

			snprintf(conf_file, sizeof(conf_file), "%s%d.conf",
					HOSTAPD_AP_CONF, RADIO_VAPS_2G[apIndex]);
			if (access(conf_file, F_OK) != -1 )
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file exits!!\n", __func__,
						conf_file);
				wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d before Write"
						, __FUNCTION__, AP_PREFIX, RADIO_VAPS_2G[apIndex]);
				ret = qca_FileParamWrite(conf_file, &params, 1);
				if (ret == RETURN_ERR)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Interface %s%d Write failed"
							, __FUNCTION__, AP_PREFIX, RADIO_VAPS_2G[apIndex]);
					return RETURN_ERR;
				}
			}

		}
	}
	else if (radioIndex == wifi_radios.index_5g)
	{
		for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
					, __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
			snprintf(conf_file, sizeof(conf_file), "%s%d.conf",
					HOSTAPD_AP_CONF, RADIO_VAPS_5G[apIndex]);
			if (access(conf_file, F_OK) != -1 )
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file exits!!\n", __func__,
						conf_file);
				wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d before Write"
						, __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
				ret = qca_FileParamWrite(conf_file, &params, 1);
				if(ret == RETURN_ERR)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Interface %s%d Write Failed"
							, __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
					return RETURN_ERR;
				}

			}
		}
	}
	else if (radioIndex == wifi_radios.index_6g)
	{
		for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
					, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
			snprintf(conf_file, sizeof(conf_file), "%s%d.conf",
					HOSTAPD_AP_CONF, RADIO_VAPS_6G[apIndex]);
			if( access(conf_file, F_OK) != -1 )
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file exits!!\n", __func__,
						conf_file);
				wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d before write"
						, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
				ret = qca_FileParamWrite(conf_file, &params, 1);
				if(ret == RETURN_ERR)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Interface %s%d Write failed"
							, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
					return RETURN_ERR;
				}

			}
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",
			__func__, __LINE__);
	return RETURN_OK;
}

INT qca_update_hapd_params(int apIndex, int radioIndex, char *channel_mode )
{
        int band = radioIndex;
        int shortgi = 0;
        FILE * fphtcap = NULL;
        int htcap_size = 0; char htcap[MAX_BUF_SIZE] = {0};
        char htcap_file[MAX_BUF_SIZE];
        char shortgi_buffer[MAX_BUF_SIZE] = {0};
        char htcap_buffer[MAX_BUF_SIZE];
        int ch, ret = 0;
        int idx = 0; char buf [MAX_BUF_SIZE] = {0};
        int mode = 0; char cmd [MAX_BUF_SIZE] = {0}; char channel [10] = {0};
        struct hostapd_params params[10] = {0}; char index[10] = {0};
        char conf_file[MAX_CONF_SIZE] = {0};
        char ht[MAX_BUF_SIZE] = {0};
        char htmode [MAX_BUF_SIZE] = {0};
        char *search = NULL;
        int count = 0;
	char output[10] = {0};

        snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);
        ret = qca_FileParamRead(conf_file,"channel",channel,sizeof(channel));
        if ((ret != 0) && (strlen(channel) == 0))
        {
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }

        int chan = atoi(channel);

        if ( !strncmp(channel,"0", sizeof(channel) ))
                 chan = 0;
        else
            {
               if (!atoi(channel))
                   {
		       wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
                       return RETURN_ERR;
                   }
            }

        ret = snprintf(htcap_file, sizeof(htcap_file), "/sys/class/net/%s%d/cfg80211_htcaps", AP_PREFIX, apIndex); 
        if ((ret < 0) || (ret >= (int)sizeof(htcap_file))) {
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }

        fphtcap = fopen(htcap_file, "r");
        if(fphtcap == NULL)
        {
	     wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Error to read htcap file Exiting %s:%d\n",__func__, __LINE__);
             return RETURN_ERR;
        }

        for (htcap_size = 0; (((ch = fgetc(fphtcap)) != EOF) && (ch != '\n') && (htcap_size < HTCAP_FILE_SIZE)); htcap_size++) {
            htcap_buffer[htcap_size] = ch;
        }
        htcap_buffer[htcap_size] = '\0';
        fclose(fphtcap);

        strlcpy(ht,htcap_buffer,sizeof(ht));
        strlcpy(htcap_buffer,"[HT20]", sizeof("[HT20]"));
        strlcpy(shortgi_buffer,"[SHORT-GI-20]", sizeof("[SHORT-GI-20]"));

         snprintf(cmd, sizeof(cmd),"%s%d",AP_PREFIX, apIndex);
         if ((ret=send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_SHORT_GI, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&shortgi,sizeof(shortgi))) < 0){
		    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
                    return RETURN_ERR;
          }

        channel_mode[strcspn(channel_mode, "\n")] = '\0';
        for (int i = 0; i < QCA_HAL_IEEE80211_PHYMODE_INVALID; i++) {
            if (strncmp(phymode_strings[i], channel_mode,
                        strlen(channel_mode) + 1) == 0) {
                mode = i;
                break;
            }
        }

        snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);

        switch (mode) {

            case QCA_HAL_IEEE80211_PHYMODE_AUTO:
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11B:
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11G:
            case QCA_HAL_IEEE80211_PHYMODE_FH:
            case QCA_HAL_IEEE80211_PHYMODE_TURBO_G:
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11A:
            case QCA_HAL_IEEE80211_PHYMODE_TURBO_A:
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11NG_HT20:
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT20]");
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"), "[SHORT-GI-20]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40:
	    case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS:
	    case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS:
                if ((chan == 1) || (chan == 2)|| (chan == 3)|| (chan == 4) ||
                        (chan == 5) || (chan == 6)|| (chan == 7)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                } else if ((chan == 8) || (chan == 9)|| (chan == 10)|| (chan == 11) ||
                        (chan == 12) || (chan == 13)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;

#if 0 
	    //handled in 11NGHT40 for different channels

            case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS:
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s %s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS:
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s %s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
#endif
            case QCA_HAL_IEEE80211_PHYMODE_11NA_HT20:
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT20]");
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"), "[SHORT-GI-20]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-20]") - 1;
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40:

                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT20]");
                if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                        (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                        (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                            (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                            (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161)) {
                 snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;

            case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40PLUS:
                if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                            (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                            (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161)) {
		snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode 11NAHT40MINUS ", AP_PREFIX, apIndex);
         	_syscmd(cmd, buf, sizeof(buf));
		snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
		strlcpy(g_5g_default_mode, "11NAHT40MINUS", sizeof(g_5g_default_mode));
                } else {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
		}
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s %s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40MINUS:

	       if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                        (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                        (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157)) {
                snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode 11NAHT40PLUS", AP_PREFIX, apIndex);
                _syscmd(cmd, buf, sizeof(buf));
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
		strlcpy(g_5g_default_mode, "11NAHT40PLUS", sizeof(g_5g_default_mode));
	       } else {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
	       }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s %s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20:

                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"), "[SHORT-GI-20]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-20]") - 1;
                }
                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "vht_oper_chwidth";
                params[count].value = "0";
                count++;
                params[count].name = "vht_oper_centr_freq_seg0_idx";
                snprintf(channel,sizeof(channel), "%d", chan);
                params[count].value = channel;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40PLUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40MINUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40:

                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "vht_oper_chwidth";
                params[count].value = "0";
                count++;

                if ((chan == 36) || (chan == 40)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "38";
                    count++;
                } else if ((chan == 44) || (chan == 48)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "46";
                    count++;
                } else if ((chan == 52) || (chan == 56)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "54";
                    count++;
                } else if ((chan == 60) || (chan == 64)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "62";
                    count++;
                } else if ((chan == 100) || (chan == 104)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "102";
                    count++;
                } else if ((chan == 108) || (chan == 112)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "110";
                    count++;
                } else if ((chan == 116) || (chan == 120)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "118";
                    count++;
                } else if ((chan == 124) || (chan == 128)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "126";
                    count++;
                } else if ((chan == 132) || (chan == 136)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "134";
                    count++;
                } else if ((chan == 140) || (chan == 144)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "142";
                    count++;
                } else if ((chan == 149) || (chan == 153)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "151";
                    count++;
                } else if ((chan == 157) || (chan == 161)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "159";
                    count++;
                }
                  else if ((chan == 165) || (chan == 169)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "167";
                    count++;
                }
                  else if ((chan == 173) || (chan == 177)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "175";
                    count++;
                }
                else {
                    printf("invalid channel\n");
                }
                if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                        (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                        (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                            (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                            (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }

                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80:

                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "vht_oper_chwidth";
                params[count].value = "1";
                count++;
                if ((chan == 36) || (chan == 40)|| (chan == 44) || (chan == 48)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "42";
                    count++;
                } else if ((chan == 52) || (chan == 56) || (chan == 60)|| (chan == 64)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "58";
                    count++;
                } else if ((chan == 100) || (chan == 104) || (chan == 108)|| (chan == 112)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "106";
                    count++;
                } else if ((chan == 116) || (chan == 120) || (chan == 124)|| (chan == 128)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "122";
                    count++;
                } else if ((chan == 132) || (chan == 136) || (chan == 140)|| (chan == 144)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "138";
                    count++;
                } else if ((chan == 149) || (chan == 153) || (chan == 157)|| (chan == 161)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "155";
                    count++;
                } else if ((chan == 165) || (chan == 169) || (chan == 173)|| (chan == 177)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "171";
                    count++;
                } else {
                    printf("invalid channel\n");
                }
                if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                        (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                        (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157) ||
                        (chan == 165) || (chan == 173)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                            (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                            (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161) ||
                            (chan == 169) || (chan == 177)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                }
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80:
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT160:

                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "vht_oper_chwidth";
                params[count].value = "2";
                count++;
                if ((chan == 36) || (chan == 40) || (chan == 44)|| (chan == 48) ||
                        (chan == 52) || (chan == 56)|| (chan == 60)|| (chan == 64)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "50";
                    count++;
                } else if ((chan == 100) || (chan == 104) || (chan == 108)|| (chan == 112) ||
                        (chan == 116) || (chan == 120) || (chan == 124)|| (chan == 128)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "114";
                    count++;
                } else if ((chan == 149) || (chan == 153) || (chan == 157)|| (chan == 161) ||
                        (chan == 165) || (chan == 169) || (chan == 173)|| (chan == 177)) {
                    params[count].name = "vht_oper_centr_freq_seg0_idx";
                    params[count].value = "163";
                    count++;
                } else {
                    printf("invalid channel\n");
                }
                if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                        (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                        (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157) ||
                        (chan == 165) || (chan == 173)) {
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                            (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                            (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161) ||
                            (chan == 169) || (chan == 177))	{
                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE20:

                snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT20]");
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"), "[SHORT-GI-20]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211ax";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40PLUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40MINUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40:

                if ((chan == 1) || (chan == 2) || (chan == 3) || (chan == 4) ||
                    (chan == 5) || (chan == 6) || (chan == 7)) {
                    snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                    htcap_size = htcap_size + sizeof("[HT40+]") - 1;
                } else if ((chan == 8) || (chan == 9) || (chan == 10) || (chan == 11) ||
                           (chan == 12) || (chan == 13)) {
                    snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                    htcap_size = htcap_size + sizeof("[HT40-]") - 1;
                } else {
                    printf("invalid channel\n");
                }
                if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                }
                params[count].name = "ieee80211n";
                params[count].value = "1";
                count++;
                params[count].name = "ieee80211ax";
                params[count].value = "1";
                count++;
                params[count].name = "ht_capab";
                snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                params[count].value = htcap;
                count++;
                params[count].name = "ieee80211ac";
                params[count].value = "1";
                count++;
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20:
                 if (shortgi) {
                      snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"), "[SHORT-GI-20]");
                  }
                  params[count].name = "ieee80211ac";
                  params[count].value = "1";
                  count++;
                  params[count].name = "ht_capab";
                  snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                  params[count].value = htcap;
                  count++;
                  params[count].name = "ieee80211n";
                  params[count].value = "1";
                  count++;
                  params[count].name = "ieee80211ax";
                  params[count].value = "1";
                  count++;
                  params[count].name = "he_oper_chwidth";
                  params[count].value = "0";
                  count++;
                  params[count].name = "he_oper_centr_freq_seg0_idx";
                  snprintf(channel,sizeof(channel), "%d", chan);
                  params[count].value = channel;
                  count++;

                  if (band == QCA_6G_RADIO) {
                    if (chan == 2){
                        params[count].name = "op_class";
                        params[count].value = "136";
			count++;
                  } else{
                        params[count].name = "op_class";
                        params[count].value = "131";
			count++;
                  }
                }
                break;

            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS:
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40:

                    params[count].name = "ieee80211ac";
                    params[count].value = "1";
                    count++;
                    params[count].name = "ieee80211n";
                    params[count].value = "1";
                    count++;
                    params[count].name = "ieee80211ax";
                    params[count].value = "1";
                    count++;
                    params[count].name = "he_oper_chwidth";
                    params[count].value = "0";
                    count++;
                    if (band != QCA_6G_RADIO) {
                       if (!(idx = (chan / 4) % 2)){
                           params[count].name = "he_oper_centr_freq_seg0_idx";
                           snprintf(channel,sizeof(channel), "%d", chan - 2);
                           params[count].value = channel;
                           count++;
                       }
                       else if (idx == 1){
                           params[count].name = "he_oper_centr_freq_seg0_idx";
                           snprintf(channel,sizeof(channel), "%d", chan + 2);
                           params[count].value = channel;
                           count++;
                      }
                      else
                          printf("invalid channel\n");

                       if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                           (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                           (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157) ||
                           (chan == 165) || (chan == 173)) {
                           snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                      } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                              (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                              (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161) ||
                              (chan == 169) || (chan == 177)){
                          snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                      } else {
                          printf("invalid channel\n");
                      }

                      if (shortgi) {
                          snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                       }
                       params[count].name = "ht_capab";
                       snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                       params[count].value = htcap;
                       count++;
                    } else
                       {
                          params[count].name = "op_class";
                          params[count].value = "132";
                          count++;
                          if (!(idx = (chan / 4) % 2)){
                            params[count].name = "he_oper_centr_freq_seg0_idx";
                            snprintf(channel,sizeof(channel), "%d", chan + 2);
                            params[count].value = channel;
                            count++;
                          }
                          else{
                            params[count].name = "he_oper_centr_freq_seg0_idx";
                            snprintf(channel,sizeof(channel), "%d", chan - 2);
                            params[count].value = channel;
                            count++;
                          }
#if 0
			  //handled due to error in channel change
                          if (chan < idx)
                               snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                          else
                               snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");

                          params[count].name = "ht_capab";
                          snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                          params[count].value = htcap;
                          count++;
#endif
                       }
                break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80:

                     params[count].name = "ieee80211ac";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211n";
                     params[count].value = "1";
                     count++;
                     params[count].name = "he_oper_chwidth";
                     params[count].value = "1";
                     count++;
		     params[count].name = "ieee80211ax";
		     params[count].value = "1";
		     count++;

                     if (band != QCA_6G_RADIO) {
                        idx = (chan / 4) % 4;
                        if (!idx) {
                             snprintf(channel,sizeof(channel), "%d", chan - 6);
			}else if (idx == 1) {
                             snprintf(channel,sizeof(channel), "%d", chan + 6);
			}else if (idx == 2) {
                             snprintf(channel,sizeof(channel), "%d", chan + 2);
		        }else if (idx == 3) {
                             snprintf(channel,sizeof(channel), "%d", chan - 2);
	                }else {
                             printf("invalid channel\n");
			}

                        params[count].name = "he_oper_centr_freq_seg0_idx";
                        params[count].value = channel;
                        count++;

                        if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                             (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                             (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157) ||
                             (chan == 165) || (chan == 173)) {
                              snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                        }else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                             (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                             (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161) ||
                             (chan == 165) || (chan == 173)) {
                              snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                        }
                        else {
                              printf("invalid channel\n");
                           }
                        if (shortgi) {
                             snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                        }
                            params[count].name = "ht_capab";
                            snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                            params[count].value = htcap;
                            count++;
                     }
                     else
                     {
                        idx = (chan / 4) % 4;
                        if (idx == 0)
                            idx = chan + 6;
                        else if (idx == 1)
                            idx = chan + 2;
                        else if (idx == 2)
                            idx = chan - 2;
                        else if (idx == 3)
                            idx = chan - 6;
                        snprintf(channel,sizeof(channel), "%d", idx);
                        params[count].name = "he_oper_centr_freq_seg0_idx";
                        params[count].value = channel;
                        count++;
                        params[count].name = "op_class";
                        params[count].value = "133";
                        count++;
                     }
                 break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE160:

                     params[count].name = "ieee80211ac";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211n";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211ax";
                     params[count].value = "1";
                     count++;
                     params[count].name = "he_oper_chwidth";
                     params[count].value = "2";
		     count++;
                     if (band != QCA_6G_RADIO) {
                        if ((chan == 132) || (chan == 136) || (chan == 144)) {
                               params[count].name = "he_oper_chwidth";
                               params[count].value = "1";
			       count++;
                        } 
                        params[count].name = "he_oper_centr_freq_seg0_idx";
                     if ((chan == 36) || (chan == 40) || (chan == 44)|| (chan == 48) ||
                         (chan == 52) || (chan == 56)|| (chan == 60)|| (chan == 64)) {
                         params[count].value = "50";
                         count++;
                     } else if ((chan == 100) || (chan == 104) || (chan == 108)|| (chan == 112) ||
                         (chan == 116) || (chan == 120) || (chan == 124)|| (chan == 128)) {
                         params[count].value = "114";
                         count++;
                     }
                      else if ((chan == 149) || (chan == 153) || (chan == 157) || (chan == 161)||
                        (chan == 165) || (chan == 169) || (chan == 173) || (chan == 177)) {
                        params[count].value = "163";
                         count++;
                     }
                       else if ((chan == 132) || (chan == 136) || (chan == 144)) {
                             idx = (chan / 4) % 4;
                             if (!idx)
                                 snprintf(channel,sizeof(channel), "%d", chan - 6);
                             else if (idx == 1)
                                 snprintf(channel,sizeof(channel), "%d", chan + 6);
                             else if (idx == 2)
                                 snprintf(channel,sizeof(channel), "%d", chan + 2);
                             else if (idx == 3)
                                 snprintf(channel,sizeof(channel), "%d", chan - 2);
                             params[count].value = channel;
                             count++;
                     }
                     else {
                         printf("invalid channel\n");
                     }
                     if ((chan == 36) || (chan == 44) || (chan == 52) || (chan == 60) ||
                         (chan == 100) || (chan == 108) || (chan == 116) || (chan == 124) ||
                         (chan == 132) || (chan == 140) || (chan == 149) || (chan == 157) ||
                         (chan == 165) || (chan == 173)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+]");
                     } else if ((chan == 40) || (chan == 48) || (chan == 56) || (chan == 64) ||
                             (chan == 104) || (chan == 112) || (chan == 120) || (chan == 128) ||
                             (chan == 136) || (chan == 144) || (chan == 153) || (chan == 161) ||
                             (chan == 169) || (chan == 177)) 	{
                         snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40-]");
                     } else {
                         printf("invalid channel\n");
                     }
                     if (shortgi) {
                         snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                         htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                     }
                        params[count].name = "ht_capab";
                        snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                        params[count].value = htcap;
                        count++;
                   } else{
                         if ((chan == 1) || (chan == 5) || (chan == 9) || (chan == 13)||
                             (chan == 17) || (chan == 21) || (chan == 25)|| (chan == 29))
                             idx = 15;
                         else if ((chan == 33) || (chan == 37) || (chan == 41)|
                                  (chan == 45) || (chan == 49) || (chan == 53)||
                                  (chan == 57) || (chan == 61))
                             idx = 47;
                         else if ((chan == 65) || (chan == 69) || (chan == 73)|
                                  (chan == 77) || (chan == 81) || (chan == 85)||
                                  (chan == 89) || (chan == 93))
                             idx = 79;
                         else if ((chan == 97) || (chan == 101) || (chan == 105)|
                                  (chan == 109) || (chan == 113) || (chan == 117)||
                                  (chan == 121) || (chan == 125))
                             idx = 111;
                         else if ((chan == 129) || (chan == 133) || (chan == 137)|
                                  (chan == 141) || (chan == 145) || (chan == 149)||
                                  (chan == 153) || (chan == 157))
                             idx = 143;
                         else if ((chan == 161) || (chan == 165) || (chan == 169)|
                                  (chan == 173) || (chan == 177) || (chan == 181)||
                                  (chan == 185) || (chan == 189))
                             idx = 175;
                         else if ((chan == 193) || (chan == 197) || (chan == 201)|
                                  (chan == 205) || (chan == 209) || (chan == 213)||
                                  (chan == 217) || (chan == 221))
                             idx = 207;
                         params[count].name = "he_oper_centr_freq_seg0_idx";
                         snprintf(channel,sizeof(channel), "%d", idx);
                         params[count].value = channel;
                         count++;

                         params[count].name = "op_class";
                         params[count].value = "134";
                         count++;
                   }
                 break;
            case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80:

                 if (band != QCA_6G_RADIO) {
                     params[count].name = "ieee80211n";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211ac";
                     params[count].value = "1";
                     count++;
                 } else{
                     params[count].name = "op_class";
                     params[count].value = "132";
                     count++;
                 }
                 break;

            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT20:

                     params[count].name = "ieee80211ac";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211n";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211ax";
                     params[count].value = "1";
                     count++;
                     params[count].name = "ieee80211be";
                     params[count].value = "1";
                     count++;


                     if (shortgi) {
                        snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"),"[SHORT-GI-20]");
                     }

                     params[count].name = "eht_oper_centr_freq_seg0_idx";
                     snprintf(channel,sizeof(channel), "%d", chan);
                     params[count].value = channel;
                     count++;
                     params[count].name = "eht_oper_chwidth";
                     params[count].value = "0";
                     count++;

		     snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT20]");
                     params[count].name = "ht_capab";
                     snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                     params[count].value = htcap;
                     count++;

                     if (band == QCA_6G_RADIO) {
                        if (chan == 2) {
                           params[count].name = "op_class";
                           params[count].value = "136";
                           count++;
                        }
		        else {
			   params[count].name = "op_class";
			   params[count].value = "131";
			   count++;
		        }
                     }

                 break;

            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40:
            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40PLUS:
            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40MINUS:

                 params[count].name = "ieee80211ac";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211n";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ax";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211be";
                 params[count].value = "1";
                 count++;
                 if (band != QCA_6G_RADIO) {
                     if ((chan == 36) || (chan == 44) || (chan == 52) ||
                         (chan == 60) || (chan == 100) || (chan == 108) ||
                         (chan == 116) || (chan == 124) || (chan == 132) ||
                         (chan == 140) || (chan == 149) || (chan == 157) ||
                         (chan == 165) || (chan == 173)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                     } else if ((chan == 40) || (chan == 48) || (chan == 56) ||
                                (chan == 64) || (chan == 104) || (chan == 112) ||
                                (chan == 120) || (chan == 128) || (chan == 136) ||
                                (chan == 144) || (chan == 153) || (chan == 161) ||
                                (chan == 169) || (chan == 177)) {
                        snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                    } else if (chan == 0) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer), "[HT40+][HT40-]");
                    }

                    if (shortgi) {
                        snprintf(shortgi_buffer,sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    }

                    if ((chan / 4) % 2)
                        idx = chan + 2;
                    else
                        idx = chan - 2;

                    params[count].name = "ht_capab";
                    snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                    params[count].value = htcap;
                    count++;

                  } else {
                     params[count].name = "op_class";
                     params[count].value = "132";
                     count++;

                     if ((chan / 4) % 2)
                         idx = chan - 2;
                     else
                         idx = chan + 2;
                     if (chan < idx) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                     } else {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                     }
                     params[count].name = "ht_capab";
                     snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                     params[count].value = htcap;
                     count++;
                 }
                 params[count].name = "eht_oper_chwidth";
                 params[count].value = "0";
                 count++;
                 params[count].name = "eht_oper_centr_freq_seg0_idx";
                 snprintf(index,sizeof(index), "%d", idx);
                 params[count].value = index;
                 count++;
                 ret = qca_FileParamRead(conf_file,"punct_bitmap",output,sizeof(output));
                 if ((strlen(output) == 0)||(g_puncture_bitmap_flag == 1))
		 {
			 params[count].name = "punct_bitmap";
			 params[count].value = "0xffff";
			 count++;
		 }
                 break;
            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT80:

                 params[count].name = "ieee80211ac";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211n";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ax";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211be";
                 params[count].value = "1";
                 count++;
                 idx = (chan / 4) % 4;
                 if (band != QCA_6G_RADIO) {
                     if ((chan == 36) || (chan == 44) || (chan == 52) ||
                         (chan == 60) || (chan == 100) || (chan == 108) ||
                         (chan == 116) || (chan == 124) || (chan == 132) ||
                         (chan == 140) || (chan == 149) || (chan == 157) ||
                         (chan == 165) || (chan == 173)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                     } else if ((chan == 40) || (chan == 48) || (chan == 56) ||
                                (chan == 64) || (chan == 104) || (chan == 112) ||
                                (chan == 120) || (chan == 128) || (chan == 136) ||
                                (chan == 144) || (chan == 153) || (chan == 161) ||
                                (chan == 169) || (chan == 177)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                    }

                    if (shortgi) {
                        snprintf(shortgi_buffer,sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                    }

                    if (idx == 1)
                        idx = chan + 6;
                    else if (idx == 2)
                        idx = chan + 2;
                    else if (idx == 3)
                        idx = chan - 2;
                    else if (idx == 0)
                        idx = chan - 6;
                    params[count].name = "ht_capab";
                    snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                    params[count].value = htcap;
                    count++;

                 } else {
                     params[count].name = "op_class";
                     params[count].value = "133";
                     count++;
                     if (idx == 0)
                         idx = chan + 6;
                     else if (idx == 1)
                         idx = chan + 2;
                     else if (idx == 2)
                         idx = chan - 2;
                     else if (idx == 3)
                         idx = chan - 6;
                 }
                 params[count].name = "eht_oper_chwidth";
                 params[count].value = "1";
                 count++;
                 params[count].name = "eht_oper_centr_freq_seg0_idx";
                 snprintf(index,sizeof(index),"%d", idx);
                 params[count].value = index;
                 count++;
		 ret = qca_FileParamRead(conf_file,"punct_bitmap",output,sizeof(output));
                 if ((strlen(output) == 0)||(g_puncture_bitmap_flag == 1))
		 {
			 params[count].name = "punct_bitmap";
			 params[count].value = "0xffff";
			 count++;
		 }
                 break;
            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT160:
                 params[count].name = "ieee80211ac";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211n";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ax";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211be";
                 params[count].value = "1";
                 count++;
                 if (band != QCA_6G_RADIO) {
                     if ((chan == 36) || (chan == 44) || (chan == 52) ||
                         (chan == 60) || (chan == 100) || (chan == 108) ||
                         (chan == 116) || (chan == 124) || (chan == 132) ||
                         (chan == 140) || (chan == 149) || (chan == 157) ||
                         (chan == 165) || (chan == 173)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                     } else if ((chan == 40) || (chan == 48) || (chan == 56) ||
                                (chan == 64) || (chan == 104) || (chan == 112) ||
                                (chan == 120) || (chan == 128) || (chan == 136) ||
                                (chan == 144) || (chan == 153) || (chan == 161) ||
                                (chan == 169) || (chan == 177)) {
                         snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                    }

                    if (shortgi) {
                        snprintf(shortgi_buffer,sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                        htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                    }

                    if ((chan == 36) || (chan == 40) || (chan == 44) ||
                        (chan == 48) || (chan == 52) || (chan == 56) ||
                        (chan == 60) || (chan == 64))
                        idx = 50;
                    else if ((chan == 100) || (chan == 104) || (chan == 108) ||
                             (chan == 112) || (chan == 116) || (chan == 120) ||
                             (chan == 124) || (chan == 128))
                        idx = 114;
                    else if ((chan == 149) || (chan == 153) || (chan == 157) ||
                             (chan == 161) || (chan == 165) || (chan == 169) ||
                             (chan == 173) || (chan == 177))
                        idx = 163;

                    params[count].name = "eht_oper_chwidth";
                    params[count].value = "2";

                    if ((chan == 132) || (chan == 136) || (chan == 140) ||
                        (chan == 144)) {
                        idx = (chan / 4) % 4;
                        if (idx == 0)
                            idx = chan - 6;
                        else if (idx == 1)
                            idx = chan + 6;
                        else if (idx == 2)
                            idx = chan + 2;
                        else if (idx == 3)
                            idx = chan - 2;
                        params[count].name = "eht_oper_chwidth";
                        params[count].value = "1";
                    }
		        count++;
			params[count].name = "ht_capab";
                        snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                        params[count].value = htcap;
                        count++;

                 } else {
                      params[count].name = "op_class";
                      params[count].value = "134";
                      count++;

                      if ((chan == 1) || (chan == 5) || (chan == 9) ||
                          (chan == 13) || (chan == 17) || (chan == 21) ||
                          (chan == 25) || (chan == 29))
                          idx = 15;
                      else if ((chan == 33) || (chan == 37) || (chan == 41) ||
                               (chan == 45) || (chan == 49) || (chan == 53) ||
                               (chan == 57) || (chan == 61))
                          idx = 47;
                      else if ((chan == 65) || (chan == 69) || (chan == 73) ||
                               (chan == 77) || (chan == 81) || (chan == 85) ||
                               (chan == 89) || (chan == 93))
                          idx = 79;
                      else if ((chan == 97) || (chan == 101) || (chan == 105) ||
                               (chan == 109) || (chan == 113) || (chan == 117) ||
                               (chan == 121) || (chan == 125))
                          idx = 111;
                      else if ((chan == 129) || (chan == 133) || (chan == 137) ||
                               (chan == 141) || (chan == 145) || (chan == 149) ||
                               (chan == 153) || (chan == 157))
                          idx = 143;
                      else if ((chan == 161) || (chan == 165) || (chan == 169) ||
                               (chan == 173) || (chan == 177) || (chan == 181) ||
                               (chan == 185) || (chan == 189))
                          idx = 175;
                      else if ((chan == 193) || (chan == 197) || (chan == 201) ||
                               (chan == 205) || (chan == 209) || (chan == 213) ||
                               (chan == 217) || (chan == 221))
                          idx = 207;
                  params[count].name = "eht_oper_chwidth";
                  params[count].value = "2";
                  count++;
                 }
                 params[count].name = "eht_oper_centr_freq_seg0_idx";
                 snprintf(index,sizeof(index),"%d",idx);
                 params[count].value = index;
                 count++;
		 ret = qca_FileParamRead(conf_file,"punct_bitmap",output,sizeof(output));
                 if ((strlen(output) == 0)||(g_puncture_bitmap_flag == 1))
		 {

			 params[count].name = "punct_bitmap";
			 params[count].value = "0xffff";
			 count++;
		 }
                 break;
            case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320:
		 params[count].name = "ieee80211ac";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211n";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ax";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211be";
                 params[count].value = "1";
                 count++;
                 if (band != QCA_6G_RADIO) {
                    if ((chan == 36) || (chan == 44) || (chan == 52) ||
                        (chan == 60) || (chan == 100) || (chan == 108) ||
                        (chan == 116) || (chan == 124) || (chan == 132) ||
                        (chan == 140) || (chan == 149) || (chan == 157) ||
                        (chan == 165) || (chan == 173)) {
                        snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                    } else if ((chan == 40) || (chan == 48) || (chan == 56) ||
                               (chan == 64) || (chan == 104) || (chan == 112) ||
                               (chan == 120) || (chan == 128) || (chan == 136) ||
                               (chan == 144) || (chan == 153) || (chan == 161) ||
                               (chan == 169) || (chan == 177)) {
                        snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                   }

                   if (shortgi) {
                       snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"), "[SHORT-GI-40]");
                       htcap_size = htcap_size + sizeof("[SHORT-GI-40]") - 1;
                   }

                   if ((chan == 36) || (chan == 40) || (chan == 44) ||
                       (chan == 48) || (chan == 52) || (chan == 56) ||
                       (chan == 60) || (chan == 64))
                       idx = 50;
                   else if ((chan == 100) || (chan == 104) || (chan == 108) ||
                            (chan == 112) || (chan == 116) || (chan == 120) ||
                            (chan == 124) || (chan == 128))
                       idx = 114;
                   else if ((chan == 149) || (chan == 153) || (chan == 157) ||
                            (chan == 161) || (chan == 165) || (chan == 169) ||
                            (chan == 173) || (chan == 177))
                       idx = 163;

                    params[count].name = "eht_oper_chwidth";
                    params[count].value = "2";
                    count++;

                   if ((chan == 132) || (chan == 136) || (chan == 140) ||
                       (chan == 144)) {
                       idx = (chan / 4) % 4;
                       if (idx == 0)
                           idx = chan - 6;
                       else if (idx == 1)
                           idx = chan + 6;
                       else if (idx == 2)
                           idx = chan + 2;
                       else if (idx == 3)
                           idx = chan - 2;

                    params[count].name = "eht_oper_chwidth";
                    params[count].value = "1";
                    count++;
                    params[count].name = "ht_capab";
                    snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                    params[count].value = htcap;
                    count++;
                      }
                   } else {
                    params[count].name = "op_class";
                    params[count].value = "137";
                    count++;
                    if ((chan == 1) || (chan == 5) || (chan == 9) ||
                        (chan == 13) || (chan == 17) || (chan == 21) ||
                        (chan == 25) || (chan == 29))
                        idx = 31;
                    else if ((chan == 33) || (chan == 37) || (chan == 41) ||
                             (chan == 45) || (chan == 49) || (chan == 53) ||
                             (chan == 57) || (chan == 61))
                        idx = 31;
                    else if ((chan == 65) || (chan == 69) || (chan == 73) ||
                             (chan == 77) || (chan == 81) || (chan == 85) ||
                             (chan == 89) || (chan == 93))
                        idx = 63;
                    else if ((chan == 97) || (chan == 101) || (chan == 105) ||
                             (chan == 109) || (chan == 113) || (chan == 117) ||
                             (chan == 121) || (chan == 125))
                        idx = 95;
                    else if ((chan == 129) || (chan == 133) || (chan == 137) ||
                             (chan == 141) || (chan == 145) || (chan == 149) ||
                             (chan == 153) || (chan == 157))
                        idx = 1127;
                    else if ((chan == 161) || (chan == 165) || (chan == 169) ||
                             (chan == 173) || (chan == 177) || (chan == 181) ||
                             (chan == 185) || (chan == 189))
                        idx = 159;
                    else if ((chan == 193) || (chan == 197) || (chan == 201) ||
                             (chan == 205) || (chan == 209) || (chan == 213) ||
                             (chan == 217) || (chan == 221))
                        idx = 191;

                    params[count].name = "eht_oper_chwidth";
                    params[count].value = "4";
                    count++;
                  }
                  params[count].name = "eht_oper_centr_freq_seg0_idx";
                  snprintf(index, sizeof(index),"%d",idx);
                  params[count].value = index;
                  count++;
		  ret = qca_FileParamRead(conf_file,"punct_bitmap",output,sizeof(output));
                  if ((strlen(output) == 0)||(g_puncture_bitmap_flag == 1))
		  {

			  params[count].name = "punct_bitmap";
			  params[count].value = "0xffff";
			  count++;
		  }
                  break;

            case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20:
                  snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT20]");
                  params[count].name = "ieee80211n";
                  params[count].value = "1";
                  count++;
                  params[count].name = "ieee80211ac";
                  params[count].value = "1";
                  count++;
                  params[count].name = "ieee80211ax";
                  params[count].value = "1";
                  count++;
                  params[count].name = "ieee80211be";
                  params[count].value = "1";
                  count++;

                  if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-20]"),"[SHORT-GI-20]");
                  }
                  params[count].name = "ht_capab";
                  snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                  params[count].value = htcap;
                  count++;
                  break;
            case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40MINUS:
            case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40PLUS:
            case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40:
                 if ((chan == 1) || (chan == 2) || (chan == 3) ||
                    (chan == 4) || (chan == 5) || (chan == 6) ||
                    (chan == 7)) {
                    snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40+]");
                 } else if ((chan == 8) || (chan == 9) || (chan == 10) ||
                           (chan == 11) || (chan == 12) || (chan == 13)) {
                    snprintf(htcap_buffer, sizeof(htcap_buffer),"[HT40-]");
                 }

                 if (shortgi) {
                    snprintf(shortgi_buffer, sizeof("[SHORT-GI-40]"),"[SHORT-GI-40]");
                 }

                 params[count].name = "ieee80211n";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ac";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211ax";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ieee80211be";
                 params[count].value = "1";
                 count++;
                 params[count].name = "ht_capab";
                 snprintf(htcap, sizeof(htcap), "%s %s%s", ht,htcap_buffer,shortgi_buffer);
                 params[count].value = htcap;
                 count++;
                 break;
            default:
                break;
        }

        if (band == QCA_6G_RADIO){
		if ( mode != QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS && mode != QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS && mode != QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40) {
		   snprintf(htcap, sizeof(htcap), "[LDPC][SMPS-DYNAMIC][TX-STBC][RX-STBC-1][MAX-AMSDU-7935][DSSS_CCK-40]");
                   params[count].value = htcap;
		   count++;
	       }
	}
        ret = qca_FileParamWrite(conf_file, params, count);
        if(ret == RETURN_ERR)
        {
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }

        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;

}

INT qca_host_apd_sync (int radioIndex ,char* channel_mode )
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = -1, radio = 0, enable = 0;
	char cmd[MAX_BUF_SIZE] = {0};
	int max = 0; int *ptr = NULL;

	if (radioIndex == wifi_radios.index_2g){
		ptr = RADIO_VAPS_2G;
	}else if (radioIndex == wifi_radios.index_5g){
		ptr = RADIO_VAPS_5G;
	}else if (radioIndex == wifi_radios.index_6g){
		ptr = RADIO_VAPS_6G;
	}

	for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++)
	{
		if(isValidAPIndex(*(ptr+i))) {

			qca_update_hapd_params(*(ptr+i), radioIndex, channel_mode);

			wifi_getApRadioIndex(*(ptr+i), &radio);
			snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
			_syscmd(cmd, buf, sizeof(buf));
			enable = atoi(buf);
			if((strlen(buf) != 0) && (enable !=0))
			{
			    ret = qca_mapbsstype_status(*(ptr+i));
			    if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) {   // MESH skip bringing up of teardown vaps
			    	continue;
			    }
			    if (!g_reload_oneshot) {

			    	snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE %s%d", AP_PREFIX, *(ptr+i));
			    	ret = _syscmd(cmd, buf, sizeof(buf));

			    	if ((ret != 0) && (strlen(buf) == 0))
			    	{
			    		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
			    		return RETURN_ERR;
			    	}
			    	snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw ADD bss_config=%s%d:/nvram/hostapd%d.conf", AP_PREFIX, *(ptr+i),*(ptr+i));
			    	ret = _syscmd(cmd, buf, sizeof(buf));
			    	if ((ret != 0) && (strlen(buf) == 0))
			    	{
			    		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
			    		return RETURN_ERR;
			    	}
			    }
			}
		}
		else{
			continue;
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioChannel(int radioIndex, ULONG channel)
{
	char cmd[MAX_CONF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	int apIndex, ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d, Channel:%d",__func__, __LINE__, radioIndex,channel);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
				, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}

	strlcpy(g_5g_default_mode, buf, sizeof(buf));

	if (g_5g_default_mode == NULL){
		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid config Exiting %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}
	if ((strlen(g_5g_default_mode) != 0))
	{
		if (strstr(g_5g_default_mode, "11ACVHT40") != NULL){
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		if (strstr(g_5g_default_mode, "11ACVHT80") != NULL){
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11ACVHT160") != NULL){
			if (channel > 128){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AHE40") != NULL) {
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AHE80") != NULL) {
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AHE160") != NULL) {
			if (channel > 128){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AEHT40") != NULL) {
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AEHT80") != NULL) {
			if (channel >= 165){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
		else if (strstr(g_5g_default_mode, "11AEHT160") != NULL) {
			if (channel > 128){
				wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Invalid channel Exiting %s:%d\n",__func__, __LINE__);
				return RETURN_ERR;
			}
		}
	}
	qca_setHostapdRadioChannel(radioIndex, channel);
	qca_host_apd_sync(radioIndex, buf);

	if (radioIndex == wifi_radios.index_6g)
	{
		snprintf(cmd, sizeof(cmd), "cfg80211tool %s%d channel %lu 3",AP_PREFIX, apIndex, channel);
	}

	else
	{
		snprintf(cmd, sizeof(cmd), "iwconfig %s%d channel %lu",AP_PREFIX, apIndex, channel);
	}

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed set channel for %s%d"
				, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	/*snprintf(channel_no, sizeof(channel_no), "%lu", channel);
	  params.name = "channel";
	  params.value = channel_no;
	  wifi_hal_dbg_print(WIFI_HAL_INFO,"Channel: %s for %s%d "
	  ,channel_no, AP_PREFIX, apIndex);
	  snprintf(conf_file, sizeof(conf_file), "%s%d.conf",
	  HOSTAPD_AP_CONF,apIndex);
	  ret = qca_FileParamWrite(conf_file, &params, 1);
	  if(ret == RETURN_ERR)
	  {
	  return RETURN_ERR;
	  }*/

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",
			__func__, __LINE__);
	return RETURN_OK;
}

#if 0
int wifi_setApSecurityModeEnabled(int apIndex, char *encMode)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;
    char option[MAX_BUF_SIZE] = {0};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,encMode);

    if(encMode == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
        return RETURN_ERR;
    }

    strlcpy(option, encMode, sizeof(option));

    params.name = "wpa_key_mgmt";
    params.value = option;

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}
#endif

int wifi_setApSecurityModeEnabled(int apIndex, char *encMode)
{
	char conf_file[MAX_CONF_SIZE] = {0};
	struct hostapd_params params;
	int ret = 0, i = 0;
	char securityType[32];
	char authMode[32];
	char option[MAX_BUF_SIZE] = {0};
	int rc = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,encMode);

	if(encMode == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	for (i = 0; security_mode_table[i].str_val != NULL; ++i) {
		if (strcmp(security_mode_table[i].str_val, encMode) == 0)
			break;
	}

	if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA_WPA2_Personal)
	{
		strlcpy(securityType, "WPAand11i", sizeof(securityType));
		strlcpy(authMode, "PSKAuthentication", sizeof(authMode));
	}
	else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA_Personal)
	{
		strlcpy(securityType, "WPA", sizeof(securityType));
		strlcpy(authMode, "PSKAuthentication", sizeof(authMode));
	} else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA2_Personal)
	{
		strlcpy(securityType, "11i", sizeof(securityType));
		strlcpy(authMode, "PSKAuthentication", sizeof(authMode));
	}
	else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA3_Personal_Transition)
	{
		strlcpy(securityType, "11i", sizeof(securityType));
		strlcpy(authMode, "SAETAuthentication", sizeof(authMode));
	}
	else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA3_Personal)
	{
		strlcpy(securityType, "11i", sizeof(securityType));
		strlcpy(authMode, "SAEAuthentication", sizeof(authMode));
	}
	else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA2_Enterprise)
	{
		//zqiu: Add radius support
		strlcpy(securityType, "11i", sizeof(securityType));
		strlcpy(authMode, "EAPAuthentication", sizeof(authMode));
	} else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA_WPA2_Enterprise)
	{
		//zqiu: Add Radius support
		strlcpy(securityType, "WPAand11i", sizeof(securityType));
		strlcpy(authMode, "EAPAuthentication", sizeof(authMode));
	} else if (security_mode_table[i].enum_val == COSA_DML_WIFI_SECURITY_WPA_Enterprise)
	{
		//zqiu: Add Radius support
		strlcpy(securityType, "WPA", sizeof(securityType));
		strlcpy(authMode,"EAPAuthentication", sizeof(authMode));
	}
	else
	{
		strlcpy(securityType,"None", sizeof(securityType));
		strlcpy(authMode, "None", sizeof(authMode));
	}
	wifi_setApBeaconType(apIndex, securityType);
	wifi_setApBasicAuthenticationMode(apIndex, authMode);
#if 0

	if (strncmp(encMode,"WPA-WPA2-Enterprise", strlen("WPA-WPA2-Enterprise")) == 0 ||
			strncmp(encMode,"WPA-Enterprise", strlen("WPA-Enterprise")) == 0 ||
			strncmp(encMode,"WPA2-Enterprise", strlen("WPA2-Enterprise")) == 0)
	{
		strlcpy(option,"WPA-EAP", strlen("WPA-EAP")+1);
	}
	else if (strncmp(encMode,"WPA-WPA2-Personal", strlen("WPA-WPA2-Personal")) == 0 ||
			strncmp(encMode,"WPA-Personal", strlen("WPA-Personal")) == 0 ||
			strncmp(encMode,"WPA2-Personal", strlen("WPA2-Personal")) == 0)
	{
		strlcpy(option, "WPA-PSK", strlen("WPA-PSK")+1);
	}
	else if (strncmp(encMode,"WPA3-Personal", strlen(encMode)) == 0)
	{
		strlcpy(option, "SAE", strlen("SAE")+1);
	}
	else if(strncmp(encMode, "WPA3-Personal-Transition",strlen(encMode)) == 0)	
	{	
		strlcpy(option, "WPA-PSK SAE", strlen("WPA-PSK SAE")+1);	
	}
	else
	{
#if 0
		if (apIndex == PUB_2G_HOTSPOT_OPEN || apIndex == PUB_5G_HOTSPOT_OPEN || apIndex == GUEST_2G || apIndex == GUEST_5G)
		{
			strlcpy(option,"WPA-PSK", strlen("WPA-PSK")+1);
		}
		else
		{
			strlcpy(option,"None", strlen("None")+1);
		}
#endif
		strlcpy(option,"WPA-PSK", strlen("WPA-PSK")+1);
	} 
	params.name = "wpa_key_mgmt";
	params.value = option;

	snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, &params, 1);

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	if(strncmp(encMode, "WPA3-Personal-Transition",strlen(encMode)) == 0) {
		params.value = "'WPA-PSK SAE'"; 	
	}

	ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
	{
		return RETURN_ERR;
	}
#endif
	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT qca_getChannelMode(INT apIndex, BOOL *gOnly, BOOL *nOnly, BOOL *acOnly, BOOL *axOnly)
{
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        int ret = 0;
        int pureg = 0, puren = 0, pure11ac = 0, pure11ax = 0;

        snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
        if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREG,
                                        QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &pureg, sizeof(pureg))) < 0)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get pureg value : %d failed\n", __func__, __LINE__, pureg);
                return RETURN_ERR;
        }
        *gOnly = pureg;

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
        if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREN,
                                        QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &puren, sizeof(puren))) < 0)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get puren value : %d failed\n", __func__, __LINE__, puren);
                return RETURN_ERR;
        }
        *nOnly = puren;

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
        if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PURE11AC,
                                        QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &pure11ac, sizeof(pure11ac))) < 0)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get pure11ac value : %d failed\n", __func__, __LINE__, pure11ac);
                return RETURN_ERR;
        }
        *acOnly = pure11ac;

        if (axOnly != NULL)
        {
                memset(cmd, 0, sizeof(cmd));
                snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
                if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PURE11AX,
                                                QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &pure11ax, sizeof(pure11ax))) < 0)
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get pure11ax value : %d failed\n", __func__, __LINE__, pure11ax);
                        return RETURN_ERR;
                }
                *axOnly = pure11ax;
        }

        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
}

int wifi_getRadioStandard(int radioIndex,char *output_string,
                          unsigned char *gOnly,unsigned char *nOnly,
                          unsigned char *acOnly)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex = 0;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(output_string == NULL||gOnly == NULL||nOnly == NULL||acOnly == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(cmd, sizeof(cmd), "iwconfig %s%d | awk 'NR==1 {print $3}' | cut "
             "-b 7-", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    strlcpy(output_string, buf, 3);

    ret = qca_getChannelMode(apIndex,gOnly,nOnly,acOnly,NULL);
    if (ret != 0)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getRadioGuardInterval(INT radioIndex, CHAR *output_string)
{
	char cmd[MAX_CMD_SIZE] = {0};
	int apIndex = 0;
	int ret = 0;
	int get_shortgi;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if(output_string == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);
	snprintf(cmd, sizeof(cmd),"%s%d",AP_PREFIX, apIndex);
	if((ret=send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_SHORT_GI, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&get_shortgi,sizeof(get_shortgi))) < 0){
		return RETURN_ERR;
	}
	if(get_shortgi == 1)
	{
		strlcpy(output_string, "400nsec", sizeof("400nsec"));
	}
	else if(get_shortgi == 0)
	{
		strlcpy(output_string, "800nsec", sizeof("800nsec"));
	}
	else if(get_shortgi == 2)
	{
	        strlcpy(output_string, "1600nsec", sizeof("1600nsec"));
	}
	else if(get_shortgi == 3)
	{
	        strlcpy(output_string, "3200nsec", sizeof("3200nsec"));
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioGuardInterval(INT radioIndex, CHAR *string)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex = 0;
	int short_gi = 0;
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,string);

	if(string == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}


	if (strncmp(string,"800nsec",7) == 0)
	{
		short_gi = 0;
	}
	else if (strncmp(string,"400nsec",7) == 0)
	{
		short_gi = 1;
	}
	else if (strncmp(string,"1600nsec",8) == 0)
	{
		short_gi = 2;
	}
	else if (strncmp(string,"3200nsec",8) == 0)
	{
		short_gi = 3;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_SHORT_GI, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &short_gi, sizeof(short_gi))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-shortgi %d",
			AP_PREFIX, apIndex, short_gi);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_getRadioOperatingChannelBandwidth(INT radioIndex, CHAR *output_string)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex;
	int ret = 0;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if(output_string == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not "
				"Enabled\n",AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE,buf,sizeof(buf))) < 0) {
		return RETURN_ERR;
	}

        if (strstr(buf, "320") != NULL)
        {
                strlcpy(output_string, "320MHz", strlen("320MHz")+1);
        }

	else if((strstr(buf, "20") != NULL) || ((strlen(buf) == 3)  &&
				((strncmp(buf, "11A", 3) == 0) || (strncmp(buf, "11B", 3) == 0) ||
                                 (strncmp(buf, "11G", 3) == 0))))
        {
                strlcpy(output_string, "20MHz", strlen("20MHz")+1);
        }

	else if(strstr(buf, "40") != NULL)
	{
		strlcpy(output_string, "40MHz", strlen("40MHz")+1);
	}
	else if(strstr(buf, "80") != NULL)
	{
		strlcpy(output_string, "80MHz", strlen("80MHz")+1);
	}
	else if(strstr(buf, "80_80") != NULL)
	{
		strlcpy(output_string, "80+80MHz", strlen("80+80MHz")+1);
	}
	else if(strstr(buf, "160") != NULL)
	{
		strlcpy(output_string, "160MHz", strlen("160MHz")+1);
	}

	if(strlen(output_string) == 0)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Return value: %s RadioIndex: %d Exiting %s:%d\n",output_string, radioIndex, __func__, __LINE__);
	return RETURN_OK;
}

//================== END OF SPRINT-2 APIs ================================

//================== SPRINT-3 APIs =======================================

void wifi_apAssociatedDevice_callback_register(wifi_apAssociatedDevice_callback callback_proc)
{
	qca_nl_drv_ctx.qca_driver_events.sta_ev.associated_cb = callback_proc;
}

void  wifi_apAuthenticatedEvent_callback_register(wifi_apAuthEvent_callback callback_proc)
{
	qca_nl_drv_ctx.qca_driver_events.sta_ev.authenticated_cb = callback_proc;
}

void  wifi_apAuthEvent_callback_register(wifi_apAuthEvent_callback callback_proc)
{
	qca_nl_drv_ctx.qca_driver_events.sta_ev.auth_cb = callback_proc;
}

//Deprecated
int  wifi_setRadio11nGreenfieldEnable(int radioIndex, unsigned char enable)
 {
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;
	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREN, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set puren value : %d failed\n", __func__, __LINE__, enable);
		return RETURN_ERR;
	}

	memset(cmd,0,sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-puren %d",
			AP_PREFIX, apIndex, enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	return RETURN_OK;
}

//Deprecated
int wifi_getApWpsConfigMethodsSupported(int apIndex, char *output)
{
        return RETURN_ERR;
}

//Deprecated
int wifi_getSSIDTrafficStats(int ssidIndex, wifi_ssidTrafficStats_t *output_struct)
{
        return RETURN_ERR;
}

int wifi_getApMacAddressControlMode(int apIndex, int *output_filterMode)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if (!output_filterMode)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "macaddr_acl", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output_filterMode = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApSecurityRadiusServer(int apIndex,char *IPAddress,
                                   unsigned int port, char *RadiusSecret)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params list[3];
    char IP[MAX_BUF_SIZE] = {0};
    char port_no[MAX_BUF_SIZE] = {0};
    char secret[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int count = 0;
    BOOL set_flag = FALSE;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s:%u:%s\n",
                       __func__, __LINE__,apIndex,IPAddress,port,RadiusSecret);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(IPAddress)
    {
        if(strlen(IPAddress) > 0)
        {
            strlcpy(IP, IPAddress, sizeof(IP));
            list[count].name = "auth_server_addr";
            list[count].value = IP;
            count++;
            set_flag = TRUE;
        }
    }

    if(port != 0)
    {
        snprintf(port_no, sizeof(port_no), "%u", port);
        list[count].name = "auth_server_port";
        list[count].value = port_no;
        count++;
        set_flag = TRUE;
    }

    if(RadiusSecret)
    {
        if(strlen(RadiusSecret) > 0)
        {
            strlcpy(secret, RadiusSecret, sizeof(secret));
            list[count].name = "auth_server_shared_secret";
            list[count].value = secret;
            count++;
            set_flag = TRUE;
        }
    }

    if(!set_flag)
    {
       return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);

    ret = qca_FileParamWrite(conf_file, list, count);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, list, count);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	ret = qca_reloadAp(apIndex, conf_file);
    	if(ret == RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApDASRadiusServer(int apIndex, char *IPAddress, unsigned int port, char *RadiusdasSecret)
{
       char cmd[MAX_CONF_SIZE] = {0};
       char conf_file[MAX_CONF_SIZE] = {0};
       struct hostapd_params list[3];
       int ret = 0;
       char das_client;
       char buffer[10] = {0};
       tostring(buffer,port);

       if(!isValidAPIndex(apIndex))
       {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
                               , AP_PREFIX, apIndex);
               return RETURN_ERR;
       }

       snprintf(cmd,sizeof(cmd),"%s %s",IPAddress,RadiusdasSecret);


       list[0].name = "radius_das_client";
       list[0].value = cmd;

       list[1].name = "radius_das_port";
       list[1].value = buffer;

       snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);

       ret = qca_FileParamWrite(conf_file, list, 2);

       if(ret == RETURN_ERR)
       {
               return RETURN_ERR;
       }

       ret = qca_hostapdProcessUpdate(apIndex, conf_file, list, 2);

       if(ret == RETURN_ERR)
       {
               return RETURN_ERR;
       }

       if (!g_reload_oneshot) {
            if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
            {
                 return RETURN_ERR;
            }
       }

       wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
       return RETURN_OK;
}
int wifi_setApSecurityMFPConfig(int apIndex, char *MfpConfig)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,MfpConfig);

    if (MfpConfig == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    strlcpy(option, "0", sizeof(option));

    if(strncmp(MfpConfig, "Optional",8) == 0)
    {
        strlcpy(option, "1", sizeof(option));
    }
    else if(strncmp(MfpConfig, "Required",8) == 0)
    {
        strlcpy(option, "2", sizeof(option));
    }

    params.name = "ieee80211w";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
        if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
        {	
            return RETURN_ERR;
        }
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApWpaEncryptionMode(int apIndex, char *encMode)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params[2];
    int ret = 0, param_count = 1;
    char securityType[MAX_BUF_SIZE] = {0};
    char enc_type[MAX_BUF_SIZE] = {0};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,encMode);

    if(encMode == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApBeaconType(apIndex, securityType);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    if(strncmp(securityType, "WPAand11i",9) == 0)
    {
        if (strncmp(encMode, "TKIPEncryption",14) == 0)
        {
            strlcpy(enc_type, "TKIP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
            params[1].name  = "rsn_pairwise";
            params[1].value = enc_type;
        }
        else if (strncmp(encMode, "AESEncryption",13) == 0)
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
            params[1].name  = "rsn_pairwise";
            params[1].value = enc_type;
        }
        else if (strncmp(encMode, "TKIPandAESEncryption",20) == 0)
        {
            strlcpy(enc_type, "TKIP CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
            params[1].name  = "rsn_pairwise";
            params[1].value = enc_type;;
        }
	else if (strncmp(encMode, "WPA3TKIPCCMP",12) == 0)
	{
            params[0].name  = "wpa_pairwise";
            params[0].value = "TKIP";
            params[1].name  = "rsn_pairwise";
            params[1].value = "CCMP";
            param_count = 2;
	}
        else
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
            params[1].name  = "rsn_pairwise";
            params[1].value = enc_type;
        }
        param_count = 2;
    }

    if(strncmp(securityType, "11i",3) == 0)
    {
        if (strncmp(encMode, "TKIPEncryption",14) == 0)
        {
            strlcpy(enc_type, "TKIP", sizeof(enc_type));
            params[0].name  = "rsn_pairwise";
            params[0].value = enc_type;
        }
        else if (strncmp(encMode, "AESEncryption",13) == 0)
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "rsn_pairwise";
            params[0].value = enc_type;
	    params[1].name = "wpa_pairwise";
	    params[1].value = enc_type;
	    param_count = 2;
        }
        else if (strncmp(encMode, "TKIPandAESEncryption",20) == 0)
        {
            strlcpy(enc_type, "TKIP CCMP", sizeof(enc_type));
            params[0].name  = "rsn_pairwise";
            params[0].value = enc_type;
        }
	else if (strncmp(encMode, "WPA3TKIPCCMP",12) == 0)
	{
            params[0].name  = "wpa_pairwise";
	    params[0].value = "TKIP";
	    params[1].name  = "rsn_pairwise";
	    params[1].value = "CCMP";
	    param_count = 2;
	}
	else
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "rsn_pairwise";
            params[0].value = enc_type;
        }
    }

    if(strncmp(securityType, "WPA",3) == 0)
    {
        if (strncmp(encMode, "TKIPEncryption",14) == 0)
        {
            strlcpy(enc_type, "TKIP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
        }
        else if (strncmp(encMode, "AESEncryption",13) == 0)
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
        }
        else if (strncmp(encMode, "TKIPandAESEncryption",20) == 0)
        {
            strlcpy(enc_type, "TKIP CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
        }
	else if (strncmp(encMode, "WPA3TKIPCCMP",12) == 0)
	{
            params[0].name  = "wpa_pairwise";
	    params[0].value = "TKIP";
	    params[1].name  = "rsn_pairwise";
	    params[1].value = "CCMP";
	    param_count = 2;
	}
        else
        {
            strlcpy(enc_type, "CCMP", sizeof(enc_type));
            params[0].name  = "wpa_pairwise";
            params[0].value = enc_type;
        }
    }

    if(!strcmp(securityType, "None"))
    {
	    return RETURN_OK;
    }
    memset(conf_file, 0, sizeof(conf_file));

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamWrite(conf_file, params, param_count);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, params, param_count);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    return RETURN_OK;
}

int wifi_getApWpaEncryptionMode(INT apIndex, CHAR *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params[2];
    char cmd[MAX_CMD_SIZE] = {0};
    char securityType[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n", __func__);
        return RETURN_ERR;
    }

    int radioIndex = 0;
    wifi_getApRadioIndex(apIndex, &radioIndex);

    ret = wifi_getApBeaconType(apIndex, securityType);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    if(strncmp(securityType, "WPAand11i",9)==0)
    {
        ret = qca_FileParamRead(conf_file, "wpa_pairwise", cmd, sizeof(cmd));
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }
    else if(strncmp(securityType, "11i",3)==0)
    {

	ret = qca_FileParamRead(conf_file, "rsn_pairwise", cmd, sizeof(cmd));
	    if(ret == RETURN_ERR)
	    {
		    wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in %s:%d \n", __func__, __LINE__);
		    return RETURN_ERR;
	    }
    }
    else if(strncmp(securityType, "WPA",3)==0)
    {
        ret = qca_FileParamRead(conf_file, "wpa_pairwise", cmd, sizeof(cmd));
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }

    else if(strncmp(securityType, "None",4)==0)
    {
        strlcpy(output_string,"None",5);
        return RETURN_OK;
    }

    if (strncmp(cmd,"TKIP",4) == 0)
    {
        strlcpy(output_string,"TKIPEncryption",25);
    }
    else if(strncmp(cmd,"CCMP",4) == 0)
    {
        strlcpy(output_string,"AESEncryption",25);
    }
    else if(strncmp(cmd,"TKIP CCMP",9) == 0)
    {
       strlcpy(output_string,"TKIPandAESEncryption",25);
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int string_to_hex(int apIndex, char *str,char *hexStr)
{
	int i,j = 0;
	char cmd[MAX_CMD_SIZE] = {0};

        wifi_hal_dbg_print(WIFI_HAL_DBG,"Incoming String is %s", str);
        
        for (i = 0; i < strlen(str); i++)
        {
                snprintf(hexStr + j,sizeof(cmd),"%02X", str[i]);
                j += 2;
        }

        hexStr[j] = '\0';
        wifi_hal_dbg_print(WIFI_HAL_DBG,"ssid hex is %s",hexStr);
        return 0;
}

int qca_dpp_enable(int apIndex)
{
	int  ret = 0;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	char ctrl_interface[MAX_BUF_SIZE] = {0};
	char hex_ssid[MAX_BUF_SIZE] = {0};
	char hex_pass[MAX_BUF_SIZE] = {0};
	char saepass[MAX_BUF_SIZE] = {0};
	char wpapass[MAX_BUF_SIZE] = {0};
	char dpp_update_file[MAX_BUF_SIZE] = "/usr/ccsp/wifi/dpp-hostapd-update.sh";
	struct hostapd_params params;
	bool dpp_enabled = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Calling qca_is_dpp_enabled function from %s\n",__func__);
	qca_is_dpp_enabled(apIndex, &dpp_enabled);

	// If DPP is not enabled, the below snippet will enable DPP.
	if (dpp_enabled == 0){

		snprintf(cmd,sizeof(cmd),"sleep 1s");
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (ret != 0)
		{
			return RETURN_ERR;
		}

		snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);
		ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
				sizeof(ctrl_interface));
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s -a %s -B", AP_PREFIX, apIndex, ctrl_interface, dpp_update_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (ret != 0)
		{
			return RETURN_ERR;
		}

		snprintf(cmd,sizeof(cmd),"sleep 2s");
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (ret != 0)
		{
			return RETURN_ERR;
		}

		snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		if(qca_FileParamRead(conf_file, "wpa_key_mgmt", old_mode, sizeof(old_mode))==RETURN_ERR)
		{
			return RETURN_ERR;
		}

		snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		ret = qca_FileParamRead(conf_file, "ssid", buf, sizeof(buf));
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		ret = string_to_hex(apIndex,buf, hex_ssid);
		if ( ret != 0)
		{
			return RETURN_ERR;
		}

		if(strcmp(old_mode, "WPA-PSK") == 0)
		{
			snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
			ret = qca_FileParamRead(conf_file, "wpa_passphrase",wpapass,sizeof(wpapass));
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}

			ret = string_to_hex(apIndex,wpapass, hex_pass);
			if ( ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_add curve=P-256",
					AP_PREFIX, apIndex, ctrl_interface);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 2s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_sign conf=ap-psk  ssid=%s  pass=%s configurator=1", AP_PREFIX, apIndex, ctrl_interface,hex_ssid,hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"Issue in hostapd_cli command");
				return RETURN_ERR;
			}
			snprintf(cmd,sizeof(cmd),"sleep 1s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			dpp_enabled_vap[apIndex] = 1;
			snprintf(cmd, sizeof(cmd), "syscfg set ath%d-dpp-enable 1", apIndex);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}

			ret = _syscmd("syscfg commit", buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}

		}
		else if(strcmp(old_mode, "SAE") == 0)
		{
			snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
			ret = qca_FileParamRead(conf_file, "sae_password",saepass,sizeof(saepass));
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}

			ret = string_to_hex(apIndex,saepass, hex_pass);
			if ( ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_add curve=prime256v1",
					AP_PREFIX, apIndex, ctrl_interface);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_sign conf=ap-sae  ssid=%s  pass=%s configurator=1", AP_PREFIX, apIndex, ctrl_interface,hex_ssid,hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"Issue in hostapd_cli command");
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			dpp_enabled_vap[apIndex] = 1;
			snprintf(cmd, sizeof(cmd), "syscfg set ath%d-dpp-enable 1", apIndex);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}

			ret = _syscmd("syscfg commit", buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}

		}

		else if(strcmp(old_mode, "WPA-PSK SAE") == 0)
		{
			snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
			ret = qca_FileParamRead(conf_file, "sae_password",saepass,sizeof(saepass));
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}

			ret = string_to_hex(apIndex,saepass, hex_pass);
			if ( ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_add curve=prime256v1",
					AP_PREFIX, apIndex, ctrl_interface);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_configurator_sign conf=ap-psk-sae  ssid=%s  pass=%s configurator=1", AP_PREFIX, apIndex, ctrl_interface,hex_ssid,hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"Issue in hostapd_cli command");
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			dpp_enabled_vap[apIndex] = 1;
			snprintf(cmd, sizeof(cmd), "syscfg set ath%d-dpp-enable 1", apIndex);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}

			ret = _syscmd("syscfg commit", buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}

		}
		else
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"Dpp is not supported in this mode");
		}

	}
	else{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"DPP is already enabled\n");
	}

	return 0;
}

int qca_dpp_bootstrap(int apIndex, char *dpp_uri)
{
	int ret;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char uri_ret[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	char ctrl_interface[MAX_BUF_SIZE] = {0};
	char hex_ssid[MAX_BUF_SIZE] = {0};
	char hex_pass[MAX_BUF_SIZE] = {0};
	char wpapass[MAX_BUF_SIZE] = {0};
	char saepass[MAX_BUF_SIZE] = {0};
	bool enable = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Calling qca_is_dpp_enabled funciton from %s\n",__func__);
	qca_is_dpp_enabled(apIndex, &enable);

	// Bootstrap can be done only after enabling DPP.
	if (enable == 1)
	{
		snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		ret = qca_FileParamRead(conf_file, "ssid", buf, sizeof(buf));
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		ret = string_to_hex(apIndex,buf, hex_ssid);
		if ( ret != 0)
		{
			return RETURN_ERR;
		}

		snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);
		ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
				sizeof(ctrl_interface));
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		snprintf(cmd,sizeof(cmd),"sleep 1s");
		ret = _syscmd(cmd, buf, sizeof(buf));
		if(ret != 0)
		{
			return RETURN_ERR;
		}

		if(strcmp(old_mode, "WPA-PSK") == 0)
		{
			ret = qca_FileParamRead(conf_file, "wpa_passphrase",wpapass,sizeof(wpapass));
                        if(ret == RETURN_ERR)
                        {
                                return RETURN_ERR;
                        }

                        ret = string_to_hex(apIndex,wpapass, hex_pass);
                        if ( ret != 0)
                        {
                                return RETURN_ERR;
                        }
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_qr_code '%s' | tail -n       1", AP_PREFIX, apIndex, ctrl_interface, dpp_uri);
			ret = _syscmd(cmd, uri_ret, sizeof(uri_ret));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_bootstrap_set %s conf=sta-psk ssid=%s pass=%s configurator=1", AP_PREFIX, apIndex, ctrl_interface, uri_ret, hex_ssid, hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_DBG,"Error in syscmd\n");
				return RETURN_ERR;
			}
		}

		else if(strcmp(old_mode, "SAE") == 0)
		{
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_qr_code '%s' | tail -n       1", AP_PREFIX, apIndex, ctrl_interface, dpp_uri);
			ret = _syscmd(cmd, uri_ret, sizeof(uri_ret));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			ret = qca_FileParamRead(conf_file, "sae_password",saepass,sizeof(saepass));
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}

			ret = string_to_hex(apIndex,saepass, hex_pass);
			if ( ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_bootstrap_set %s conf=sta-sae ssid=%s pass=%s configurator=1", AP_PREFIX, apIndex, ctrl_interface, uri_ret, hex_ssid, hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}
		}

		else if(strcmp(old_mode, "WPA-PSK SAE") == 0)
		{
			ret = qca_FileParamRead(conf_file, "sae_password",saepass,sizeof(saepass));
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}

			ret = string_to_hex(apIndex,saepass, hex_pass);
			if ( ret != 0)
			{
				return RETURN_ERR;
			}
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_qr_code '%s' | tail -n       1", AP_PREFIX, apIndex, ctrl_interface, dpp_uri);
			ret = _syscmd(cmd, uri_ret, sizeof(uri_ret));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd,sizeof(cmd),"sleep 3s");
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}

			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p %s dpp_bootstrap_set %s conf=sta-psk-sae ssid=%s pass=%s  configurator=1", AP_PREFIX, apIndex, ctrl_interface,uri_ret,hex_ssid, hex_pass);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (ret != 0)
			{
				return RETURN_ERR;
			}
		}

		else
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"DPP is not supported in this mode\n");
			return RETURN_ERR;
		}
	}
	else
		wifi_hal_dbg_print(WIFI_HAL_DBG,"DPP is not enabled.");
	return 0;
}

int qca_dpp_disable(int apIndex)
{
        int ret;
        int pid;
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        bool enable;

        wifi_hal_dbg_print(WIFI_HAL_DBG,"Calling qca_is_dpp_enabled funciton from %s\n",__func__);
        qca_is_dpp_enabled(apIndex, &enable);

        if (enable == 1) {

                snprintf(cmd, sizeof(cmd), "pgrep -f \"hostapd_cli -i ath%d\"", apIndex);
                ret = _syscmd(cmd, buf, sizeof(buf));

                if ((ret != 0) && (strlen(buf) == 0))
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                        return RETURN_ERR;
                }

                pid = atoi(buf);

                snprintf(cmd, sizeof(cmd),"kill -9 %d", pid);
                ret = _syscmd(cmd, buf, sizeof(buf));

                if ((ret != 0) && (strlen(buf) == 0))
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                        return RETURN_ERR;
                }

                dpp_enabled_vap[apIndex] = 0;

                snprintf(cmd, sizeof(cmd), "syscfg set ath%d-dpp-enable 0", apIndex);
                ret = _syscmd(cmd, buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                        return RETURN_ERR;
                }

                ret = _syscmd("syscfg commit", buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                        return RETURN_ERR;
                }

        }
        else {
                wifi_hal_dbg_print(WIFI_HAL_DBG,"DPP is not enabled in this vap\n");
                return RETURN_ERR;
        }
        return 0;

}

INT qca_dpp_reload(int apIndex)
{
	int ret;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int dpp_enabled;

	memset(buf,0,sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg get ath%d-dpp-enable", apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		return RETURN_ERR;
	}

	dpp_enabled = atoi(buf);
	if (dpp_enabled == 1)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Calling qca_dpp_disable from %s", __func__);
		ret = qca_dpp_disable(apIndex);
		if (ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"RETURN_ERR, Exiting %s:%d\n",__func__,__LINE__);
			return RETURN_ERR;
		}

		ret = qca_dpp_enable(apIndex);
		if (ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"RETURN_ERR, Exiting %s:%d\n",__func__,__LINE__);
			return RETURN_ERR;
		}
	}
	else
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"DPP is not enabled in this VAP, Exiting %s:%d\n",__func__,__LINE__);
	}
	return RETURN_OK;
}

INT qca_is_dpp_enabled(int apIndex, BOOL *output_bool)
{
	int ret = 0;
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	int pid;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"calling is_dpp_enabled function in apIndex %s%d\n",AP_PREFIX,apIndex);

	*output_bool = 0;
	memset(buf,0,sizeof(buf));

	snprintf(cmd, sizeof(cmd), "pgrep -f \"hostapd_cli -i ath%d\"", apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		return RETURN_ERR;
	}
	
	pid = atoi(buf);

	if(dpp_enabled_vap[apIndex] == 1 && (pid != 0)) {
		*output_bool = 1;
		wifi_hal_dbg_print(WIFI_HAL_DBG,"dpp_enabled_vap [apIndex]= %d\n", dpp_enabled_vap[apIndex]);
	}

	return 0;
}

INT wifi_getApWpsEnable(INT apIndex, BOOL *output_bool)
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int get_wps = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO, "Inside %s:%d:%d\n", __func__, __LINE__, apIndex);

	if(output_bool == NULL) {
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Invalid AP Index value \n", __func__, __LINE__);
		return RETURN_ERR;
	}
	snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf,
					IEEE80211_PARAM_WPS, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_wps, sizeof(get_wps))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_getApWpsEnable : %d failed \n", __func__,  __LINE__, get_wps);
		return RETURN_ERR;
	}
	*output_bool = get_wps;

	wifi_hal_dbg_print(WIFI_HAL_INFO, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
	return RETURN_OK;
}


//================== END OF SPRINT-3 APIs ================================

//================== SPRINT-4 APIs =======================================
//Deprecated
INT wifi_getRadioAutoChannelSupported(INT radioIndex, BOOL *output_bool)
{
        char buf[MAX_BUF_SIZE] = {0};
        int ret = 0;
        int apIndex = 0;
        int get_ACS;
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, radioIndex);

        if (output_bool == NULL) {
                return RETURN_ERR;
        }
        radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
        if(radioIndex == RETURN_ERR) {
                return RETURN_ERR;
        }
        apIndex = qca_getDefaultApIndex(radioIndex);
        snprintf( buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
        if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_ACS_SUPPORT, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_ACS, sizeof(get_ACS))) < 0) {
                return RETURN_ERR;
        }
        *output_bool = get_ACS;
        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
}

//Deprecated
int wifi_getApDeviceRxrate(int ap_index, char *MAC, int *output_RxMb)
{
        return RETURN_ERR;
}

//Deprecated
int wifi_getApDeviceTxrate(int ap_index, char *MAC, int *output_TxMb)
{
        return RETURN_ERR;
}

INT wifi_setApSsidAdvertisementEnable(INT apIndex, BOOL enable)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d apindex: %d Enable: %d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(enable)
    {
        strlcpy(option,"0",sizeof(option));
    }
    else
    {
        strlcpy(option,"1",sizeof(option));
    }

    params.name = "ignore_broadcast_ssid";
    params.value = option;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d apIndex:%d value set: %s\n",__func__, __LINE__, apIndex, option);
    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApIsolationEnable(INT apIndex, BOOL enable)
{
    char option[MAX_BUF_SIZE]={'\0'};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(enable)
    {
        strlcpy(option,"1",sizeof(option));
    }
    else
    {
        strlcpy(option,"0",sizeof(option));
    }

    params.name = "ap_isolate";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApIsolationEnable(int apIndex, unsigned char *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if (output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "ap_isolate", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApStatus(int apIndex, char *output_string)
{
    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        return RETURN_ERR;
    }

    BOOL output_bool;

    wifi_getApEnable(apIndex,&output_bool);

    if(output_bool == TRUE)
    {
        snprintf(output_string, 32, "Up");
    }
    else
    {
        snprintf(output_string, 32, "Disable");
    }

    return RETURN_OK;
}

int wifi_getRadioChannel(int radioIndex, unsigned long *output_ulong)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",
                       __func__, __LINE__, radioIndex);

    if(!output_ulong)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
                           , AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"iwlist %s%d channel | awk '/Frequency/{print $5}' | rev | cut -c2- | rev", AP_PREFIX, apIndex);
    //snprintf(cmd, sizeof(cmd), "iw dev %s%d info | grep channel | cut -d ' ' -f2", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d channel: %s\n",
                       __func__, __LINE__, buf);
    sscanf(buf,"%lu", output_ulong);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",
                       __func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioAutoChannelEnable(int radioIndex, unsigned char *output_bool)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    int apIndex, ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(output_bool == NULL)
    {
        return RETURN_ERR;
    }
     snprintf(cmd, sizeof(cmd), "syscfg get ACS_global_Enable-%s%d-mode",RADIO_PREFIX,radioIndex);
     _syscmd(cmd, buf, sizeof(buf));
     *output_bool = atoi(buf);

  /*  apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
                           , AP_PREFIX, apIndex);
        return RETURN_ERR;
    }
    snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF, apIndex);
    ret = qca_FileParamRead(conf_file, "channel", buf, sizeof(buf));
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strncmp(buf, "auto", 4) == 0)
    {
        *output_bool = 1;
    }
    else
    {
        *output_bool = !(atoi(buf));
    }*/

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

//================== END OF SPRINT-4 APIs ================================

//================== SPRINT-5 APIs =======================================

int wifi_getSSIDEnable(int ssidIndex, unsigned char *output_bool)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       ssidIndex);

    if(output_bool == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(ssidIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid SSID Index value \n",__func__);
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return wifi_getApEnable(ssidIndex, output_bool);
}

int wifi_setRadioEnable(int radioIndex, unsigned char enable)
{
    char cmd_ssid[MAX_BUF_SIZE] = {0}, cmd_radio[MAX_BUF_SIZE] = {0};
    BOOL GetssidEnable;
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       radioIndex,enable);
    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    wifi_getSSIDEnable(radioIndex, &GetssidEnable);
    if(radioIndex == wifi_radios.index_2g)
    {
        snprintf(cmd_ssid,sizeof(cmd_ssid), "%s%d%s","echo ",GetssidEnable," > "
                 "/var/Get2gssidEnable.txt");
        snprintf(cmd_radio, sizeof(cmd_radio),"%s%d%s","echo ",enable," > "
                 "/var/Get2gRadioEnable.txt");
    }
    else if(radioIndex == wifi_radios.index_5g)
    {
        snprintf(cmd_ssid,sizeof(cmd_ssid), "%s%d%s","echo ",GetssidEnable," > "
                 "/var/Get5gssidEnable.txt");
        snprintf(cmd_radio, sizeof(cmd_radio), "%s%d%s","echo ",enable," > "
                 "/var/Get5gRadioEnable.txt");
    }
    else if(radioIndex == wifi_radios.index_6g)
    {
        snprintf(cmd_ssid, sizeof(cmd_ssid), "%s%d%s","echo ",GetssidEnable," >"
                 " /var/Get6gssidEnable.txt");
        snprintf(cmd_radio, sizeof(cmd_radio), "%s%d%s","echo ",enable," > "
                 "/var/Get6gRadioEnable.txt");
    }
    else
    {
       wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d: Failed to set Radio: %d enable: %d\n",__func__, __LINE__, radioIndex, enable);
       return RETURN_ERR;
    }

    ret = _syscmd(cmd_ssid, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd(cmd_radio, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    if(enable)
    {
        return qca_EnableWiFi(radioIndex);
    }
    else
    {
        return qca_DisableWiFi(radioIndex);
    }
}

int wifi_getRadioEnable(int radioIndex, BOOL *output_bool)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int apIndex = 0;

    if(!output_bool)
    {
        return RETURN_ERR;
    }
    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }
/*
    snprintf(cmd, sizeof(cmd), "ifconfig %s%d | grep RUNNING | tr -s ' ' | cut "
             "-d ' ' -f4", RADIO_PREFIX, radioIndex);
*/
    apIndex = qca_getDefaultApIndex(radioIndex);
    snprintf(cmd, sizeof(cmd), "ip link show up | grep -c %s%d:", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    *output_bool=0;
    if(strncmp(buf,"1", 1) == 0)
    {
        *output_bool = 1;
    }
    return RETURN_OK;
}

int wifi_setApEnable(int apIndex, unsigned char enable)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d apIndex:%d enable:%d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }
    ret = qca_mapbsstype_status(apIndex);
    if ((ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) { // MESH skip bringing up of teardown vaps
           enable = FALSE;
    }

    if(apIndex == PRI_2G)
    {
        snprintf(cmd, sizeof(cmd), "%s%d%s","echo ",enable," > "
                 "/var/Get2gssidEnable.txt");
    }
    else if(apIndex == PRI_5G)
    {
        snprintf(cmd, sizeof(cmd), "%s%d%s","echo ",enable," > "
                 "/var/Get5gssidEnable.txt");
    }
    else if(apIndex == PUB_2G_HOTSPOT_OPEN)
    {
        snprintf(cmd, sizeof(cmd), "%s%d%s","echo ",enable," > "
                 "/var/GetPub2gssidEnable.txt");
    }
    else if(apIndex == PUB_5G_HOTSPOT_OPEN)
    {
        snprintf(cmd, sizeof(cmd), "%s%d%s","echo ",enable," > "
                 "/var/GetPub5gssidEnable.txt");
    }
    else if(apIndex == PRI_6G)
    {
        snprintf(cmd, sizeof(cmd), "%s%d%s","echo ",enable," > "
                 "/var/Get6gssidEnable.txt");
    }

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    if(enable == TRUE)
    {
        return qca_EnableInterface(apIndex);
    }
    else
    {
        return qca_DisableInterface(apIndex);
    }
}

int wifi_applyRadioSettings(int radioIndex)
{
    BOOL public_ssid_enable, private_ssid_enable;
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    char public_interface_name[10] = {0}, private_interface_name[10] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(radioIndex == wifi_radios.index_2g)
    {
        snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,
                 radioIndex);
        snprintf(cmd, sizeof(cmd), "cat %s | grep bss=", conf_file);
        if(_syscmd(cmd,buf,sizeof(buf)) == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        ret = wifi_setApSsidAdvertisementEnable(PRI_2G,FALSE);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        wifi_getSSIDEnable(PUB_2G_HOTSPOT_OPEN, &public_ssid_enable);
        if(public_ssid_enable)
        {
            ret = wifi_setApSsidAdvertisementEnable(PUB_2G_HOTSPOT_OPEN,TRUE);
            if(ret == RETURN_ERR)
            {
                return RETURN_ERR;
            }
        }
        //system("brctl addif brlan1 gretap0.100");
    }
    else if(radioIndex == wifi_radios.index_5g)
    {
         ret = wifi_setApSsidAdvertisementEnable(PRI_5G,FALSE);
         if(ret == RETURN_ERR)
         {
             return RETURN_ERR;
         }
         wifi_getSSIDEnable(5, &public_ssid_enable);
         if(public_ssid_enable)
         {
             ret = wifi_setApSsidAdvertisementEnable(PUB_5G_HOTSPOT_OPEN,TRUE);
             if(ret == RETURN_ERR)
             {
                 return RETURN_ERR;
             }
         }
         //system("brctl addif brlan2 gretap0.101");
    }
    else if(radioIndex == wifi_radios.index_6g)
    {
         ret = wifi_setApSsidAdvertisementEnable(PRI_6G,FALSE);
         if(ret == RETURN_ERR)
         {
             return RETURN_ERR;
         }
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

static int stringToFetchNlCommand(char *str)
{
	char nl_cmd[NL_CMD_MAX], nl_type[NL_CMD_MAX], nl_op[NL_CMD_MAX], iface[NL_CMD_MAX],nl_value[NL_CMD_MAX], nl_extra[NL_CMD_MAX];
	int max_idx;
	int op;
	int vendor_sub_cmd;
	int sub_cmd;
	int ret = 0;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};

	struct vendor_commands *ven_cmd_ptr;
	sscanf(str, "%s %s %s %s %s %s", nl_cmd,nl_type, iface,nl_op, nl_value, nl_extra);
	vendor_sub_cmd = QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION;

	if(!strcmp(nl_type, "country"))
	{
		sub_cmd = QCA_NL80211_VENDORSUBCMD_COUNTRY_CONFIG;
		op = 0;
	}
	else if(!strcmp(nl_type, "phyMode"))
	{
		snprintf(cmd, sizeof(cmd), "cfg80211tool %s mode %s", iface, nl_value);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d Driver call failed \n", __func__, __LINE__);
			return RETURN_ERR;
		}
                return 0;
	}
	else
	{
		sub_cmd = QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS;
		if(!strcmp(nl_type, "vap"))
		{
			ven_cmd_ptr = &vap_vendor_cmds[0];
			max_idx = sizeof(vap_vendor_cmds)/sizeof(vap_vendor_cmds[0]);
		}
		else if(!strcmp(nl_type, "radio"))
		{
			ven_cmd_ptr = &radio_vendor_cmds[0];
			max_idx = (sizeof(radio_vendor_cmds)/sizeof(radio_vendor_cmds[0]));
		}
		else
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d invalid NL type  \n", __func__, __LINE__);
			return -1;
		}
		for(int vcmd_ar_idx = 0; vcmd_ar_idx < max_idx; vcmd_ar_idx++)
		{
			if(!strcmp((ven_cmd_ptr+vcmd_ar_idx)->cmd_name, nl_op))
			{
	                        if((ven_cmd_ptr+vcmd_ar_idx)->cmd_value == IEEE80211_PARAM_TXPOW_MGMT)
				{
					uint8_t fstype = 0x80;
					int val[3];
					val[1] = fstype;
					val[0] = atoi(nl_extra);
					if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, iface, (ven_cmd_ptr+vcmd_ar_idx)->cmd_value, vendor_sub_cmd, sub_cmd, &val[1], val[0]) < 0)) {
						 wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d nlwrapper failed \n", __func__, __LINE__);
					}
					return 0;
				}
				else
				{
					int value;
					value = atoi(nl_value);

					snprintf(cmd, sizeof(cmd), "cfg80211tool %s %s %d", iface, nl_op, value);
                                        ret = _syscmd(cmd, buf, sizeof(buf));
					if ((ret != 0) && (strlen(buf) == 0))
					{
						wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d Driver call failed \n", __func__, __LINE__);
						return RETURN_ERR;
					}
					return 0;
				}
			}
		}
	}

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, iface, op, vendor_sub_cmd, sub_cmd, nl_value, strlen(nl_value)) < 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d nlwrapper failed \n", __func__, __LINE__);
	}
	return 0;
}

static void stringToCommand(char *str)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    for(int i = 0; str[i] != '\0'; i++)
    {
        if(str[i] == '-' || str[i] == '=')
        {
           str[i] = ' ';
        }
        else if(str[i] == '\n')
        {
            str[i] = '\0';
            break;
        }
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
}

static int qca_applyWiFiConfigFromSyscfg(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char temp_file[MAX_BUF_SIZE] = "/tmp/temp_file.txt";
    int ret = 0;
    int radioIndex = 0;
    int channel = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
            apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApRadioIndex(apIndex, &radioIndex);
    if(ret == RETURN_ERR)
    {
	    wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	    return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"cat /etc/utopia/system_defaults | grep -w %s%d | grep -i wireless | grep -v \"#\" | cut -b 2- > %s",
            RADIO_PREFIX, radioIndex, temp_file);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
	    return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"cat /etc/utopia/system_defaults | grep -w %s%d | grep -i nl80211 | grep -v \"#\" | cut -b 2- >> %s",
            AP_PREFIX, apIndex, temp_file);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"cat /etc/utopia/system_defaults | grep -w %s%d | grep -i iwconfig | grep -v \"#\" | cut -b 2- >> %s",
            AP_PREFIX, apIndex, temp_file);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    FILE *fp = fopen(temp_file, "r");
    if(fp == NULL)
    {
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));

    while( fgets(cmd, MAX_BUF_SIZE, fp) != NULL)
    {
        stringToCommand(cmd);
	if(strstr(cmd, "iwconfig"))
	{
	    ret = _syscmd(cmd,buf,sizeof(buf));
	    if ((ret != 0) && (strlen(buf) == 0))
	    {
	        return RETURN_ERR;
	    }
	    continue;
	}
	if(strstr(cmd, "channel"))
	{
		sscanf(cmd, "wireless.wifi%d.channel %d", &radioIndex, &channel);

		ret = wifi_setRadioChannel(radioIndex, channel);
		if(ret != RETURN_OK)
                {
                        wifi_hal_dbg_print(WIFI_HAL_INFO,"wifi_setRadioChannel failed %s:%d\n",__func__, __LINE__);
                        return RETURN_ERR;
                }
		continue;
	}

        if(ret != stringToFetchNlCommand(cmd))
        {
            fclose(fp);
            return RETURN_ERR;
        }
        memset(cmd, 0, sizeof(cmd));
    }
    fclose(fp);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

static int qca_applSyscfgforradio(int radioIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char temp_file[MAX_BUF_SIZE] = "/tmp/temp_file2.txt";
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
            radioIndex);

    snprintf(cmd,sizeof(cmd),"syscfg show | grep nl80211 | grep -w %s%d > %s",
            RADIO_PREFIX, radioIndex, temp_file);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    memset(cmd, 0, sizeof(cmd));
    FILE *fp = fopen(temp_file, "r");
    if(fp == NULL)
    {
        return RETURN_ERR;
    }

    while( fgets(cmd, MAX_BUF_SIZE, fp) != NULL)
    {
        stringToCommand(cmd);
        if(ret != stringToFetchNlCommand(cmd))
        {
            fclose(fp);
            return RETURN_ERR;
        }
        memset(cmd, 0, sizeof(cmd));
    }
    fclose(fp);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_handle_mlo_mac(int vap_id, int apIndex)
{
    char line[MAX_CMD_SIZE];
    char mld_link_macs[MAX_CMD_SIZE] = {'\0'};
    char mld_link_ids[MAX_CMD_SIZE] = {'\0'};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int position=0, mac_start=0, mac_count=0, i=0;
    int original_mac_length=0, new_mac_length=0, shift_amount=0;
    int ret = 0, radioIndex = 0;
    char *vap_ids, *token;

    ret = wifi_getApRadioIndex(apIndex, &radioIndex);
    if(ret == RETURN_ERR)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "ifconfig %s%d | grep HWaddr | awk '{print $NF}'", AP_PREFIX, apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';

    snprintf(cmd, sizeof(cmd), "%s%d.conf", HOSTAPD_AP_CONF, vap_id);
    FILE *file = fopen(cmd, "r+");
    if(file == NULL) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s error opening %s file\n", __func__, cmd);
        return RETURN_ERR;
    }

    while(fgets(line, sizeof(line), file)) {
        if(strncmp(line, "mld_link_macs=", 14) == 0) {
            strlcpy(mld_link_macs, line+14, sizeof(mld_link_macs));
            mld_link_macs[strcspn(mld_link_macs, "\n")] = '\0';
        } else if(strncmp(line, "mld_link_ids=", 13) == 0) {
            strlcpy(mld_link_ids, line+13, sizeof(mld_link_ids));
            mld_link_ids[strcspn(mld_link_ids, "\n")] = '\0';
        }
    }

    position = 1;
    token = strtok_r(mld_link_ids, " ", &vap_ids);
    while (token != NULL) {
	snprintf(cmd, sizeof(cmd), "%d", radioIndex);
	if(strncmp(token, cmd, 1) == 0) {
            break;
        }
        position++;
        token = strtok_r(NULL, " ", &vap_ids);
    }
    
    mac_start = 0;
    mac_count = 1;
    i = 0;

    while(mld_link_macs[i] != '\0') {
       if(mac_count == position) {
           original_mac_length = strcspn(&mld_link_macs[mac_start], " \n");
           new_mac_length = strlen(buf);
           shift_amount = original_mac_length - new_mac_length;

           if(shift_amount != 0) {
                   memmove(&mld_link_macs[mac_start + new_mac_length], &mld_link_macs[mac_start + original_mac_length], strlen(&mld_link_macs[mac_start + original_mac_length]) + 1);
           }
           strlcpy(&mld_link_macs[mac_start], buf, 18);
           break;
       }
       if(mld_link_macs[i] == ' ' || mld_link_macs[i] == '\n' || mld_link_macs[i+1] == '\0') {
           mac_count++;
           mac_start = i + 1;
       }
       i++;
    }

    rewind(file);
    while(fgets(line, sizeof(line), file)) {
        if(strncmp(line, "mld_link_macs=", 14) == 0) {
            fseek(file, -strlen(line), SEEK_CUR);
            fprintf(file, "mld_link_macs=%s", mld_link_macs);
            break;
        }
    }
    fclose(file);
}

static int qca_addInterface(int apIndex)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char hostapd_file[MAX_BUF_SIZE];
	char def_mode[MAX_BUF_SIZE] = {0};
	char phymode[MAX_BUF_SIZE] = {0};
	char ctrl_interface[MAX_BUF_SIZE], def_ssid[MAX_BUF_SIZE];
	int ret = 0, len = 0, radio = 0, enable = 0, vap_id = 0;
	int radioIndex, be_enabled = 0, mld = 0;
	char mld_name[IFNAMSIZ] = {'\0'}, mld_mac[MAC_LEN] = {'\0'};
	char *vap_ids, *token;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
			apIndex);

	snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF,
			apIndex);
	ret = wifi_getApRadioIndex(apIndex, &radioIndex);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}

	//Checking for 11BE enablement status
	snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
	_syscmd(cmd, buf, sizeof(buf));
	buf[strcspn(buf, "\n")] = '\0';
	be_enabled = atoi(buf);
	if(!be_enabled)
	{
	    snprintf(cmd, sizeof(cmd), "iw dev %s%d interface add %s%d type __ap",
	    		RADIO_PREFIX, radioIndex, AP_PREFIX, apIndex);
	    ret = _syscmd(cmd, buf, sizeof(buf));
	    if(ret == RETURN_ERR)
	    {
	    	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	    	return RETURN_ERR;
	    }

	    ret = qca_FileParamRead(hostapd_file, "ssid", def_ssid, sizeof(def_ssid));

	    if(ret == RETURN_ERR)
	    {
	    	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	    	return RETURN_ERR;
	    }
	    snprintf(cmd, sizeof(cmd), "iwconfig %s%d essid %s", AP_PREFIX, apIndex,
	    		def_ssid);
	    ret = _syscmd(cmd, buf, sizeof(buf));
	    if(ret == RETURN_ERR)
	    {
	    	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	    	return RETURN_ERR;
	    }

	    if(apIndex == PRI_2G || apIndex == PRI_5G || apIndex == PRI_6G)
	    {
		 snprintf(cmd, sizeof(cmd), "syscfg get nl80211-phyMode-%s%d-mode", AP_PREFIX,apIndex);
                ret = _syscmd(cmd, def_mode, sizeof(def_mode));
                if(ret == RETURN_ERR)
                {
                     wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
                }

                if(def_mode[0] == '\0')
                {
                     wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: default mode not found in syscfg for the "
                                  "Interface %s%d\n", __func__, AP_PREFIX, apIndex);
                }

                sscanf(def_mode, "%s", phymode);
                phymode[strlen(phymode)+1] = '\0';

                snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, phymode);
                ret = _syscmd(cmd, buf, sizeof(buf));

                if (ret == RETURN_ERR)
                {
                    wifi_hal_dbg_print(WIFI_HAL_ERR,"Error setting Operating standard set for radio%d Func:%s Line:%d",radioIndex, __func__, __LINE__);
                }
	    }
	    wifi_getApRadioIndex(apIndex, &radio);
	    snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
	    _syscmd(cmd, buf, sizeof(buf));
	    enable = atoi(buf);
	    if((strlen(buf) != 0) && (enable !=0))
	    {
	        //Skipping VAP bring up for teardown vaps
	        memset(buf, 0, sizeof(buf));
	        memset(cmd, 0, sizeof(cmd));
	        snprintf(cmd, sizeof(cmd), "syscfg get wireless.ath%d.MapBSSType", apIndex);
	        ret = _syscmd(cmd, buf, sizeof(buf));
	        if ((ret != 0) && (strlen(buf) == 0)) {
	            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
          }

	        if(atoi(buf) == MAP_BSS_TYPE_TEARDOWN)
	        {
	            return RETURN_OK;
	        }

	        snprintf(cmd, sizeof(cmd), "wpa_cli -g /var/run/hostapd/global raw ADD "
	            "bss_config=%s%d:%s", AP_PREFIX, apIndex, hostapd_file);
	        ret = _syscmd(cmd, buf, sizeof(buf));
	        if(ret == RETURN_ERR)
	        {
	            wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	            return RETURN_ERR;
	        }
	    }
	}
	else
	{
	    //syscfg entries for mld-name and the mld-mac-address are being fetched and creating MLO vap
	    snprintf(cmd, sizeof(cmd), "syscfg get mlo-%s%d-mld", AP_PREFIX, apIndex);
	    _syscmd(cmd, mld_name, sizeof(mld_name));
	    mld_name[strcspn(mld_name, "\n")] = '\0';

	    snprintf(cmd, sizeof(cmd), "syscfg get mlo-%s-mac", mld_name);
	    _syscmd(cmd, mld_mac, sizeof(mld_mac));
	    mld_mac[strcspn(mld_mac, "\n")] = '\0';

	    qca_createMLD(mld_name, mld_mac);
	    snprintf(cmd, sizeof(cmd), "iw phy phy%d interface add %s%d type %s mld_addr %s", radioIndex+1, AP_PREFIX, apIndex, AP_MODE, mld_mac);
	    ret = _syscmd(cmd, buf, sizeof(buf));
	    if(ret == RETURN_ERR)
	    {
	        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
	        return RETURN_ERR;
	    }
	    
            snprintf(cmd, sizeof(cmd), "syscfg get mlo-%s-vap_ids", mld_name);
            _syscmd(cmd, buf, sizeof(buf));
            buf[strcspn(buf, "\n")] = '\0';

            token = strtok_r(buf, " ", &vap_ids);
            while(token != NULL)
            {
	        vap_id = atoi(token);
	        qca_handle_mlo_mac(vap_id, apIndex);
	        qca_hostapdRaw_Rem_Add(vap_id);
	        token = strtok_r(NULL, " ", &vap_ids);
	        system(cmd);
            }
	    snprintf(cmd,sizeof(cmd),"brctl addif brlan0 %s", mld_name);
	    system(cmd);
	}//else

#if 0
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, 0, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE, &phymode, len)) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "Inside %s:%d send error\n",__func__, __LINE__);
		return RETURN_ERR;
	}
#endif

	/*Enabling ap_bridge for all vaps for intra bss packet transfer*/
	snprintf(cmd, sizeof(cmd), "cfg80211tool %s%d ap_bridge 1", AP_PREFIX, apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if(ret == RETURN_ERR)
	{
	        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

static INT qca_prepareHostapdConf(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char def_hostapd_file[MAX_BUF_SIZE], hostapd_file[MAX_BUF_SIZE];
    char buf[MAX_BUF_SIZE] = {0};
    char ctrl_interface[MAX_BUF_SIZE], def_ssid[MAX_BUF_SIZE];
    char def_mode[MAX_BUF_SIZE];
    int ret; int radioIndex = -1;
    int radio_enabled = 0;
    int i = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    def_hostapd_file[0] = '\0';
    snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf",
             DEFAULT_HOSTAPD_AP_CONF, apIndex);

    if (apIndex < MIN_ADDITIONAL_VAP_IDX)
    {
        if(( access(def_hostapd_file, F_OK) != -1 ))
        {
            wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: Default file %s is present!!\n", __func__,
                            def_hostapd_file);
        }
        else
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not present!!\n", __func__,
                            def_hostapd_file);
            return RETURN_ERR;
        }
    }

    hostapd_file[0] = '\0';
    snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF,
             apIndex);

    if( access(hostapd_file, F_OK) != -1 )
    {
        wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: %s file allready exits!!\n", __func__,
                        hostapd_file);
#if defined (_PLATFORM_IPQ53xx)

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd,sizeof(cmd),"sed -i '/bridge/d' %s",hostapd_file);
        system(cmd);

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd,sizeof(cmd),"sed -i '/multi_ap/d' %s",hostapd_file);
        system(cmd);

        memset(cmd,0,sizeof(cmd));
        memset(buf,0,sizeof(buf));

        for (i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
                if (VAP_RADIO_2G[i] == apIndex) {
                        if (wifi_radios.radio_2g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
                else if (VAP_RADIO_5G[i] == apIndex) {
                        if (wifi_radios.radio_5g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
                else if (VAP_RADIO_6G[i] == apIndex) {
                        if (wifi_radios.radio_6g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
        }

        return RETURN_OK;
#endif
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: %s file does not exits. Preparing from %s "
                        "file\n",__func__, hostapd_file, def_hostapd_file);
        snprintf(cmd, sizeof(cmd), "cp %s %s", def_hostapd_file, hostapd_file);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd,sizeof(cmd),"sed -i '/bridge/d' %s",hostapd_file);
        system(cmd);

        memset(cmd,0,sizeof(cmd));
        memset(buf,0,sizeof(buf));

        for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
                if (VAP_RADIO_2G[i] == apIndex) {
                        if (wifi_radios.radio_2g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
                else if (VAP_RADIO_5G[i] == apIndex) {
                        if (wifi_radios.radio_5g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
                else if (VAP_RADIO_6G[i] == apIndex) {
                        if (wifi_radios.radio_6g_enabled) {
                                snprintf(cmd, sizeof(cmd),"echo \"bridge=%s\" >> %s",PRIMARY_BRIDGE,hostapd_file);
                                system(cmd);
                        }
                }
        }

        memset(cmd, 0, sizeof(cmd));

#if defined (_PLATFORM_IPQ807x) || defined (_PLATFORM_IPQ53xx)
        ret = wifi_getApRadioIndex(apIndex, &radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        snprintf(ctrl_interface, sizeof(ctrl_interface), "\/var\/run\/hostapd-wifi%d", radioIndex);
        snprintf(cmd,sizeof(cmd),"sed -i \"s~^ctrl_interface=.*~ctrl_interface=%s~\" %s",ctrl_interface,hostapd_file);
        system(cmd);
#endif

    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_copyDefConfigFromSyscfg()
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char def_file[MAX_BUF_SIZE] = "/tmp/def_file.txt";
    char syscfg[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    snprintf(cmd,sizeof(cmd),"cat /rom/etc/utopia/system_defaults  | sed 's/[$,]//g; s/=/ /g' | grep nl80211 > %s",
             def_file);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    FILE *fp = fopen(def_file, "r");
    if(fp == NULL)
    {
       return RETURN_ERR;
    }

    while( fgets(syscfg, sizeof(syscfg) , fp) != NULL )
    {
        snprintf(cmd,sizeof(cmd),"syscfg set %s",
                 syscfg);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
             fclose(fp);
             snprintf(cmd,sizeof(cmd),"rm -rf /tmp/def_file.txt",
                      cmd);
             ret = _syscmd(cmd, buf, sizeof(buf));
             if ((ret != 0) && (strlen(buf) == 0))
             {
                  return RETURN_ERR;
             }
            return RETURN_ERR;
        }
    }

    fclose(fp);

    snprintf(cmd,sizeof(cmd),"rm -rf /tmp/def_file.txt",
             cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
         return RETURN_ERR;
    }


    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_setDefaultPpeVpMode(int radioIndex, char* ppe_value)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0, j = 0;
	int apIndex = 0, be_enabled = 0;
	char def_hostapd_file[MAX_BUF_SIZE];
	int array[MAX_VAP_PER_RADIO_INTERFACES];

	//radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex); at default qca index

	if(radioIndex == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid radioIndex error");
		return RETURN_ERR;
	}

	if (radioIndex == wifi_radios.index_2g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_2G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_2G[i];
			j++;
		}
	}
	else if(radioIndex == wifi_radios.index_6g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_6G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_6G[i];
			j++;
		}
	}
	else if(radioIndex == wifi_radios.index_5g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_5G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_5G[i];
			j++;
		}
	}
	else
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid radioIndex to create interface in function %s: %d\n", __func__, __LINE__);

	for (int i = 0; i < j; i++)
	{
		apIndex = array[i];
		memset(cmd,0,sizeof(cmd));
		if(!isValidAPIndex(apIndex)){
			snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
			_syscmd(cmd, buf, sizeof(buf));
			buf[strcspn(buf, "\n")] = '\0';
			be_enabled = atoi(buf);
			if(!be_enabled)
			{
			    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d  wlanmode ap ppe_vp %s -cfg80211", AP_PREFIX, apIndex, RADIO_PREFIX, radioIndex, ppe_value);
			    ret = _syscmd(cmd, buf, sizeof(buf));
			    if ((ret != 0) && (strlen(buf) == 0))
			    {
			    	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing wlanconfig command for apIndex - %s%d in function%s : %d\n", AP_PREFIX, apIndex, __func__, __LINE__);
			    	return RETURN_ERR;
			    }
			}
			else
			{
			    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d wlanmode ap -cfg80211", AP_PREFIX, apIndex, RADIO_PREFIX, radioIndex);
			    ret = _syscmd(cmd, buf, sizeof(buf));
			    if ((ret != 0) && (strlen(buf) == 0))
			    {
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing wlanconfig command for apIndex - %s%d in function%s : %d\n", AP_PREFIX, apIndex, __func__, __LINE__);
				return RETURN_ERR;
			    }
			}
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"%s function got executed Successfully\n", __func__);
	return 0;

}

int wifi_getPpeVpMode(int radioIndex, char *ppe_value)
{
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        int ret = 0;

        radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

        if(radioIndex == RETURN_ERR)
        {
                return RETURN_ERR;
        }

	memset(cmd,0,sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "syscfg get wifi%d-ppe_vp", radioIndex);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                return RETURN_ERR;
	}
	memset(ppe_value, 0 , sizeof(ppe_value));
	strlcpy(ppe_value, buf, strlen(buf));
	wifi_hal_dbg_print(WIFI_HAL_DBG,"ppe_value is %s in function %s", ppe_value, __func__);

}

int wifi_setPpeVpMode(int radioIndex, char* ppe_value)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0, j = 0;
	char conf_file[MAX_CONF_SIZE] = {0};
	int apIndex = 0;
	int index = 0;
	char def_hostapd_file[MAX_BUF_SIZE];
	int array[MAX_VAP_PER_RADIO_INTERFACES];

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	memset(cmd,0,sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "syscfg get wifi%d-ppe_vp", radioIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		return RETURN_ERR;
	}

	char ppe_vp_from_syscfg[MAX_BUF_SIZE];
	memset(ppe_vp_from_syscfg, 0 , sizeof(ppe_vp_from_syscfg));
	strlcpy(ppe_vp_from_syscfg, buf, strlen(buf));
	if (!strcmp(ppe_value,ppe_vp_from_syscfg))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Incoming PPE Value is equal to default, Nothing to be done%s : %d\n", __func__, __LINE__);
		return 0;
	}

	if (radioIndex == wifi_radios.index_2g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_2G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_2G[i];
			j++;
		}
	}
	else if(radioIndex == wifi_radios.index_6g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_6G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_6G[i];
			j++;
		}

	}
	else if(radioIndex == wifi_radios.index_5g)
	{
		for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES ; i++)
		{
			apIndex = VAP_RADIO_5G[i];
			snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, apIndex);
			if(( access(def_hostapd_file, F_OK) == -1 ))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Default file %s is not there!\n", __func__,
						def_hostapd_file);
				continue;
			}
			array[j] = VAP_RADIO_5G[i];
			j++;
		}
	}
	else
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid radioIndex to create interface in function %s: %d", __func__, __LINE__);

	for (int i = 0; i < j; i++)
	{
		apIndex = array[i];
		memset(cmd,0,sizeof(cmd));
                if(isValidAPIndex(apIndex)){
			snprintf(cmd,sizeof(cmd),"wlanconfig %s%d destroy", AP_PREFIX, apIndex);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing wlanconfig destroy for apIndex - %s%d in function%s : %d\n", AP_PREFIX, apIndex, __func__, __LINE__);
				return RETURN_ERR;
			}
		}

		memset(cmd,0,sizeof(cmd));

		if(!isValidAPIndex(apIndex)){
			snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d  wlanmode ap ppe_vp %s -cfg80211", AP_PREFIX, apIndex, RADIO_PREFIX, radioIndex, ppe_value);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing wlanconfig command for apIndex - %s%d in function%s : %d\n", AP_PREFIX, apIndex, __func__, __LINE__);
				return RETURN_ERR;
			}
		}
		ret = qca_prepareHostapdConf(apIndex);
		if(ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error preparing Hostapd Conf for "
					"Interface : %s%d\n", __func__, AP_PREFIX, apIndex);
		}

		ret = qca_addInterface(apIndex);
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		if (!g_reload_oneshot) {
			if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
			{
				return RETURN_ERR;
			}
		}

		memset(cmd,0,sizeof(cmd));

		snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-ppe_vp %s", radioIndex, ppe_value);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			return RETURN_ERR;
		}

		ret = _syscmd("syscfg commit", buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"%s function got executed Successfully\n", __func__);
	return 0;

}
int wifi_init()
{
    int apIndex = 0;
    int radioIndex;
    BOOL ssid_advertisement_enable;
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char def_mode[MAX_BUF_SIZE] = {0};
    char phymode[MAX_BUF_SIZE] = {0};
    int ret = 0, len = 0;
    g_test++;

    if (qca_nl_drv_ctx.g_cfg80211_ctx == NULL) {
        if (qca_nl_cfg80211_init() == 0) {
            wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d qca_nl_init_success \n", __func__,  __LINE__);
	    qca_getRadiosIndex();
        } else {
            wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Error: qca_nl80211_init failure \n", __func__,  __LINE__);
            return -1;
        }
    }

    if (qca_nl_drv_ctx.qca_nl_sockfd < 0) {
        wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d inside sockfd as %d \n", __func__,  __LINE__, qca_nl_drv_ctx.qca_nl_sockfd);
        if (qca_nl_driver_event_framework() == 0) {
            wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d qca_nl_driver_event_framework success \n", __func__,  __LINE__);
        } else {
            wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Error: qca_nl_driver_event_framework failure \n", __func__,  __LINE__);
            return -1;
        }
    }
        snprintf(cmd, sizeof(cmd), "syscfg get wifi%d-ppe_vp", radioIndex);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                return RETURN_ERR;
        }

        char ppe_vp_from_syscfg [MAX_BUF_SIZE] = {0};
        memset(ppe_vp_from_syscfg, 0 , sizeof(ppe_vp_from_syscfg));
	strlcpy(ppe_vp_from_syscfg, buf, strlen(buf));
	for (radioIndex = 0; radioIndex < MAX_NUM_RADIOS; radioIndex ++)
        {
                ret = qca_setDefaultPpeVpMode(radioIndex, ppe_vp_from_syscfg);
                if (ret == RETURN_ERR)
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_setDefaultPpeVpMode returned error in function %s:%d", __func__, __LINE__);
                        return 0;
                }
        }
    for(apIndex = 0; apIndex < MAX_INTERFACES; apIndex++)
    {
	 ret = qca_prepareHostapdConf(apIndex);
        if(ret == RETURN_ERR)
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error preparing Hostapd Conf for "
                    "Interface : %s%d\n", __func__, AP_PREFIX, apIndex);
            continue;
        }

	if (!isValidAPIndex(apIndex)) {

		ret = qca_addInterface(apIndex);
		if(ret == RETURN_ERR)
		{
			continue;
			//return RETURN_ERR;
		}

		ret = qca_mapbsstype_status(apIndex);
		if ( (ret != MAP_BSS_TYPE_TEARDOWN ) || (ret != RETURN_ERR )) { // MESH skip bringing up of teardown vaps
			ret = wifi_setApEnable(apIndex, TRUE);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
		}
	}
#if 0
        if(apIndex == HOME_2G || apIndex == HOME_5G )
        {
            ssid_advertisement_enable = FALSE;
	    wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d SSID Ad: %d apIndex: %d\n", __func__,  __LINE__, ssid_advertisement_enable, apIndex);
        }
        else
        {
            ssid_advertisement_enable = TRUE;
	    wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d SSID Ad: %d apIndex: %d\n", __func__,  __LINE__, ssid_advertisement_enable, apIndex);
        }

        ret = wifi_setApSsidAdvertisementEnable(apIndex,
                ssid_advertisement_enable);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
#endif
#if 0
        if(qca_applyWiFiConfigFromSyscfg(apIndex) == RETURN_ERR)
        {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: config for Interface : %s%d is not "
                    "present, or apply error\n", __func__, AP_PREFIX,
                    apIndex);
        }
	if(apIndex < 16)
	{
	   system("sleep 1");
	}
#endif
    }
#if 0
    for(radioIndex = 0 ; radioIndex < MAX_NUM_RADIOS ; radioIndex ++)
    {
        ret = qca_applSyscfgforradio(radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
	}

    }

  for (radioIndex = 0; radioIndex < MAX_NUM_RADIOS; radioIndex ++)
        {
	    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
	    if(radioIndex == RETURN_ERR)
	    {
		return RETURN_ERR;
	    }

            apIndex = qca_getDefaultApIndex(radioIndex);
	        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-phyMode-%s%d-mode", AP_PREFIX,apIndex);
    	    ret = _syscmd(cmd, def_mode, sizeof(def_mode));
    	    if(ret == RETURN_ERR)
    	    {
                 wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d\n",__func__, __LINE__);
    	    }

    	    if(def_mode[0] == '\0')
    	    {
        	 wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: default mode not found in syscfg for the "
                  	      "Interface %s%d\n", __func__, AP_PREFIX, apIndex);
    	    }

    	    sscanf(def_mode, "%s", phymode);
            len = strlen(phymode) + 1;
    	    phymode[strlen(phymode)+1] = '\0';

    	    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, phymode);
    	    ret = _syscmd(cmd, buf, sizeof(buf));

            if (ret == RETURN_ERR)
             {
                   wifi_hal_dbg_print(WIFI_HAL_ERR,"Error setting Operating standard set for radio%d Func:%s Line:%d",radioIndex, __func__, __LINE__);
             }
        }
#endif

    snprintf(cmd,sizeof(cmd),"rm -rf /tmp/temp_file.txt",
            cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    memset(cmd,0,sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"rm -rf /tmp/temp_file2.txt",
            cmd);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d ", __func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApWmmEnable(INT apIndex, BOOL enable)
{
    char option[MAX_BUF_SIZE] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    params.name = "wmm_enabled";
    params.value = enable?"1":"0";

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
       	 	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApWmmEnable(int apIndex, unsigned char *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "wmm_enabled", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApWmmUapsdEnable(int apIndex, unsigned char enable)
{
    char option[MAX_BUF_SIZE]={'\0'};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    params.name = "uapsd_advertisement_enabled";
    params.value = enable?"1":"0";

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
       		return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApWmmUapsdEnable(int apIndex, unsigned char *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "uapsd_advertisement_enabled", buf,
                          sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApMaxAssociatedDevices(INT apIndex, unsigned int number)
{
    char option[MAX_BUF_SIZE]={'\0'};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%u\n",__func__, __LINE__,
                       apIndex,number);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(option,sizeof(option), "%u", number);
    params.name = "max_num_sta";
    params.value = option;

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApMaxAssociatedDevices(int apIndex, unsigned int *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!output)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "max_num_sta", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSecurityMFPConfig(int apIndex, char *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[32] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "ieee80211w", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strncmp(buf,"1",1) == 0)
    {
        snprintf(output_string,9,"Optional");
    }
    else if(strncmp(buf,"0",1) == 0)
    {
        snprintf(output_string,9,"Disabled");
    }
    else if(strncmp(buf,"2",1) == 0)
    {
        snprintf(output_string,9,"Required");
    }
    else
    {
        snprintf(output_string,9,"Disabled");
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApName(int apIndex, char *output_string)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(output_string, 16, "%s%d", AP_PREFIX, apIndex);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApNumDevicesAssociated(int apIndex, unsigned long *output_ulong)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!output_ulong)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d list sta | grep -v HTCAP | cut -d' ' -f1 | grep -v -e '^[[:space:]]*$' | wc -l",
             AP_PREFIX, apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    sscanf(buf,"%lu", output_ulong);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSsidAdvertisementEnable(int apIndex, unsigned char *output_bool)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_bool == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "ignore_broadcast_ssid", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }
    *output_bool = !(atoi(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApRtsThreshold(INT apIndex, unsigned int  threshold)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%u\n", __func__, __LINE__,
			apIndex, threshold);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "iwconfig %s%d rts %u", AP_PREFIX, apIndex,
             threshold);

        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
               return RETURN_ERR;
        }

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-he_rtsthrshld %u",
			AP_PREFIX, apIndex, threshold);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioTransmitPower(int radioIndex, unsigned long TransmitPower) 
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int tx_pwr = 0, percentage = 0;
    int apIndex = 0;
    int ret = 0;
    ULONG currTransmitPower = 0;

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    apIndex = qca_getDefaultApIndex(radioIndex);
    if (radioIndex == RETURN_ERR) {
            return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.txpercent", radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    currTransmitPower = strtoul(buf, NULL, 10);
    if(currTransmitPower == TransmitPower)
    {
        wifi_hal_dbg_print(WIFI_HAL_DBG,"%s TransmitPower is already %ld for vap:%d\n",__func__, TransmitPower, apIndex);
        return RETURN_OK;
    }

    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "iwconfig %s%d txpower 30", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));

    memset(buf, 0, sizeof(buf));
    memset(cmd, 0, sizeof(cmd));

    sleep(1);
    snprintf(cmd, sizeof(cmd), "iwlist %s%d txpower | tail -n3 |  head -n1 | awk '{print $1}'",
             AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    g_max_pwr = atoi(buf);

    memset(buf, 0, sizeof(buf));
    percentage = (int)TransmitPower;
    if (percentage == 50) {
            tx_pwr = g_max_pwr - 3;
    } else if (percentage == 0) {
            tx_pwr = 0;
    } else if (percentage == 25) {
            tx_pwr = g_max_pwr - 6;
    } else if (percentage == 12) {
            tx_pwr = g_max_pwr - 9;
    } else if (percentage == 6) {
            tx_pwr = g_max_pwr - 12;
    } else if (percentage == 100) {
            tx_pwr = g_max_pwr - 0;
    } else {
	    tx_pwr = g_max_pwr;
    }

    snprintf(cmd, sizeof(cmd), "iwconfig %s%d txpower %ld", AP_PREFIX, apIndex,
             tx_pwr);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0)) {
            return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "syscfg set g_max_pwr_%d %d", radioIndex, g_max_pwr);
    _syscmd(cmd, buf, sizeof(buf));

    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "syscfg set wireless.wifi%d.txpercent %d", radioIndex, percentage);
    _syscmd(cmd, buf, sizeof(buf));

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0)) {
            return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
    return RETURN_OK;
}

//================== END OF SPRINT-5 APIs ================================

//================== SPRINT-6 APIs =======================================

INT wifi_getApBeaconRate(INT apIndex, char *output_BeaconRate)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int res = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			apIndex);

	if (output_BeaconRate == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);
	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_BEACON_RATE_FOR_VAP, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &res, sizeof(res))) < 0) {
		return RETURN_ERR;
	}
	snprintf(output_BeaconRate, sizeof(output_BeaconRate), "%d", res);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setApBeaconRate(INT apIndex, char *sBeaconRate)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int appliedBeaconRate;
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,sBeaconRate);

	if(sBeaconRate == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	if(strstr(sBeaconRate, "Mbps") != NULL) {
                appliedBeaconRate = atoi(sBeaconRate)*1000;
        } else {
                appliedBeaconRate = atoi(sBeaconRate);
        }

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_BEACON_RATE_FOR_VAP, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &appliedBeaconRate, sizeof(appliedBeaconRate))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-set_bcn_rate %d",
			AP_PREFIX, apIndex, appliedBeaconRate);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioAMSDUEnable(int radioIndex, BOOL *output_bool)
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;
	int get_amsdu = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ENABLE_AMSDU;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf( buf, sizeof(buf), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_amsdu, sizeof(get_amsdu))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Radiomode:get_amsdu : %d failed\n", __func__, __LINE__, get_amsdu);
		return RETURN_ERR;
	}

	*output_bool = get_amsdu;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioAMSDUEnable(INT radioIndex, BOOL amsduEnable)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ENABLE_AMSDU;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__, radioIndex, amsduEnable);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR) {
        return RETURN_ERR;
    }

    snprintf(buf, sizeof(buf),"%s%d", RADIO_PREFIX, radioIndex);

    if(ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param,
                QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &amsduEnable, sizeof(amsduEnable)) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioAMSDUEnable : %d failed \n", __func__, __LINE__, amsduEnable);
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg set nl80211-radio-%s%d-enable_amsdu %d", RADIO_PREFIX, radioIndex, amsduEnable);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApManagementFramePowerControl(int apIndex, int *output_dBm)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int res = 0x80;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			apIndex);

	if (!output_dBm)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d",AP_PREFIX,apIndex);

	if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_TXPOW_MGMT,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &res, sizeof(res))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_getApManagementFramePowerControl : %d failed \n", __func__, __LINE__, res);
		return RETURN_ERR;
	}
	*output_dBm =  res;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setApManagementFramePowerControl(INT apIndex, INT dBm)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	uint8_t fstype = 0x80;
        int val[3];
        val[1] = fstype;
        val[0] = dBm;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			apIndex,dBm);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d",AP_PREFIX,apIndex);

	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_TXPOW_MGMT,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &val[1], val[0])) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApManagementFramePowerControl : %d failed", __func__, __LINE__, val[0]);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-s_txpow_mgmt-0x80"
			"%d", AP_PREFIX, apIndex, dBm);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setApMacAddressControlMode(INT apIndex, INT filterMode)
{
    char fmode[2]={'\0'};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex,filterMode);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(fmode, sizeof(fmode), "%d", filterMode);
    params.name = "macaddr_acl";
    params.value = fmode;

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }
    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApWpsEnrolleePin(int apIndex, char *pin)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char ctrl_interface[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    BOOL enable;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,pin);

    if(pin == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApEnable(apIndex, &enable);
    if (ret == RETURN_ERR || enable == FALSE)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"AP is not Enabled \n");
        return RETURN_ERR;
    }

    ret = wifi_getApWpsEnable(apIndex, &enable);
    if (ret == RETURN_ERR || enable == FALSE)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"WPS is not Enabled \n");
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
                          sizeof(ctrl_interface));

    snprintf(cmd, sizeof(cmd), "hostapd_cli -p%s -i%s%d wps_pin any %s",
            ctrl_interface, AP_PREFIX, apIndex, pin);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret != 0)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getRadioTransmitPower(INT radioIndex, ULONG *output_ulong)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int txpower = 0;
    int apIndex = 0, current_power = 0;
    float ftxpower;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s:%d:%d\n", __func__, __LINE__, radioIndex);

    if (!output_ulong) {
        return RETURN_ERR;
    }

    ret = isValidRadioIndex(radioIndex);
    if (ret != TRUE) {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(cmd, sizeof(cmd), "iw dev | grep -i %s%d -B4 | grep -i txpower ",
             AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != RETURN_OK) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }
    sscanf(buf, " %*s %f dBm", &ftxpower);
    txpower = (int)ftxpower;

    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"syscfg get g_max_pwr_%d",radioIndex);
    _syscmd(cmd, buf, sizeof(buf));
    g_max_pwr = atoi(buf);

    current_power = g_max_pwr - txpower;

    if (current_power == 3)
        *output_ulong = 50;
    else if (current_power == 6)
        *output_ulong = 25;
    else if (current_power == 9)
        *output_ulong = 12;
    else if (current_power == 12)
        *output_ulong = 6;
    else if (current_power == 0)
        *output_ulong = 100;
    else
	*output_ulong = 100;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

void getRadioType(int radioIndex, char *radio)
{
    if(radioIndex == wifi_radios.index_2g)
    {
       strlcpy(radio, "2G", sizeof(radio));
    }

    else if(radioIndex == wifi_radios.index_5g)
    {
       strlcpy(radio, "5G", sizeof(radio));
    }

    else if(radioIndex == wifi_radios.index_6g)
    {
       strlcpy(radio, "6G", sizeof(radio));
    }
}

int wifi_getRadioPercentageTransmitPower(int radioIndex,
                                         unsigned long *output_ulong) {
    ULONG Power = 0;
    float Result;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s:%d:%d\n", __func__, __LINE__,
                       radioIndex);

    if (!output_ulong) {
        return RETURN_ERR;
    }

    if (wifi_getRadioTransmitPower(radioIndex, &Power) == RETURN_ERR) {
        return RETURN_ERR;
    }

    Result = Power;
    *output_ulong = (unsigned long)Result;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__,
                       __LINE__);
    return RETURN_OK;
}

void
wifi_apDeAuthEvent_callback_register(wifi_apDeAuthEvent_callback callback_proc)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    qca_nl_drv_ctx.qca_driver_events.sta_ev.deauth_cb = callback_proc;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
}

int wifi_setApWpsButtonPush(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char ctrl_interface[MAX_BUF_SIZE] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    int ret = 0;
    BOOL enable;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApEnable(apIndex, &enable);
    if (ret == RETURN_ERR || enable == FALSE)
    {
        return RETURN_ERR;
    }

    ret = wifi_getApWpsEnable(apIndex, &enable);
    if (ret == RETURN_ERR || enable == FALSE)
    {
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
                          sizeof(ctrl_interface));
    if(ret == RETURN_ERR)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error reading 'ctrl_interface' param "
                           "from %s", conf_file);
	return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "hostapd_cli -p%s -i%s%d wps_pbc",
             ctrl_interface, AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret != 0)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int isValidAPVlanID(int vlanId)
{
    if(vlanId >= 0 && vlanId <= 4095)
        return 1;
    else
        return 0;
}

INT wifi_setApVlanID(INT apIndex, INT vlanId)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	char conf_file[MAX_CONF_SIZE] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			apIndex,vlanId);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	if(!isValidAPVlanID(vlanId))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP VlanID value \n");
		return RETURN_ERR;
	}

#if 0   //eliminate multiple driver calls to reload in applysetting
	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_ATH_SUPPORT_VLAN, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,
					&vlanId, sizeof(vlanId))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd,sizeof(cmd), "syscfg set nl80211-vap-%s%d-vlan_tag 1",
			AP_PREFIX,apIndex);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd,sizeof(cmd), "vconfig add %s%d %d",AP_PREFIX,apIndex,vlanId);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
        snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);
        if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
        {
            return RETURN_ERR;
        }

		return RETURN_ERR;
	}

	snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);
	if (!g_reload_oneshot){
		if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
		{
			return RETURN_ERR;
		}
	}

#endif
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;

}

INT wifi_setRadioAutoBlockAckEnable (INT radioIndex, BOOL enable)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int apIndex = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       radioIndex,enable);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf( buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_SETADDBAOPER,
QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d wifi_setRadioAutoBlockAckEnable : %d failed \n", __func__,  __LINE__, enable);
        return RETURN_ERR;
    }

    memset(buf, 0, sizeof(buf));
    snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-setaddbaoper %d", AP_PREFIX, apIndex, enable);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioStatsEnable (int radioIndex, unsigned char *output_enable)
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int stats_enable = 0;
	int param = OL_SPECIAL_PARAM_SHIFT | OL_SPECIAL_PARAM_ENABLE_OL_STATS;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_enable == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	snprintf(buf, sizeof(buf), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &stats_enable, sizeof(stats_enable))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d get RadioStatsEnable:value : %d failed \n", __func__,  __LINE__, stats_enable);
		return RETURN_ERR;
	}

	*output_enable =  stats_enable;
	wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d get value : %d success \n", __func__,  __LINE__, stats_enable);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioObssCoexistenceEnable(INT apIndex, BOOL enable)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	char conf_file[MAX_CONF_SIZE] = {0};
	char output[10] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n", __func__, __LINE__, apIndex, enable);
	snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);
	qca_FileParamRead(conf_file,"punct_bitmap",output,sizeof(output));
	if(((strncmp(output, "0xffff", 6)) == 0) || ((strncmp(output, "0x0000", 6)) == 0 ) || (strlen(output) == 0))
	{
		if(!isValidAPIndex(apIndex)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
			return RETURN_ERR;
		}

		snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

		if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_COEXT_DISABLE,
						QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioObssCoexistenceEnable : %d failed \n",__func__,__LINE__,enable);
			return RETURN_ERR;
		}

		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-disablecoext %d", AP_PREFIX, apIndex, enable);

		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			return RETURN_ERR;
		}

		ret = _syscmd("syscfg commit", buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			return RETURN_ERR;
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioCtsProtectionEnable(INT apIndex,BOOL enable)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf( buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_PROTMODE,
QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d wifi_setRadioCtsProtectionEnable : %d failed \n", __func__,  __LINE__, enable);
        return RETURN_ERR;
    }

    memset(buf, 0, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-protmode %d", AP_PREFIX, apIndex, enable);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int
wifi_getRadioChannelStats(int radioIndex,
                          wifi_channelStats_t *input_output_channelStats_array,
                          int array_size)
{
    char tmp[100] = {0};
    char *p, *saveptr = NULL, *output=NULL;
    wifi_channelStats_t *stats;
    int res, i= 0,j = 0;
    char cmd[MAX_CMD_SIZE] = {0};
    char cmd2[MAX_CMD_SIZE] = {0};
    char cmd3[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ch_Num,ch_Noise,Radar,maxrssi,nf,radar,chaUti,chTotal,busy;
    int ch_counter=14,MIN_BSS_COUNT=11;
    unsigned long busytx,busyrx,busyself,busyext;
    int apIndex = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex=qca_getDefaultApIndex(radioIndex);

    if(!input_output_channelStats_array)
    {

        return RETURN_ERR;
    }

    ch_counter= (input_output_channelStats_array->ch_number)+ch_counter;
    snprintf(cmd2, sizeof(cmd2), "wifitool %s%d acsreport > /tmp/acsreport.txt",
             AP_PREFIX,apIndex);
    _syscmd(cmd2, buf, sizeof(buf));

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $1}'F| awk 'NR<2'|sed '/^function /b;s/[()]//g'",
             ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    ch_Num = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_number= ch_Num;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $5}'F| awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    maxrssi = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_max_80211_rssi= maxrssi;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt|awk 'NR>%d'|awk "
             "'{print $6}'F| awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    nf = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_noise= nf;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $20}'F|awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    radar = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_radar_noise= radar;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $21}'F|awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    chaUti = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization= chaUti;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt|awk 'NR>%d'|awk "
             "'{print $22}'F|awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    chTotal = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_total= chTotal;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $23}'F|awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    busy = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_busy = busy;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $24}'F|awk 'NR<2'", ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    busytx = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_busy_tx= busytx;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $25}'F|awk 'NR<2'", ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    busyrx = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_busy_rx= busyrx;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $26}'F|awk 'NR<2'",ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    busyself = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_busy_self= busyself;

    snprintf(cmd, sizeof(cmd), "cat /tmp/acsreport.txt |awk 'NR>%d'|awk "
             "'{print $27}'F|awk 'NR<2'", ch_counter);
    _syscmd(cmd, buf, sizeof(buf));
    busyext = strtol(buf, (char **)NULL, 10);
    input_output_channelStats_array->ch_utilization_busy_ext= busyext;

    snprintf(cmd3, sizeof(cmd3), "rm /tmp/acsreport.txt");
    _syscmd(cmd3, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApScanFilter(int apIndex, int mode, char *essid)
{
    return RETURN_ERR;
}

INT wifi_setClientDetailedStatisticsEnable(INT radioIndex, BOOL enable)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__, radioIndex, enable);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR) {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_ENABLE_OL_STATS, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d wifi_setClientDetailedStatisticsEnable : %d faild \n", __func__, __LINE__, enable);
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-enable_ol_stats %d", AP_PREFIX, apIndex, enable);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0)) {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_resetApVlanCfg(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char vlan_name[MAX_BUF_SIZE] = {0};
    int  ret, vlan_name_len, vlan_id;
    FILE *fp;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "ifconfig -a | awk '/%s%d[.]/ {print $1}' > "
             "/tmp/vlan.txt",AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    fp = fopen("/tmp/vlan.txt", "r");
    if(fp == NULL)
    {
        return RETURN_OK;
    }

    while(fgets(vlan_name, sizeof(vlan_name), fp) != NULL)
    {
        snprintf(cmd, sizeof(cmd), "vconfig rem %s", vlan_name);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret == RETURN_ERR)
        {
            fclose(fp);
            return RETURN_ERR;
        }
	vlan_id = atoi(strstr(vlan_name, ".") + 1);
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd,sizeof(cmd), "vconfig add %s%d %d",
                 AP_PREFIX, apIndex, vlan_id);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
             fclose(fp);
             return RETURN_ERR;
        }
    }
    fclose(fp);
    wifi_hal_dbg_print("RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getApRtsThresholdSupported(INT apIndex, BOOL *output_bool)
{
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    int rts_threshold;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s:%d:%d\n", __func__, __LINE__, apIndex);

    if (output_bool == NULL) {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex)) {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "Invalid AP Index value \n");
        return RETURN_ERR;
    }

    snprintf(buf, sizeof(buf),"%s%d", AP_PREFIX, apIndex);

    if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_HE_RTSTHRSHLD,
                    QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &rts_threshold, sizeof(rts_threshold))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d wifi_getApRtsThresholdSupported : %d failed\n", __func__, __LINE__, rts_threshold);
        return RETURN_ERR;
    }
    *output_bool = rts_threshold;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
    return RETURN_OK;
}

int wifi_getDownStreamGroupAddress(int apIndex, BOOL *disabled)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!disabled)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    int i = 0;
    memset(buf,0,sizeof(buf));
    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
    if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_DGAF_DISABLE, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &i, sizeof(i))) < 0) {
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Failed : %d\n",__func__, __LINE__, i);
        return RETURN_ERR;
    }
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success command output : %d\n",__func__, __LINE__, i);

    *disabled = i;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

//================== END OF SPRINT-6 APIs ================================

//================== SPRINT-7 APIs =======================================

INT wifi_setRadioDfsEnable(INT radioIndex, BOOL enabled)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	char CountryCode[MAX_BUF_SIZE] = {0};
	int param_bdfslist = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_DISABLE_DFS;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			radioIndex,enabled);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	if (enabled == FALSE)
		enabled = TRUE;
	else
		enabled = FALSE;

	snprintf(cmd, sizeof(cmd),"%s%d", RADIO_PREFIX, radioIndex);

	if (ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param_bdfslist,
				QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enabled, sizeof(enabled)) < 0)
	{
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-radio-%s%d-blockdfslist %d",
			RADIO_PREFIX, radioIndex, enabled);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	ret = wifi_getRadioCountryCode(radioIndex,CountryCode);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	ret = wifi_setRadioCountryCode(radioIndex,CountryCode);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioFragmentationThreshold(int apIndex, unsigned int threshold)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%u\n",__func__, __LINE__,
                       apIndex,threshold);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "iwconfig %s%d frag %u", AP_PREFIX, apIndex,
             threshold);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
         return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg set iwconfig-%s%d-frag %u", AP_PREFIX,
             apIndex, threshold);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
         return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setRadioSTBCEnable(INT radioIndex, BOOL STBC_Enable)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			radioIndex,STBC_Enable);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_TX_STBC,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &STBC_Enable, sizeof(STBC_Enable))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioSTBCEnable tx : %d failed\n", __func__, __LINE__,STBC_Enable);
		return RETURN_ERR;
	}

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_RX_STBC,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &STBC_Enable, sizeof(STBC_Enable))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioSTBCEnable rx : %d failed\n", __func__, __LINE__,STBC_Enable);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-tx_stbc %d",
			AP_PREFIX, apIndex, STBC_Enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-rx_stbc %d",
			AP_PREFIX, apIndex, STBC_Enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_getRadioBandUtilization(INT radioIndex, INT *output_percentage)
{
	char cmd[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;
	int g_radio_util = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (!output_percentage)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);
	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_CHAN_UTIL,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &g_radio_util, sizeof(g_radio_util))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Radio band Utilisation: %d failed \n", __func__, __LINE__, g_radio_util);
		return RETURN_ERR;
	}
	*output_percentage = g_radio_util;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}


int wifi_getRadioReverseDirectionGrantSupported(int radioIndex,
                                                BOOL *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;
	int g_rev = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX,apIndex);
	if (ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd,  IEEE80211_PARAM_RDG_ENABLE,
				QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &g_rev, sizeof(g_rev)) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d value: %d failed \n", __func__, __LINE__, g_rev);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d value: %d success \n", __func__, __LINE__, g_rev);

	*output_bool = g_rev;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_getRadioMCS(INT radioIndex, INT *output_int)
{
	char cmd[MAX_BUF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;
	int g_radio_mcs = 0;
	int mode = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (!output_int)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

        snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, apIndex);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret != 0)
        {
                return RETURN_ERR;
        }

        buf[strcspn(buf, "\n")] = '\0';
        for (int i = 0; i < QCA_HAL_IEEE80211_PHYMODE_INVALID; i++) {
            if (strncmp(phymode_strings[i], buf,
                        strlen(buf) + 1) == 0) {
                mode = i;
                break;
            }
        }

	snprintf(cmd, sizeof(cmd), "%s%d",AP_PREFIX,apIndex);
	if ( mode <= QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80 && mode >= QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20){

		if (ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_HE_MCS,
						QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &g_radio_mcs, sizeof(g_radio_mcs)) < 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Radio MCS: %d failed \n", __func__, __LINE__, g_radio_mcs);
				return RETURN_ERR;
			}

	}
	else if ( mode <= QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320 && mode >= QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20 ) {

			if (ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_EHT_MCS,
						QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &g_radio_mcs, sizeof(g_radio_mcs)) < 0)
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Radio MCS: %d failed \n", __func__, __LINE__, g_radio_mcs);
				return RETURN_ERR;
			}

	}
	else if ( mode <=QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20 && mode >= QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80 ) {
	
                        if (ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_VHT_MCS,
                                                QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &g_radio_mcs,sizeof(g_radio_mcs)) < 0)
                        {
                                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Radio MCS: %d failed \n", __func__, __LINE__, g_radio_mcs);
                                return RETURN_ERR;
                        }
	}

	else {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid radio mode, Exiting %s:%d\n",__func__, __LINE__);
			return RETURN_ERR;
	}

	*output_int = g_radio_mcs;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioMCS(INT radioIndex, INT MCS)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex = 0;
    int ret = 0; int mode = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__, radioIndex, MCS);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(MCS < 0 || MCS > 13)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret != 0)
    {
            return RETURN_ERR;
    }

    buf[strcspn(buf, "\n")] = '\0';
    for (int i = 0; i < QCA_HAL_IEEE80211_PHYMODE_INVALID; i++) {
        if (strncmp(phymode_strings[i], buf,
                    strlen(buf) + 1) == 0) {
            mode = i;
            break;
        }
    }
    snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);
    if ( mode <= QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80 && mode >= QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20){

		if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_HE_MCS,
						QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &MCS, sizeof(MCS))) < 0)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioMCS : %d failed\n", __func__,  __LINE__, MCS);
			return RETURN_ERR;
		}
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-he_mcs %d",AP_PREFIX,apIndex,MCS);
    }
    else if ( mode <= QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320 && mode >= QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20 ) {

		 if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_EHT_MCS,
						QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &MCS, sizeof(MCS))) < 0)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioMCS : %d failed\n", __func__,  __LINE__, MCS);
			return RETURN_ERR;
		}
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-eht_mcs %d",AP_PREFIX,apIndex,MCS);
    }
    else if ( mode <=QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80 && mode >= QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20 ) {

                 if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_VHT_MCS,
                                                QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &MCS, sizeof(MCS))) < 0)
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioMCS : %d failed\n", __func__,  __LINE__, MCS);
                        return RETURN_ERR;
                }
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-vht_mcs %d",AP_PREFIX,apIndex,MCS);
   }

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setRadioStatsEnable(INT radioIndex, BOOL enable)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_SPECIAL_PARAM_SHIFT | OL_SPECIAL_PARAM_ENABLE_OL_STATS;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			radioIndex,enable);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",RADIO_PREFIX,radioIndex);
	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg set nl80211-radio-%s%d-enable_ol_stats %d",
			RADIO_PREFIX, radioIndex, enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int
wifi_getApAssociatedDeviceRxStatsResult(int radioIndex,
                                        mac_address_t *clientMacAddress,
                                        wifi_associated_dev_rate_info_rx_stats_t
                                        **stats_array,
                                        unsigned int *output_array_size,
                                        unsigned long long *handle)
{
        return RETURN_ERR;
}

int wifi_setApSecuritySecondaryRadiusServer(int apIndex, char *IPAddress,
                                            unsigned int port,
                                            char *RadiusSecret)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params list[3];
    char IP[MAX_BUF_SIZE] = {0};
    char port_no[MAX_BUF_SIZE] = {0};
    char secret[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s:%u:%s\n",__func__,
                       __LINE__,apIndex,IPAddress,port,RadiusSecret);

    if(IPAddress == NULL || RadiusSecret == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    strlcpy(IP, IPAddress, sizeof(IP));
    snprintf(port_no, sizeof(port_no), "%u", port);
    strlcpy(secret, RadiusSecret, sizeof(secret));

    list[0].name = "auth_server_addr";
    list[0].value = IP;

    list[1].name = "auth_server_port";
    list[1].value = port_no;

    list[2].name = "auth_server_shared_secret";
    list[2].value = secret;

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, apIndex);

    ret = qca_FileParamWrite(conf_file, list, 3);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, list, 3);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

     if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
     }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_applySSIDSettings(int ssidIndex)
{
	BOOL status = false;
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_CMD_SIZE] = {0};
        int apIndex, ret;
        int radioIndex = ssidIndex % MAX_NUM_RADIOS;

        wifi_getApEnable(ssidIndex,&status);
        // Do not apply when ssid index is disabled
        if (status == false)
                return RETURN_OK;

        /* Doing full remove and add for ssid Index
         * Not all hostapd options are supported with reload
         * for example macaddr_acl
         */
        if(wifi_setApEnable(ssidIndex,false) != RETURN_OK)
                return RETURN_ERR;
#if 0 //venk
	ret = wifi_deleteAp(ssidIndex);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	ret = qca_addInterface(ssidIndex);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

#endif
	ret = wifi_setApEnable(ssidIndex,true);

#if 0
        /* Workaround for hostapd issue with multiple bss definitions
         * when first created interface will be removed
         * then all vaps other vaps on same phy are removed
         * after calling setApEnable to false readd all enabled vaps */
        for(int i=0; i < MAX_INTERFACES/MAX_NUM_RADIOS; i++) {
                apIndex = 2*i+radioIndex;
                snprintf(cmd, sizeof(cmd), "cat %s | grep %s%d | cut -d'=' -f2", VAP_STATUS_FILE, AP_PREFIX, apIndex);
                _syscmd(cmd, buf, sizeof(buf));
                if(*buf == '1')
                        wifi_setApEnable(apIndex, true);
        }
#endif
        return ret;
}

void
wifi_apDisassociatedDevice_callback_register(wifi_apDisassociatedDevice_callback
                                             callback_proc)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    qca_nl_drv_ctx.qca_driver_events.sta_ev.disassociated_cb = callback_proc;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
}

void
wifi_newApAssociatedDevice_callback_register(wifi_newApAssociatedDevice_callback
                                             callback_proc)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__,__LINE__);
    qca_nl_drv_ctx.qca_driver_events.sta_ev.newapassociated_cb = callback_proc;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__,__LINE__);
}

int wifi_getRadioResetCount(int radioIndex, unsigned long *output_int)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_CONF_SIZE] = {0};
    int apIndex = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(!output_int)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(conf_file,sizeof(conf_file),"syscfg get radio_reset_count %s%d",
             AP_PREFIX,apIndex);
    _syscmd(conf_file, buf, sizeof(buf));
    *output_int = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_kickApAclAssociatedDevices(INT apIndex, BOOL enable)
{
    char cmd1[MAX_CMD_SIZE] = {0};
    char cmd2[MAX_CMD_SIZE] = {0};
    char aclArray[MAX_BUF_SIZE]={0}, *acl=NULL;
    char assocArray[MAX_BUF_SIZE]={0}, *asso=NULL;
    char* rest = aclArray;
    char* rest1 = assocArray;
    int ret = 0;
    int acl_device_count = 0;
    int i = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
            apIndex,enable);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    wifi_getApAclDeviceNum(apIndex, &acl_device_count);

    memset(aclArray, 0, sizeof(aclArray));
    for ( i = 0; i < acl_device_count; i++)
    {
        strlcat(aclArray, macaddr_to_str(g_acl_list[i * MACADDRESS_SIZE]), 17);
	strlcat(aclArray, " " , 1);
    }

    snprintf(cmd2,sizeof(cmd2),"wlanconfig %s%d list sta | grep -v HTCAP | cut "
            "-d' ' -f1 |while read line; do printf \"$line \"; done;printf "
            "'\n'", AP_PREFIX,apIndex);
    ret = _syscmd(cmd2, assocArray, sizeof(assocArray));

    if ((ret != 0) && (strlen(assocArray) == 0))
    {
        return RETURN_ERR;
    }

    // if there are no devices connected there is nothing to do
    if (strlen(assocArray) < 17)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d There are no connected devices", __func__, __LINE__);
        return RETURN_OK;
    }

    if ( enable == TRUE )
    {
        //kick off the MAC which is in ACL array (deny list)
        acl = strtok_r(rest, " ", &rest);
        while (acl != NULL)
        {
            if(strlen(acl)>=17 && strcasestr(assocArray, acl))
            {
                wifi_kickApAssociatedDevice(apIndex, acl);
            }
            acl = strtok_r(NULL, " ", &rest);
        }
    }
    else
    {
        //kick off the MAC which is not in ACL array (allow list)
        asso = strtok_r(rest1, " ", &rest1);
        while (asso != NULL)
        {
            if(strlen(asso)>=17 && !strcasestr(aclArray, asso))
            {
                wifi_kickApAssociatedDevice(apIndex, asso);
            }
            asso = strtok_r(NULL, " ", &rest1);
        }
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_kickApAssociatedDevice(int apIndex, char *client_mac)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	uint8_t     macaddr[6] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,client_mac);

	if(client_mac == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	// if there are no devices connected there is nothing to do
	if (strlen(client_mac) < 17)
	{
		return RETURN_OK;
	}

	sscanf(client_mac, "%02X:%02X:%02X:%02X:%02X:%02X",&macaddr[0], &macaddr[1], &macaddr[2],&macaddr[3], &macaddr[4], &macaddr[5]);

	memset(buf,0,sizeof(buf));
	snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, 0, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_KICKMAC, &macaddr, MACADDRESS_SIZE)) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Inside %s:%d send error\n",__func__, __LINE__);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_sendActionFrame (int apIndex, mac_address_t sta,unsigned int frequency,
                          unsigned char *frame, unsigned int len)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int radioIndex = 0;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d:%u:%u\n",__func__, __LINE__,
                       apIndex,frequency,len);

    if(frame == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x",sta[0], sta[1],
             sta[2], sta[3], sta[4], sta[5]);

    radioIndex = qca_getDefaultRadioIndex(apIndex);

    snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p /var/run/hostapd-%s%d/ "
             "send_mgmt %s mgmt=%s",AP_PREFIX,apIndex,RADIO_PREFIX,radioIndex,
             buf,frame);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int qca_getDefaultRadioIndex(int apIndex)
{
#ifndef _PLATFORM_IPQ807x
    if((apIndex >=PRI_6G && apIndex <= MAX_6G_VAP_IDX) || (apIndex >= MIN_6G_ADD_VAP_IDX && apIndex <= MAX_6G_ADD_VAP_IDX)
                    || (apIndex == MAX_ADDITIONAL_VAP_IDX))
    {
        return QCA_6G_RADIO;
    }
    else if(apIndex % 2 == 0)
#else
    if(apIndex % 2 == 0)
#endif
    {
        return QCA_2G_RADIO;
    }
    else if(apIndex % 2 != 0)
    {
        return QCA_5G_RADIO;
    }
}

INT wifi_getRadioAutoBlockAckEnable(INT radioIndex,  BOOL *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"syscfg get nl80211-vap-%s%d-setaddbaoper",
			AP_PREFIX,apIndex);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	*output_bool = atoi(buf);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioAutoChannel (int radioIndex, int channel)
{
	char cmd[MAX_CONF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
    	struct hostapd_params params;
    	char ap_pin[MAX_BUF_SIZE] = {0};
    	int apIndex, ret = 0;
    	params.name = "channel";
    	params.value = "auto";

    	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);
    	apIndex = qca_getDefaultApIndex(radioIndex);

    	if (radioIndex == QCA_2G_RADIO)

    	{
		snprintf(cmd, sizeof(cmd), "iwconfig %s%d channel %d",AP_PREFIX, apIndex, channel);
        	for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)

        	{
                	snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,RADIO_VAPS_2G[apIndex]);
                	if (access(conf_file, F_OK) != -1 )
                	{
                        	ret = qca_FileParamWrite(conf_file, &params, 1);
                        	if(ret == RETURN_ERR)
                        	{
                                	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d \n", __func__,__LINE__);
                                	return RETURN_ERR;
                        	}

                        	ret = qca_hostapdProcessUpdate(RADIO_VAPS_2G[apIndex], conf_file, &params, 1);
                        	if(ret == RETURN_ERR)
                        	{
                                	return RETURN_ERR;
                        	}

                        	if (!g_reload_oneshot)
				{
                              		if(qca_reloadAp(RADIO_VAPS_2G[apIndex], conf_file)==RETURN_ERR)
                               		{
                                        	return RETURN_ERR;
                               		}
                        	}
                	}
         	}
     	 }
	 if (radioIndex == QCA_5G_RADIO)

   	 {
		snprintf(cmd, sizeof(cmd), "iwconfig %s%d channel %d",AP_PREFIX, apIndex, channel);
       		for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)

        	{
                	snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,RADIO_VAPS_5G[apIndex]);
                	if (access(conf_file, F_OK) != -1 )
                	{
                        	ret = qca_FileParamWrite(conf_file, &params, 1);
                        	if(ret == RETURN_ERR)
                        	{
                                	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d \n", __func__,__LINE__);
                                	return RETURN_ERR;
                        	}

                        	ret = qca_hostapdProcessUpdate(RADIO_VAPS_5G[apIndex], conf_file, &params, 1);
                        	if(ret == RETURN_ERR)
                        	{
                                	return RETURN_ERR;
                        	}

                        	if (!g_reload_oneshot)
				{
                              		if(qca_reloadAp(RADIO_VAPS_5G[apIndex], conf_file)==RETURN_ERR)
                               		{
                                        	return RETURN_ERR;
                               		}
                        	}
                	}
         	}
     	}
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed set channel for %s%d", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}
     	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
     	return RETURN_OK;
}

int wifi_setRadioAutoChannelEnable (int radioIndex, unsigned char enable)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int channel_no = 0; /* set zero to enable auto channel */
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			radioIndex,enable);
	if(enable == TRUE)
	{
		global_acs_syscfg_enable =1;
		if(global_6g_acs_flag || global_5g_acs_flag || global_2g_acs_flag)
		{
			if ((radioIndex == RDK_6G_RADIO)&&(global_6g_acs_flag == 1))
			{
				wifi_setRadioAutoChannel(radioIndex, channel_no);
				snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX , radioIndex,1);
				global_6g_acs_flag = 0;
			}
			else if((radioIndex == RDK_5G_RADIO)&&(global_5g_acs_flag == 1))
			{
				wifi_setRadioAutoChannel(radioIndex, channel_no);
				snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX , radioIndex,1);
				global_5g_acs_flag = 0;
			}
			else if((radioIndex ==RDK_2G_RADIO)&&(global_2g_acs_flag == 1))
			{
				wifi_setRadioAutoChannel(radioIndex, channel_no);
				snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX , radioIndex,1);
				global_2g_acs_flag = 0;
			}
		}
		_syscmd(cmd, buf, sizeof(buf));
		_syscmd("syscfg commit", buf, sizeof(buf));
	}
	else
	{
		global_acs_syscfg_enable = 0;
		if(radioIndex == RDK_2G_RADIO)
		{
			//      channel_no = 1; /* default channel for 2.4G Radio */
			snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX,radioIndex,0);
			global_2g_acs_flag = 1;
		}
		else if(radioIndex == RDK_5G_RADIO)
		{
			//      channel_no = 36; /* default channel for 5G Radio */
			snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX,radioIndex,0);
			global_5g_acs_flag = 1;
		}
		else if(radioIndex == RDK_6G_RADIO)
		{
			//      channel_no = 65; /* default channel for 6G Radio */
			snprintf(cmd,sizeof(cmd),"syscfg set ACS_global_Enable-%s%d-mode %d",RADIO_PREFIX,radioIndex,0);
			global_6g_acs_flag = 1;
		}
		_syscmd(cmd, buf, sizeof(buf));
		_syscmd("syscfg commit", buf, sizeof(buf));
	}
	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioOperatingChannelBandwidth(int radioIndex, char *bandwidth)
{
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d Bandwidth: %s\n",__func__, __LINE__, bandwidth);
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char output_string[MAX_BUF_SIZE] = {0};
	int apIndex;
	int ret = 0;
	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not "
				"Enabled\n",AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE,buf,sizeof(buf))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Error in get Mode %s%d \n",__FUNCTION__, AP_PREFIX, apIndex);
		//return RETURN_ERR;
	}

	if(strncmp(buf, "11GHE", 5) == 0)
	{
		if(strcmp(bandwidth,"20MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11GHE20");
		}
		else if(strcmp(bandwidth,"40MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11GHE40");
		}
		else if(strcmp(bandwidth,"80MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11GHE80");
		}
		else if(strcmp(bandwidth,"160MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11GHE160");
		}
	}
	if(strncmp(buf, "11AHE", 5) == 0)
	{
		if(strcmp(bandwidth,"20MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11AHE20");
		}
		else if(strcmp(bandwidth,"40MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11AHE40");
		}
		else if(strcmp(bandwidth,"80MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11AHE80");
		}
		else if(strcmp(bandwidth,"160MHz") == 0)
		{
			snprintf(output_string, sizeof(output_string), "11AHE160");
		}
	}
 	//wifi_setRadioMode(radioIndex, output_string, COSA_DML_WIFI_STD_g);

	/*
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd , sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE, &output_string, strlen(output_string)+1)) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Inside %s:%d Failed output : %s\n",__func__, __LINE__, output_string);
		//return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d Success output : %s\n",__func__, __LINE__, output_string);

	memset(cmd, 0, sizeof(cmd));
	if (ret != 0)
	{
		snprintf(cmd,sizeof(cmd),"syscfg set nl80211-phyMode-%s%d-mode %s", AP_PREFIX, apIndex,output_string);
	}
	ret = _syscmd(cmd, buf, sizeof(buf));

	if (ret != 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Error in set phyMode %s%d \n",__FUNCTION__, AP_PREFIX, apIndex);
		//return RETURN_ERR;
	}
*/
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setApSecurityReset(int apIndex)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char conf_file1[MAX_CONF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char wpakey[MAX_BUF_SIZE] = {0};
    char wpapass[MAX_BUF_SIZE] = {0};
    char wpapair[MAX_BUF_SIZE] = {0};
    char rsnpair[MAX_BUF_SIZE] = {0};
    struct hostapd_params list[6];
    int count =0;
    int ret = 0;
    char saepass[MAX_BUF_SIZE] = {0};

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    int radioIndex = 0;
    wifi_getApRadioIndex(apIndex, &radioIndex);

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",DEFAULT_HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamRead(conf_file, "wpa", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strlen(buf) > 0)
    {
        list[count].name = "wpa";
        list[count].value = buf;
        count++;
    }
    else
    {
        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,
                 apIndex);
        snprintf(cmd, sizeof(cmd), "sed -i '/wpa/d' %s",conf_file);
        _syscmd(cmd, buf, sizeof(buf));
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",DEFAULT_HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamRead(conf_file, "wpa_key_mgmt", wpakey, sizeof(wpakey));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strlen(wpakey) > 0)
    {
        list[count].name = "wpa_key_mgmt";
        list[count].value = wpakey;
        count++;
    }
    else
    {
        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,
                 apIndex);
        snprintf(cmd, sizeof(cmd), "sed -i '/wpa_key_mgmt/d' %s",conf_file);
        _syscmd(cmd, wpakey, sizeof(wpakey));
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",DEFAULT_HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamRead(conf_file, "wpa_passphrase",wpapass,sizeof(wpapass));
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strlen(wpapass) > 0)
    {
       if( radioIndex == wifi_radios.index_6g)
       {
           list[count].name = "sae_password";
           list[count].value = wpapass;
           count++;
       }
       else
       {
           list[count].name = "wpa_passphrase";
           list[count].value = wpapass;
           count++;
       }
    }
    else
    {
        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,
                 apIndex);
	    snprintf(cmd, sizeof(cmd), "sed -i '/wpa_passphrase/d' %s",conf_file);
        _syscmd(cmd, wpapass, sizeof(wpapass));
    }

    ret = qca_FileParamRead(conf_file, "sae_password",saepass,sizeof(saepass));

    if(strlen(saepass) > 0)
    {
	    list[count].name = "sae_password";
	    list[count].value = saepass;
	    count++;
    }
    else
    {
	    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,
			    apIndex);
	    snprintf(cmd, sizeof(cmd), "sed -i '/sae_password/d' %s",conf_file);
	    _syscmd(cmd, saepass, sizeof(saepass));
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamRead(conf_file, "wpa_pairwise",wpapair,sizeof(wpapair));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strlen(wpapair) > 0)
    {
		list[count].name = "wpa_pairwise";
		list[count].value = wpapair;
		count++;
    }
    else
    {
        snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,
                 apIndex);
        snprintf(cmd, sizeof(cmd), "sed -i '/wpa_pairwise/d' %s",conf_file);
        _syscmd(cmd, wpapair, sizeof(wpapair));
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF,
		    apIndex);
    ret = qca_FileParamRead(conf_file, "rsn_pairwise",rsnpair,sizeof(rsnpair));

    if(ret == RETURN_ERR)
    {
	    return RETURN_ERR;
    }

    if(strlen(rsnpair) > 0)
    {
	    list[count].name = "rsn_pairwise";
	    list[count].value = rsnpair;
	    count++;
    }
    else
    {
	    snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,
			    apIndex);
	    snprintf(cmd, sizeof(cmd), "sed -i '/rsn_pairwise/d' %s",conf_file);
	    _syscmd(cmd, rsnpair, sizeof(rsnpair));
    }
    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamWrite(conf_file, &list, count);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &list, count);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{	
        	return RETURN_ERR;
    	}
    }

#ifndef _PLATFORM_IPQ807x
    if (radioIndex == wifi_radios.index_6g)      //6G iterate all VAPs and reload
    {
	    for (int j = 0; j<MAX_6G_INTERFACES; j++)
	    {
		    if(isValidAPIndex(VAP_RADIO_6G[j]))
		    {
			    qca_EnableInterface(VAP_RADIO_6G[j]);
		    }
	    }
    }
#endif

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

//================== END OF SPRINT-7 APIs ================================

//================== SPRINT-8 APIs =======================================

int qca_MacFilter_DeleteMAC(const char* filename,  char* macAdress)
{
	int ret = 0;
	char cmd[MAX_BUF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char line[MAX_CMD_SIZE];
	int deleted = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d Macaddress : %s \n", __func__, __LINE__, macAdress);

	FILE* file = fopen(filename, "r");
	if(file == NULL){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error opening file \n", __func__, __LINE__);
		return RETURN_ERR;
	}

	FILE* tempfile = fopen("/tmp/temp.txt", "w");
	if(tempfile == NULL)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error opening file \n", __func__, __LINE__);
		return RETURN_ERR;
	}

	while(fgets(line, sizeof(line),file) != NULL)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d MAC Address in file: %s \n",__func__, __LINE__, line);
		if(strstr(line, macAdress) == NULL)
		{
			fputs(line, tempfile);
		}
		else{
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d MAC address deleted \n", __func__, __LINE__);
			deleted = 1;
		}
	}

	fclose(file);
	fclose(tempfile);

	if(deleted)
	{
		snprintf(cmd, sizeof(cmd), "mv %s %s", "/tmp/temp.txt", filename);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Error in moving temp file to original file \n", __func__, __LINE__);
			return RETURN_ERR;
		}

	}
	else
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Mac address not found \n", __func__, __LINE__);
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_delApAclDevice(int apIndex, char *DeviceMacAddress)
{
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    uint8_t               macaddr[6] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    char accept[100] = {0};
    char deny[100]   = {0};
    struct hostapd_params params;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,DeviceMacAddress);

    snprintf(accept, sizeof(accept), "/nvram/hostapd%d.accept",apIndex);
    snprintf(deny, sizeof(deny), "/nvram/hostapd%d.deny",apIndex);

    if(DeviceMacAddress == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Invalid AP Index value \n",__func__, __LINE__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_MacFilter_DeleteMAC(accept, DeviceMacAddress);
    if (ret == RETURN_OK)
    {
	    qca_hostapdRaw_Rem_Add(apIndex);
    }
    ret =  qca_MacFilter_DeleteMAC(deny, DeviceMacAddress);
    if(ret == RETURN_OK)
    {
	    qca_hostapdRaw_Rem_Add(apIndex);
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
#if 0
    sscanf(DeviceMacAddress, "%02X:%02X:%02X:%02X:%02X:%02X",&macaddr[0], &macaddr[1], &macaddr[2],&macaddr[3], &macaddr[4], &macaddr[5]);

    memset(buf,0,sizeof(buf));
    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, 0, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_DELMAC, &macaddr, MACADDRESS_SIZE)) < 0) {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Inside %s:%d send error\n",__func__, __LINE__);
        return ret;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
#endif

    return RETURN_OK;
}

int wifi_delApAclDevices(int apIndex)
{
    char accept[MAX_BUF_SIZE] = {0};
    char deny[MAX_BUF_SIZE] = {0};
    char cmd[MAX_BUF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;
    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(accept, sizeof(accept), "/nvram/hostapd%d.accept", apIndex);
    snprintf(deny, sizeof(deny), "/nvram/hostapd%d.deny", apIndex);
    snprintf(cmd, sizeof(cmd), "rm %s", accept);
    snprintf(cmd, sizeof(cmd), "rm %s", deny);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    memset(cmd,0,sizeof(cmd));
    memset(buf,0,sizeof(buf));
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    return RETURN_OK;
}


int wifi_getApAclDeviceNum(int apIndex, unsigned int *output_uint)
{
    int ret = 0;
    int mac_mode = 0;
    char accept[MAX_BUF_SIZE] = {0};
    char deny[MAX_BUF_SIZE] = {0};
    char buf[1024];
    char cmd[1024];

    if (!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret=wifi_getApMacAddressControlMode(apIndex, &mac_mode);
    if (ret == RETURN_ERR)
    {
	return RETURN_ERR;
    }

    if (mac_mode == 1 || mac_mode == 2)
    {
	snprintf(accept, sizeof(accept), "/nvram/hostapd%d.accept", apIndex);
        snprintf(cmd, sizeof(cmd), "cat %s | uniq | sed '/^\s*$/d' | wc -l", accept);
    }

    else if (mac_mode == 0)
    {
 	snprintf(deny, sizeof(deny), "/nvram/hostapd%d.deny", apIndex);
        snprintf(cmd, sizeof(cmd), "cat %s | uniq | sed '/^\s*$/d' | wc -l", deny);
    }

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
	return RETURN_ERR;
    }

    *output_uint = atoi(buf);

    return RETURN_OK;
}

int wifi_getApIndexFromName(char *inputSsidString, int *output_int)
{
   char cmd[MAX_BUF_SIZE] = {0};
   char buf[MAX_BUF_SIZE] = {0};
   int ret = 0;

   wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%s\n",__func__, __LINE__,
                      inputSsidString);

   if (inputSsidString == NULL || !output_int)
   {
       return RETURN_ERR;
   }

   *output_int = -1;

   snprintf(cmd, sizeof(cmd), "iwconfig | grep -w %s | awk '{print $1}'|awk "
            "'{split($0,a,\"\"); print a[4],a[5]}'|awk '{print $1$2}'",
            inputSsidString);

   ret = _syscmd(cmd, buf, sizeof(buf));
   if ((ret != 0) && (strlen(buf) == 0))
   {
       return RETURN_ERR;
   }

   *output_int =  atoi(buf);

   wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
   return RETURN_OK;
}

INT wifi_removeApSecVaribles(INT apIndex)
{
        char *Arr[]={"auth_algs","wpa_key_mgmt","wpa_passphrase","wpa_pairwise","rsn_pairwise"};
        int  iValue;
        char conf_file[MAX_CONF_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        char cmd[MAX_BUF_SIZE] = {0};
        int  ret ;
        struct hostapd_params list;

        list.name = "wpa";
        list.value = "0";
	wifi_hal_dbg_print(WIFI_HAL_DBG,"inside %s:%d:%d\n",__func__, __LINE__,apIndex);
        if(!isValidAPIndex(apIndex))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
                return RETURN_ERR;
        }
        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
        for(iValue=0;iValue < sizeof(Arr)/sizeof(Arr[0]);iValue++)
        {
                ret = qca_FileParamRead(conf_file, *(Arr+iValue), buf, sizeof(buf));
                if(ret == 0)
                {
                        snprintf(cmd, sizeof(cmd),"sed -i '/%s/d' /nvram/hostapd%d.conf ",*(Arr+iValue),apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if ((ret != 0) && (strlen(buf) == 0))
                        {
                                return RETURN_ERR;
                        }
                }
                memset(cmd, 0, sizeof(cmd));
                memset(buf, 0, sizeof(buf));

        }
        ret = qca_FileParamRead(conf_file,"wpa", buf, sizeof(buf));
        if(ret == RETURN_ERR)
        {
                return RETURN_ERR;
        }

        ret = qca_FileParamWrite(conf_file, &list, 1);

        if(ret == RETURN_ERR)
        {
                return RETURN_ERR;
        }

        ret = qca_hostapdProcessUpdate(apIndex, conf_file, &list, 1);

        if(ret == RETURN_ERR)
        {
                return RETURN_ERR;
        }

	if (!g_reload_oneshot){
        	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
        	{
                	return RETURN_ERR;
        	}
	}
        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK exit %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
}


static void qca_getValueFromBuffer(char* buffer, char *name, char *delimiter,
                                   unsigned long *value)
{
    char *start_ptr, *end_ptr;
    char num[20] = {0};

    *value = 0;
    start_ptr = strstr(buffer, name);
    if(start_ptr)
    {
        start_ptr = strstr(start_ptr, delimiter);
        if(start_ptr)
        {
            start_ptr += strlen(delimiter);
            end_ptr = strchr(start_ptr, '\n');
            if(end_ptr == NULL)
            {
                end_ptr = strchr(start_ptr, '\0');
            }
            if(end_ptr)
            {
                ++end_ptr;
                strlcpy(num, start_ptr, (end_ptr - start_ptr));
                *value = strtol(num, NULL, 10);
            }
        }
    }
}

INT wifi_getRadioTrafficStats2(INT radioIndex,
                               wifi_radioTrafficStats2_t *output_struct)
{
	int apIndex = 0;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char *noise = NULL;
	unsigned long comp_queued = 0, mpdus_requed = 0;
	int  noise_value, minimum, maximum, median;
	FILE *fp;
	int ret = 0;
	int get_radioactivityfactor = 0;
	int get_noisefloor = 0;
	ULONG get_radiochnlutil = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACTIVITY_FACTOR;


	if (!output_struct)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not "
				"Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "apstats -r -i %s%d",RADIO_PREFIX, radioIndex);

	fp = popen(cmd,"r");

	while(!feof(fp))
	{
		fgets(cmd,sizeof(buf),fp);

		if(strstr(cmd,"Tx Data Bytes")!=NULL)
			sscanf(cmd,"Tx Data Bytes = %lu",&(output_struct->radio_BytesSent));

		if(strstr(cmd,"Rx Data Bytes")!=NULL)
			sscanf(cmd,"Rx Data Bytes = %lu",&(output_struct->radio_BytesReceived));

		if(strstr(cmd,"Tx Data Packets")!=NULL)
			sscanf(cmd,"Tx Data Packets = %lu",&(output_struct->radio_PacketsSent));

		if(strstr(cmd,"Tx failures")!=NULL)
			sscanf(cmd,"Tx failures = %lu",&(output_struct->radio_ErrorsSent));

		if(strstr(cmd,"Rx Data Packets")!=NULL)
			sscanf(cmd,"Rx Data Packets = %lu",
					&(output_struct->radio_PacketsReceived));

		if(strstr(cmd,"Rx errors")!=NULL)
			sscanf(cmd,"Rx errors = %lu",&(output_struct->radio_ErrorsReceived));

		if(strstr(cmd,"Tx Dropped")!=NULL)
			sscanf(cmd,"Tx Dropped = %lu",
					&(output_struct->radio_DiscardPacketsSent));

		if(strstr(cmd,"Rx CRC errors")!=NULL)
			sscanf(cmd,"Rx CRC errors = %lu",&(output_struct->radio_FCSErrorCount));

	}
	pclose(fp);

	output_struct->radio_DiscardPacketsReceived = 0;
	output_struct->radio_InvalidMACCount = 0;
	output_struct->radio_PacketsOtherReceived = 0;

	snprintf(cmd, sizeof(cmd), "athstats -i %s%d",RADIO_PREFIX, radioIndex);

	fp = popen(cmd,"r");

	while(!feof(fp))
	{
		fgets(cmd,sizeof(buf),fp);

		if(strstr(cmd,"comp_queued")!=NULL)
			sscanf(cmd,"comp_queued : %lu",&comp_queued);

		if(strstr(cmd,"mpdus_requed")!=NULL)
			sscanf(cmd,"mpdus_requed : %lu",&mpdus_requed);

		if(strstr(cmd,"phy_errs dropped")!=NULL)
			sscanf(cmd,"phy_errs dropped : %lu",
					&(output_struct->radio_PLCPErrorCount));
	}
	pclose(fp);

	output_struct->radio_RetransmissionMetirc =  comp_queued ?
		((mpdus_requed / comp_queued) * 100) : 0;

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd , sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd,IEEE80211_PARAM_CHAN_NOISE,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_noisefloor, sizeof(get_noisefloor))) <0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get_noisefloor : %d failed\n", __func__, __LINE__, get_noisefloor);
		return RETURN_ERR;
	}
	output_struct->radio_NoiseFloor = get_noisefloor;

	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_CHAN_UTIL,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_radiochnlutil, sizeof(get_radiochnlutil))) < 0 )
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get_radiochnlutil : %lu failed\n", __func__, __LINE__, get_radiochnlutil);
		return RETURN_ERR;
	}
	output_struct->radio_ChannelUtilization = get_radiochnlutil;

	output_struct->radio_CarrierSenseThreshold_Exceeded = 0;
	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "wifitool %s%d display_traffic_statistics",
			AP_PREFIX, apIndex);
	_syscmd(cmd, buf, sizeof(buf));
	if (!(noise = strstr(buf,"NOISE")))
	{
		output_struct->radio_MaximumNoiseFloorOnChannel = 0;
		output_struct->radio_MinimumNoiseFloorOnChannel = 0;
		output_struct->radio_MedianNoiseFloorOnChannel = 0;
	}
	else
	{
		sscanf(noise, "NOISE value is %d MIN value is %d MAX value is %d  "
				"MEDIAN value is %d", &noise_value, &minimum, &maximum, &median);
		output_struct->radio_MinimumNoiseFloorOnChannel = minimum;
		output_struct->radio_MaximumNoiseFloorOnChannel = maximum;
		output_struct->radio_MedianNoiseFloorOnChannel = median;
	}

	snprintf(cmd, sizeof(cmd), "cat /proc/uptime | cut -d\" \" -f 1");
	_syscmd(cmd, buf, sizeof(buf));
	output_struct->radio_StatisticsStartTime = strtoul(buf, NULL, 10);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", RADIO_PREFIX, radioIndex);

	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_radioactivityfactor, sizeof(get_radioactivityfactor))) < 0 )
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d get_radioactivityfactor : %d failed\n", __func__, __LINE__, get_radioactivityfactor);
		return RETURN_ERR;
	}
	output_struct->radio_ActivityFactor = get_radioactivityfactor;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getSSIDTrafficStats2(int ssidIndex,
                              wifi_ssidTrafficStats2_t *output_struct)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       ssidIndex);

    if (!output_struct)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(ssidIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid SSID Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "wifitool %s%d tr069_get_retrans | awk 'NR==3 { "
             "print $1}'", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_RetransCount = strtol(buf, NULL, 10);

    snprintf(cmd, sizeof(cmd), "wifitool %s%d tr069_get_fail_retrans | awk "
             "'NR==3 { print $1}'", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_FailedRetransCount = strtol(buf, NULL, 10);

    snprintf(cmd, sizeof(cmd), "apstats -v -i %s%d | grep Retries | cut -d '=' "
	     "-f2 | cut -b 2-", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_RetryCount = strtol(buf, NULL, 10);

    snprintf(cmd, sizeof(cmd), "wifitool %s%d tr069_get_success_mul_retrans | "
             "awk 'NR==3 { print $1}'", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_MultipleRetryCount = strtol(buf, NULL, 10);

    snprintf(cmd, sizeof(cmd), "wifitool %s%d tr069_get_ack_failures | awk "
             "'NR==3 { print $1}'", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_ACKFailureCount = strtol(buf, NULL, 10);

    snprintf(cmd, sizeof(cmd), "wifitool %s%d tr069_get_aggr_pkts | awk 'NR==3 "
             "{ print $1}'", AP_PREFIX, ssidIndex);
    _syscmd(cmd, buf, sizeof(buf));
    output_struct->ssid_AggregatedPacketCount = strtol(buf, NULL, 10);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getSSIDName(INT apIndex, CHAR *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "ssid", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(output_string, sizeof(buf), "%s", buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setSSIDName(INT apIndex, CHAR *ssid_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0, radioIndex = 0, count = 0, be_enabled = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,ssid_string);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    strlcpy(option,ssid_string,sizeof(option));

    params.name = "ssid";
    params.value = option;

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamUpdate(conf_file, params.name, params.value);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot){
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSecurityKeyPassphrase(int apIndex, char *output_string)
{
	char conf_file[MAX_CONF_SIZE] = {0};
	char security_mode[128] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			apIndex);

	if(output_string == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	ret=wifi_getApSecurityModeEnabled(apIndex,security_mode);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApSecurityModeEnabled failed\n");
		return RETURN_ERR;

	}
	int radioIndex = 0;
	wifi_getApRadioIndex(apIndex, &radioIndex);

	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);

	if( radioIndex == wifi_radios.index_6g || !strcmp(security_mode, "WPA3-Personal") || !strcmp(security_mode, "WPA3-Personal-Transition"))
	{
		ret = qca_FileParamRead(conf_file, "sae_password", buf, sizeof(buf));
	}
	else
	{
		ret = qca_FileParamRead(conf_file, "wpa_passphrase", buf, sizeof(buf));
	}

	if(is_hal_sae == 1) {
		ret = qca_FileParamRead(conf_file, "sae_password", buf, sizeof(buf));
	}
	else if (is_hal_sae == 2)
	{
		ret = qca_FileParamRead(conf_file, "wpa_passphrase", buf, sizeof(buf));
	}
	is_hal_sae = 0;

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	strlcpy(output_string,buf,sizeof(buf));

	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d return value: %s\n",__func__, __LINE__, output_string);
	return RETURN_OK;
}

int wifi_setApSecurityKeyPassphrase(int apIndex, char *passPhrase)
{
	char conf_file[MAX_CONF_SIZE] = {0};
	char option[MAX_BUF_SIZE] = {0};
	struct hostapd_params params;
	char security_mode[128] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,passPhrase);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	int radioIndex = 0;
	wifi_getApRadioIndex(apIndex, &radioIndex);

	ret=wifi_getApSecurityModeEnabled(apIndex,security_mode);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApSecurityModeEnabled failed\n");
		return RETURN_ERR;

	}

	strlcpy(option, passPhrase, sizeof(option));

	if (!strcmp(security_mode, "WPA3-Personal") || !strcmp(security_mode, "WPA3-Personal-Transition"))
	{
		params.name = "sae_password";
		params.value = option;
	}
	else
	{
		params.name = "wpa_passphrase";
		params.value = option;
	}
#if 0 // handled in key.type for security key type
	if(is_hal_sae == 1)
	{
		params.name = "sae_password";
		params.value = option;
	}
	else if(is_hal_sae == 2)
	{
		params.name = "wpa_passphrase";
		params.value = option;
	}
	is_hal_sae = 0;
#endif
	snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, &params, 1);

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	if (!g_reload_oneshot) {
		if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
		{
			return RETURN_ERR;
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setSSIDEnable(INT ssidIndex, BOOL enable)
{
    int ret = -1;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       ssidIndex,enable);

    if(!isValidAPIndex(ssidIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid SSID Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = qca_mapbsstype_status(ssidIndex);
    if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) { // MESH skip bringing up of teardown vaps
           enable = FALSE;
    }

    return wifi_setApEnable(ssidIndex, enable);
}

int wifi_getBaseBSSID(int ssidIndex, char *output_string)
{
   char cmd[MAX_CMD_SIZE] = {0};
   char buf[MAX_BUF_SIZE] = {0};
   int ret = 0;

   wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                      ssidIndex);

   if (output_string == NULL)
   {
       return RETURN_ERR;
   }

   snprintf(cmd, sizeof(cmd), "iwconfig %s%d | awk 'NR==2 {print $6}'",
            AP_PREFIX, ssidIndex);

   ret = _syscmd(cmd, buf, sizeof(buf));
   if ((ret != 0) && (strlen(buf) == 0))
   {
       return RETURN_ERR;
   }

   strlcpy(output_string, buf, sizeof(buf));

   wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
   return RETURN_OK;

}

int wifi_setApSecurityRadiusSettings(int apIndex, wifi_radius_setting_t *input)
{
    char config_file[MAX_CONF_SIZE] = {0};
    char radius_retries[MAX_BUF_SIZE]={0};
    char radius_request[MAX_BUF_SIZE]={0};
    char radius_lifetime[MAX_BUF_SIZE]={0};
    char radius_caching[MAX_BUF_SIZE]={0};
    char radius_interval[MAX_BUF_SIZE]={0};
    char radius_attempts[MAX_BUF_SIZE]={0};
    char radius_blacklist[MAX_BUF_SIZE]={0};
    char radius_identity[MAX_BUF_SIZE]={0};
    char radius_quietperiod[MAX_BUF_SIZE]={0};
    struct hostapd_params list[9];
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(input == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    list[0].name = "RadiusServerRetries";
    snprintf(radius_retries, sizeof(radius_retries), "%d",
             input->RadiusServerRetries);
    list[0].value = radius_retries;

    list[1].name = "RadiusServerRequestTimeout";
    snprintf(radius_request, sizeof(radius_request), "%d",
             input->RadiusServerRequestTimeout);
    list[1].value = radius_request;

    list[2].name = "PMKLifetime";
    snprintf(radius_lifetime, sizeof(radius_lifetime), "%d",
             input->PMKLifetime);
    list[2].value = radius_lifetime;

    list[3].name = "PMKCaching";
    snprintf(radius_caching, sizeof(radius_caching), "%d",
             input->PMKCaching);
    list[3].value = radius_caching;

    list[4].name = "PMKCacheInterval";
    snprintf(radius_interval, sizeof(radius_interval), "%d",
             input->PMKCacheInterval);
    list[4].value = radius_interval;

    list[5].name = "MaxAuthenticationAttempts";
    snprintf(radius_attempts, sizeof(radius_attempts), "%d",
             input->MaxAuthenticationAttempts);
    list[5].value = radius_attempts;

    list[6].name = "BlacklistTableTimeout";
    snprintf(radius_blacklist, sizeof(radius_blacklist), "%d",
             input->BlacklistTableTimeout);
    list[6].value = radius_blacklist;

    list[7].name = "IdentityRequestRetryInterval";
    snprintf(radius_identity, sizeof(radius_identity), "%d",
             input->IdentityRequestRetryInterval);
    list[7].value = radius_identity;

    list[8].name = "QuietPeriodAfterFailedAuthentication";
    snprintf(radius_quietperiod, sizeof(radius_quietperiod), "%d",
             input->QuietPeriodAfterFailedAuthentication);
    list[8].value = radius_quietperiod;

    snprintf(config_file,sizeof(config_file),"%s%d.conf",HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamWrite(config_file, list, 9);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, config_file, list, 9);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, config_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSecurityRadiusSettings(int apIndex, wifi_radius_setting_t *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamRead(conf_file, "RadiusServerRetries", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->RadiusServerRetries = atoi(buf);

    ret = qca_FileParamRead(conf_file, "RadiusServerRequestTimeout", buf,
                          sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->RadiusServerRequestTimeout = atoi(buf);

    ret = qca_FileParamRead(conf_file, "PMKLifetime", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->PMKLifetime = atoi(buf);

    ret = qca_FileParamRead(conf_file, "PMKCaching", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->PMKCaching = atoi(buf);

    ret = qca_FileParamRead(conf_file, "PMKCacheInterval", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->PMKCacheInterval = atoi(buf);

    ret = qca_FileParamRead(conf_file, "MaxAuthenticationAttempts", buf,
                          sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->MaxAuthenticationAttempts = atoi(buf);

    ret = qca_FileParamRead(conf_file, "BlacklistTableTimeout", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->BlacklistTableTimeout = atoi(buf);

    ret = qca_FileParamRead(conf_file, "IdentityRequestRetryInterva", buf,
                          sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->IdentityRequestRetryInterval = atoi(buf);

    ret = qca_FileParamRead(conf_file, "QuietPeriodAfterFailedAuthentication",
                          buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    output->QuietPeriodAfterFailedAuthentication = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSecurityRadiusServer(int apIndex, char *IP_output,
                                   unsigned int *Port_output,
                                   char *RadiusSecret_output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(IP_output == NULL || !Port_output || RadiusSecret_output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamRead(conf_file, "auth_server_addr", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(IP_output,buf,sizeof(buf));

    ret = qca_FileParamRead(conf_file, "auth_server_port", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    *Port_output = atoi(buf);

    ret = qca_FileParamRead(conf_file, "auth_server_shared_secret", buf,
                          sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(RadiusSecret_output,buf,sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_factoryResetAP(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd), "rm -rf %s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = wifi_deleteAp(apIndex);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    // Clearing Mac FilterTable Files
    snprintf(cmd, sizeof(cmd),  "/nvram/hostapd%d.accept", apIndex);
    if (access(cmd, F_OK) != -1) {
        snprintf(cmd, sizeof(cmd), "rm -rf /nvram/hostapd%d.accept", apIndex);
        system(cmd);
    }
    snprintf(cmd, sizeof(cmd), "/nvram/hostapd%d.deny", apIndex);
    if (access(cmd, F_OK) != -1) {
        snprintf(cmd,sizeof(cmd), "rm -rf /nvram/hostapd%d.deny", apIndex);
        system(cmd);
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_disableApEncryption(int apIndex)
{
    char config_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params list;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    list.name = "wpa";
    list.value = "0";

    snprintf(config_file,sizeof(config_file),"%s%d.conf",HOSTAPD_AP_CONF,
             apIndex);
    ret = qca_FileParamWrite(config_file, &list, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, config_file, &list, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, config_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_deleteAp(int apIndex)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE %s%d", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
	return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd), "ifconfig %s%d down", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"iw %s%d del",AP_PREFIX,apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    return RETURN_OK;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
}

INT wifi_setRadioChannelMode(INT radioIndex, CHAR *channelMode, BOOL gOnlyFlag, BOOL nOnlyFlag, BOOL acOnlyFlag)
{
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	int apIndex;
	int ret = 0;
	char channel_mode[MAX_BUF_SIZE] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s:%d:%d:%d\n",__func__,
			__LINE__,radioIndex,channelMode,gOnlyFlag,nOnlyFlag,
			acOnlyFlag);

	if(channelMode == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
				, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}
	strlcpy(channel_mode, channelMode, sizeof(channel_mode));

	memset(cmd, 0, sizeof(cmd));
	memset(buf,0,sizeof(buf));

	snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);
	snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, channel_mode);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret != 0)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed output : %s\n",__func__, __LINE__, channel_mode);
                return RETURN_ERR;
        }
#if 0
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, 0,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE, &channel_mode, (strlen(channel_mode)+1))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Failed output : %s\n",__func__, __LINE__, channel_mode);
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success output : %s\n",__func__, __LINE__, channel_mode);
#endif
	memset(cmd, 0, sizeof(cmd));
	if (ret != 0)
		snprintf(cmd,sizeof(cmd),"syscfg set nl80211-phyMode-%s%d-mode %s",
				AP_PREFIX, apIndex,channel_mode);

	ret = _syscmd(cmd, buf, sizeof(buf));

	if (ret != 0)
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREG,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &gOnlyFlag, sizeof(gOnlyFlag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d gOnly value : %d failed \n", __func__,  __LINE__, gOnlyFlag);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-pureg %d",
			AP_PREFIX, apIndex, gOnlyFlag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREN,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &nOnlyFlag, sizeof(nOnlyFlag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d nOnly value : %d failed \n", __func__,  __LINE__, nOnlyFlag);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-puren %d",
			AP_PREFIX, apIndex, nOnlyFlag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PURE11AC,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &acOnlyFlag, sizeof(acOnlyFlag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d acOnly value : %d failed \n", __func__,  __LINE__, acOnlyFlag);
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-pure11ac %d",
			AP_PREFIX, apIndex, acOnlyFlag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}
	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setApWpsEnable(INT apIndex, BOOL enableValue)
{
    char cmd[MAX_BUF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    char option[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
            apIndex,enableValue);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"%s%d", AP_PREFIX, apIndex);

    if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_WPS,
                    QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&enableValue,sizeof(enableValue))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set enableValue : %d failed \n",__func__,__LINE__,enableValue);
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-wps %d", AP_PREFIX,apIndex, enableValue);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    if(enableValue == TRUE)
    {
	strlcpy(option, "2", sizeof(option));
    } else {
    	strlcpy(option, "0", sizeof(option));
    }

    params.name = "wps_state";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d \n", __func__,__LINE__);
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApSecuritySecondaryRadiusServer(int apIndex, char *IP_output,
                                            unsigned int *Port_output,
                                            char *RadiusSecret_output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(IP_output == NULL || !Port_output || RadiusSecret_output == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);

    ret = qca_FileParamRead(conf_file, "auth_server_addr", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(IP_output,buf,sizeof(buf));

    ret = qca_FileParamRead(conf_file, "auth_server_port", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    *Port_output = atoi(buf);

    ret = qca_FileParamRead(conf_file, "auth_server_shared_secret", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(RadiusSecret_output,buf,sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getIndexFromName(CHAR *inputSsidString, INT *output_int)
{
    char *name_ptr = NULL;
    int index = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    if (*inputSsidString == NULL || !output_int)
    {
        return RETURN_ERR;
    }

    *output_int = -1;
    name_ptr = inputSsidString;
    if (sscanf(name_ptr + strlen(AP_PREFIX), "%d", &index))
    {
        *output_int = index;
        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_ERR;
}

//================== END OF SPRINT-8 APIs ================================

//================== Deprecated APIs =====================================

int wifi_setRadioDfsAtBootUpEnable(int radioIndex, unsigned char enabled)
{
    int ret = 0;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       radioIndex,enabled);

    ret = wifi_setRadioDfsEnable(radioIndex, enabled);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioDfsAtBootUpEnable(int radioIndex , unsigned char *output_bool)
{
    int ret = 0;
    BOOL dfsEnable;
    char dfs[MAX_BUF_SIZE] = {0};


    qca_getRadiosIndex();
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    /* Do NL init special handling as DfsAt Boot up is called even before wifi_init from upper layer   */
    if (qca_nl_drv_ctx.g_cfg80211_ctx == NULL) {
        if (qca_nl_cfg80211_init() == 0) {
            wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d qca_nl_init_success \n", __func__,  __LINE__);
        } else {
            wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Error: qca_nl80211_init failure \n", __func__,  __LINE__);
            return -1;
        }
    }

    ret = wifi_getRadioDfsEnable(radioIndex, &dfsEnable);
    if(ret == RETURN_ERR)
    {
            return RETURN_ERR;
    }

    snprintf(dfs, sizeof(dfsEnable), "%d", dfsEnable);
    strlcpy(output_bool, dfs, sizeof(dfs));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);

    return RETURN_OK;
}

INT wifi_getRadioAutoChannelRefreshPeriod(INT radioIndex,
                                          ULONG *output_ulong)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACS_SCANTIME;
	ULONG get_value = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);


	if (!output_ulong)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd),"%s%d", RADIO_PREFIX, radioIndex);
	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_value, sizeof(get_value))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s%d wifi_getRadioAutoChannelRefreshPeriod : %lu failed \n", __func__, __LINE__, get_value);
		return RETURN_ERR;
	}

	*output_ulong = get_value;
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d value:%lu\n",__func__, __LINE__, *output_ulong);
	return RETURN_OK;
}

INT wifi_getRadioAutoChannelRefreshPeriodSupported(INT radioIndex, BOOL *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACS_SCANTIME;
	int ch_periodsupport;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, radioIndex);

	if (output_bool == NULL) {
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR) {
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &ch_periodsupport, sizeof(ch_periodsupport))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s%d wifi_getRadioAutoChannelRefreshPeriodSupported : %d failed \n", __func__, __LINE__, ch_periodsupport);
		return RETURN_ERR;
	}

	*output_bool = ch_periodsupport;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioDCSSupported(int radioIndex, BOOL *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_DCS;
	int get_dcssupport = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if(output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, radioIndex);
	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param,QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&get_dcssupport, sizeof(get_dcssupport)))< 0 ){
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d value : %d failed \n", __func__, __LINE__, get_dcssupport);
		return RETURN_ERR;
	}
	*output_bool = get_dcssupport;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%dvalue : %d success \n", __func__, __LINE__, get_dcssupport);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioPossibleChannels(int radioIndex, char *output_string)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex = 0,ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(cmd, sizeof(cmd), "iwlist %s%d freq | awk '/Channel.*:/ "
             "{print $2}' | sed 's/^0*//' | xargs echo | sed 's/ /,/g' ",AP_PREFIX,apIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    strlcpy(output_string,buf,sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioCountryCode(int radioIndex, char *output_string)
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg get nl80211-country-%s%d-setCountry", RADIO_PREFIX, radioIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
	return RETURN_ERR;
    }

    strlcpy(output_string, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success output : %s\n",__func__, __LINE__, output_string);

    return RETURN_OK;
}

int wifi_getRadioIGMPSnoopingEnable(int radioIndex,BOOL *output_bool )
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int apIndex;
    int ret=0;
    int enable = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (output_bool == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    memset(buf,0,sizeof(buf));
    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

    if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_IGMP_ME, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0) {
	return RETURN_ERR;
    } else {
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d -- test -- Sucess  : %d\n",__func__, __LINE__, enable);
    }

    *output_bool = enable;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApBeaconInterval(INT apIndex, INT beaconInterval)
{
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
        struct hostapd_params params;
        char option[MAX_BUF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			apIndex,beaconInterval);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX,apIndex);

	if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_BEACON_INTERVAL,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &beaconInterval, sizeof(beaconInterval))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApBeaconInterval : %d failed \n", __func__, __LINE__, beaconInterval);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-bintval %d",
			AP_PREFIX, apIndex, beaconInterval);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	snprintf(option, sizeof(option), "%d", beaconInterval);
	params.name = "beacon_int";
	params.value = option;
	snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, &params, 1);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	if (!g_reload_oneshot) {
		ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}
                if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
                {
                        return RETURN_ERR;
                }
        }
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}


int wifi_getRadioSupportedFrequencyBands(int radioIndex, char *output_string)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not "
                           "Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list band | cut -d':' -f2",
             AP_PREFIX, apIndex);
    ret=_syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    snprintf(output_string, 64, "%s", buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioSupportedDataTransmitRates(int radioIndex, char *output_rates)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char hw_mode_b[35] = "1,2,5.5,11";
    char hw_mode_a[35] = "6,9,11,12,18,24,36,48,54";
    char hw_mode_ng[35] = "1,2,5.5,6,9,11,12,18,24,36,48,54";
    int apIndex;
    int ret = 0;

    if (output_rates==NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    apIndex = qca_getDefaultApIndex(radioIndex);
    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "hw_mode", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strncmp(buf, "b", 1)== 0)
    {
	    strlcpy(output_rates,hw_mode_b,sizeof(hw_mode_b));
    }
    else if(strncmp(buf, "a", 1) == 0)
    {
	    strlcpy(output_rates,hw_mode_a,sizeof(hw_mode_a));
    }
    else if((strncmp(buf, "n", 1) == 0) || (strncmp(buf, "g", 1) == 0) )
    {
	    strlcpy(output_rates,hw_mode_ng,sizeof(hw_mode_ng));
    }

#if 0
    snprintf(cmd,sizeof(cmd),"wifitool %s%d tr069_get_posrate | awk "
             "'NR==3,NR==50' > /tmp/a.txt", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    memset(cmd,0,sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"awk -v d=\",\" '{s=(NR==1?s:s d)$0}END{print s}' "
             "/tmp/a.txt");
    _syscmd(cmd,buf,sizeof(buf));

    strlcpy(output_rates,buf,sizeof(buf));
#endif

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioIEEE80211hEnabled(int radioIndex, BOOL *enable)
{
	char cmd[MAX_BUF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex;
	int get_doth = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (enable == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX,apIndex);
	if((ret=send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,buf,IEEE80211_PARAM_DOTH,QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&get_doth,sizeof(get_doth))) < 0){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get channelMode:get_doth : %d faild \n",__func__,__LINE__,get_doth);
		return RETURN_ERR;
	}
	*enable = get_doth;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioIEEE80211hEnabled(INT radioIndex, BOOL enable)
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int ret = 0;
    int apIndex;
    int enable_1=(int)enable;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,radioIndex,enable);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    snprintf(cmd,sizeof(cmd),"%s%d", AP_PREFIX, apIndex);

    if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_DOTH,
                    QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable,sizeof(enable))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioIEEE80211hEnabled : %d failed \n",__func__,__LINE__,enable);
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-doth %d",AP_PREFIX, apIndex, enable);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioIEEE80211hSupported(int radioIndex, BOOL  *Supported)
{
    char cmd[MAX_BUF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (Supported == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    int i = 0;
    memset(buf,0,sizeof(buf));
    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

    if (ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf,  IEEE80211_PARAM_DOTH, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &i, sizeof(i)) < 0) {
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Failed output : %d\n",__func__, __LINE__, i);
        return RETURN_ERR;
    }

    *Supported = i;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioMaxBitRate(int radioIndex, char *output_string)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "iwconfig %s%d | grep \"Bit Rate\" | cut -d':' "
             "-f2 | cut -d' ' -f1,2", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
         return RETURN_ERR;
    }

    snprintf(output_string, 64, "%s", buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getRadioDCSEnable(INT radioIndex,BOOL *output_bool )
{
	char cmd[MAX_CMD_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_DCS;
	int get_dcs_enable;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, radioIndex);

	if(output_bool==NULL) {
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR) {
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&get_dcs_enable, sizeof(get_dcs_enable))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_getRadioDCSEnable : %d failed \n", __func__,  __LINE__, get_dcs_enable);
		return RETURN_ERR;
	}

	*output_bool = get_dcs_enable;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_getRadioExtChannel(INT radioIndex, CHAR *output_string)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if(output_string == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if((ret = send_command_get_cfg80211( qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WIRELESS_MODE, buf, sizeof(buf))) < 0) {
		return RETURN_ERR;
	}

	if (strstr(buf, "PLUS"))
	{
		strlcpy(output_string, "AboveControlChannel", 21);
	}
	else if (strstr(buf, "MINUS"))
	{
		strlcpy(output_string,"BelowControlChannel", 21);
	}
	else
	{
		strlcpy(output_string,"Auto", 5);
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getApBeaconType(int apIndex,char *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "wpa", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strncmp(buf,"1",1) == 0)
    {
        strlcpy(output_string, "WPA", strlen("WPA")+1);
    }
    else if(strncmp(buf,"2",1) == 0)
    {
        strlcpy(output_string, "11i", strlen("11i")+1);
    }
    else if(strncmp(buf,"3",1) == 0)
    {
        strlcpy(output_string, "WPAand11i", strlen("WPAand11i")+1);
    }
    else
    {
        strlcpy(output_string, "None", strlen("None")+1);
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d return value: %s\n",__func__, __LINE__, output_string);
    return RETURN_OK;
}

int wifi_setApBeaconType(int apIndex, char *beaconTypeString)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int ret = 0, radio = 0, enable = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,beaconTypeString);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(beaconTypeString == NULL)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Empty Beacon Type");
        return RETURN_ERR;
    }

    strlcpy(option, "0", sizeof(option));
    if((strncmp(beaconTypeString, "WPA", strlen("WPA")) == 0) &&
       (strlen(beaconTypeString) == 3))
    {
        strlcpy(option, "1", sizeof(option));
    }
    else if(strncmp(beaconTypeString, "11i", strlen("11i")) == 0)
    {
        strlcpy(option, "2", sizeof(option));
    }
    else if(strncmp(beaconTypeString, "WPAand11i", strlen("WPAand11i")) == 0)
    {
        strlcpy(option, "3", sizeof(option));
    }

    params.name = "wpa";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strncmp(option, "0", 1) == 0)
    {
        ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }

	if (!g_reload_oneshot) {
        	ret = qca_reloadAp(apIndex, conf_file);
        	if(ret == RETURN_ERR)
        	{
            	   return RETURN_ERR;
        	}
	}
    }
    else
    {
	wifi_getApRadioIndex(apIndex, &radio);
	snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
	_syscmd(cmd, buf, sizeof(buf));
	enable = atoi(buf);
	if((strlen(buf) != 0) && (enable !=0))
	{
	    ret = qca_mapbsstype_status(apIndex);
	    if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR ) ) {   // MESH skip bringing up of teardown vaps
	        return RETURN_OK;
	    }
            snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE "
                     "%s%d",AP_PREFIX,apIndex);
            ret = _syscmd(cmd, buf, sizeof(buf));
            if (ret == RETURN_ERR)
            {
                return RETURN_ERR;
            }

            snprintf(cmd, sizeof(cmd), "wpa_cli -g /var/run/hostapd/global raw ADD "
                     "bss_config=%s%d:%s", AP_PREFIX, apIndex, conf_file);
            ret = _syscmd(cmd, buf, sizeof(buf));
            if(ret == RETURN_ERR)
            {
                return RETURN_ERR;
            }
	}
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d set value: %s\n",__func__, __LINE__, option);
    return RETURN_OK;
}

int wifi_getSSIDStatus(int ssidIndex, CHAR *output_string) //Tr181
{
    BOOL output_bool;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       ssidIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(ssidIndex))
    {
        return RETURN_ERR;
    }

    wifi_getApEnable(ssidIndex,&output_bool);

    if(output_bool == TRUE)
    {
        snprintf(output_string, 32, "Up");
    }

    else
    {
        snprintf(output_string, 32, "Disable");
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getSSIDMACAddress(int ssidIndex, CHAR *output_string) //Tr181
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int  ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       ssidIndex);

    if(!output_string)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(ssidIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid SSID Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "ifconfig -a %s%d | awk 'NR==1 {print $5}'",
             AP_PREFIX, ssidIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    strlcpy(output_string, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_getRadioBeaconPeriod(INT radioIndex, unsigned int *output)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex;
	int ret = 0;
	unsigned int get_bintval;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, radioIndex);

	if (output == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

	if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_BEACON_INTERVAL,
					QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_bintval, sizeof(get_bintval))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_getRadioBeaconPeriod : %d failed \n", __func__, __LINE__, get_bintval);
		return RETURN_ERR;
	}
	*output = get_bintval;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT wifi_setRadioBeaconPeriod(INT radioIndex, unsigned int BeaconPeriod)
{

	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	int apIndex, ret = 0, *ptr = NULL;
	char conf_file[MAX_CONF_SIZE] = {0};
        struct hostapd_params params;
        char option[MAX_BUF_SIZE] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%u\n",__func__, __LINE__,
			radioIndex,BeaconPeriod);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d",AP_PREFIX,apIndex);

	if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_BEACON_INTERVAL,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&BeaconPeriod,sizeof(BeaconPeriod))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setRadioBeaconPeriod : %d failed \n",__func__,__LINE__,BeaconPeriod);
		return RETURN_ERR;
	}

	if (radioIndex == QCA_2G_RADIO){
		ptr = RADIO_VAPS_2G;
	}else if (radioIndex == QCA_5G_RADIO){
		ptr = RADIO_VAPS_5G;
	}else if (radioIndex == QCA_6G_RADIO){
		ptr = RADIO_VAPS_6G;
	}

	for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
		apIndex = *(ptr+i);
		if(isValidAPIndex(apIndex)) {
			memset(cmd, 0, sizeof(cmd));
			snprintf(cmd, sizeof(cmd),"syscfg set nl80211-vap-%s%d-bintval %u",AP_PREFIX, apIndex, BeaconPeriod);

			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}

			ret = _syscmd("syscfg commit", buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}

			snprintf(option, sizeof(option), "%d", BeaconPeriod);
			params.name = "beacon_int";
			params.value = option;
			snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
			ret = qca_FileParamWrite(conf_file, &params, 1);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
			if (!g_reload_oneshot) {
				ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
				if(ret == RETURN_ERR)
				{
					return RETURN_ERR;
				}
				if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
				{
					return RETURN_ERR;
				}
			}
		}
		else {
			continue;
		}
	}
	
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioOperationalDataTransmitRates(int radioIndex, char *rates)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    char OperationalDataRates[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       radioIndex,rates);

    if (rates == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    for(int i = 0 ; rates[i] != '\0'; i++)
    {
        if(rates[i] == ',')
        {
            rates[i] = ' ';
        }
    }
    strlcpy(option, rates ,sizeof(option));
    params.name = "supported_rates";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(OperationalDataRates, sizeof(OperationalDataRates), "' %s'", option);
    params.value = OperationalDataRates;
    wifi_hal_dbg_print(WIFI_HAL_INFO,"OperationalRates: %s %s%d\n", OperationalDataRates, AP_PREFIX, apIndex);

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setRadioCountryCode(INT radioIndex, CHAR *CountryCode)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex, ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%s\n",__func__, __LINE__, radioIndex,CountryCode);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",RADIO_PREFIX, radioIndex);
	if(ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0,
				QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_COUNTRY_CONFIG, CountryCode, strlen(CountryCode)) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d wifi_setRadioCountryCode : %s failed\n", __func__, __LINE__, CountryCode);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-country-%s%d-setCountry %s",RADIO_PREFIX, radioIndex, CountryCode);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioNumberOfEntries(unsigned long *output)
{
    int i = 0;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    if (output == NULL)
    {
        return RETURN_ERR;
    }

    *(output) = 0;

    for(i = 0; i < MAX_NUM_RADIOS; i++)
    {
        if(isValidRadioIndex(i))
            (*output)++;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getSSIDNumberOfEntries(unsigned long *output)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    if(!output)
    {
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "iwconfig | grep \"Mode:Master\" | wc -l");

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    *output = atoi(buf);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioDfsEnable(int radioIndex,BOOL  *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param_bdfslist = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_DISABLE_DFS;
	int get_dfsenable = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	snprintf(cmd, sizeof(cmd),"%s%d", RADIO_PREFIX, radioIndex);
	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param_bdfslist, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&get_dfsenable, sizeof(get_dfsenable))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d get_dfsenable:value : %d failed \n", __func__, __LINE__, get_dfsenable);
		return RETURN_ERR;
	}

	*output_bool = get_dfsenable;
	wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d get_dfsenable:value : %d success  \n", __func__, __LINE__, get_dfsenable);

	if (*output_bool == 0)
		*output_bool = TRUE;
	else
		*output_bool = FALSE;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioSupportedStandards(int radioIndex, char *output_string)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0, i, j;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s%d/hwcaps | cut -b 7-",
             RADIO_PREFIX, radioIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    for(i = 0, j = 0; buf[i] != '\0'; i++)
    {
        if(buf[i] == '/')
        {
            if(strncmp((buf+i), "/ac", 3) == 0)
            {
                strlcpy((output_string+j), "ac", 3);
            }
            else if(strncmp((buf+i), "/ax", 3) == 0)
            {
                strlcpy((output_string+j), "ax", 3);
            }
            else if(strncmp((buf+i), "/be", 3) == 0)
            {
                strlcpy((output_string+j), "be", 3);
            }
            i+=2;
            j+=2;
        }
        else if( buf[i] == 'a' ||
                 buf[i] == 'b' ||
                 buf[i] == 'g' ||
                 buf[i] == 'n' )
        {
            output_string[j++] = buf[i];
        }
        output_string[j++] = ',';
    }
    output_string[j-1] = '\0';

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioTransmitPowerSupported(int radioIndex, char *output_list)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex, ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (output_list == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "syscfg get TransmitPowerSupported");

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    for(int i = 0; buf[i] != '\0'; i++)
    {
        if(buf[i] == '\n')
        {
            if(!isdigit(buf[i+1]))
            {
                buf[i] = '\0';
                break;
            }
            buf[i] = ',';
        }
    }

    strlcpy(output_list, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

INT wifi_setApDTIMInterval(INT apIndex, INT dtimInterval)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
        struct hostapd_params params;
        char option[MAX_BUF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			apIndex,dtimInterval);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if ((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_DTIM_PERIOD,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &dtimInterval, sizeof(dtimInterval))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApDTIMInterval : %d failed\n", __func__, __LINE__, dtimInterval);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd), "syscfg set nl80211-vap-%s%d-dtim_period %d",
			AP_PREFIX, apIndex, dtimInterval);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	snprintf(option, sizeof(option), "%d", dtimInterval);
	params.name = "dtim_period";
	params.value = option;
	snprintf(conf_file,sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, &params, 1);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	if (!g_reload_oneshot) {
		ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}
		if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
		{
			return RETURN_ERR;
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioBasicDataTransmitRates(int radioIndex, char *TransmitRates)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    char aMode[MAX_BUF_SIZE] = {0};
    int apIndex, ret = 0;
    char BasicDataRates[MAX_BUF_SIZE]={0};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       radioIndex,TransmitRates);

    if (TransmitRates == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    for(int i = 0; TransmitRates[i] != '\0'; i++)
    {
        if(TransmitRates[i] == ',')
        {
            TransmitRates[i] = ' ';
        }
    }

    strlcpy(option, TransmitRates, sizeof(option));

    params.name = "basic_rates";
    params.value = option;

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(BasicDataRates, sizeof(BasicDataRates), "' %s'",option);
    params.name = "basic_rates";
    params.value = BasicDataRates;
    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApBasicAuthenticationMode(int apIndex, char *authMode)
{
	char conf_file[MAX_CONF_SIZE] = {0};
	struct hostapd_params list[4] = {0};
	char aMode[MAX_BUF_SIZE] = {0};
	char ieee8021x[MAX_BUF_SIZE] = {0};
	char wps_state[MAX_BUF_SIZE] = {0};
	char eap_server[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0, count = 2;
	BOOL wps_state_present;
	int default_wps_state = 0;
	int radio = 0, enable = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
			apIndex,authMode);

	if (authMode == NULL)
	{
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	ret = wifi_getApWpsEnable(apIndex, &wps_state_present);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-wps_state %d",AP_PREFIX, apIndex, wps_state_present);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	memset(buf, 0, sizeof(buf));


	if (strncmp(authMode, "None", 4) == 0)
	{
		strlcpy(eap_server, "1", 2);
		strlcpy(ieee8021x, "0", 2);
		strlcpy(aMode, "WPA-PSK", strlen("WPA-PSK")+1);
		count = 3;
	}
	else if ((strncmp(authMode, "PSKAuthentication", 17) == 0) ||
			(strncmp(authMode, "SharedAuthentication", 20) == 0))
	{
		snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-wps_state", AP_PREFIX, apIndex);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}

		default_wps_state = atoi(buf);
		if(default_wps_state)
		{
			strlcpy(wps_state, "2", 2);
		}
		else
		{
			strlcpy(wps_state, "0", 2);
		}
		strlcpy(eap_server, "1", 2);

		strlcpy(aMode, "WPA-PSK", strlen("WPA-PSK")+1);
		strlcpy(ieee8021x, "0", 2);
		count = 4;
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
	}
	else if (strncmp(authMode,"EAPAuthentication", 17) == 0)
	{
		strlcpy(wps_state, "0", 2);
		strlcpy(eap_server, "0", 2);
		strlcpy(aMode, "WPA-EAP", strlen("WPA-EAP")+1);
		strlcpy(ieee8021x, "1", 2);
		count = 4;
	}
	else if (strncmp(authMode,"SAEAuthentication", 17) == 0)
	{
		strlcpy(aMode, "SAE", strlen("SAE")+1);
		if(wps_state_present)
		{
			strlcpy(wps_state, "2", 2);
			strlcpy(eap_server, "1", 2);
			count = 4;
		}
		strlcpy(ieee8021x, "0", 2);
	}
	else if( strncmp(authMode, "SAETAuthentication", 18) == 0)
	{
		if(wps_state_present)
		{
			strlcpy(wps_state, "2", 2);
			strlcpy(eap_server, "1", 2);
			count = 4;
		}
		strlcpy(ieee8021x, "0", 2);
		strlcpy(aMode, "WPA-PSK SAE", strlen("WPA-PSK SAE")+1);
	}
	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	list[0].name = "ieee8021x";
	list[0].value = ieee8021x;
	list[1].name = "wpa_key_mgmt";
	list[1].value = aMode;
	if(count == 4)
	{
		list[2].name = "wps_state";
		list[2].value = wps_state;
		list[3].name = "eap_server";
		list[3].value = eap_server;
	}
	if(count == 3)
	{
		list[2].name = "eap_server";
		list[2].value = eap_server;
	}
	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, list, count);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	wifi_getApRadioIndex(apIndex, &radio);
	snprintf(cmd, sizeof(cmd), "syscfg get wireless.wifi%d.enable",radio);
	_syscmd(cmd, buf, sizeof(buf));
	enable = atoi(buf);
	if((strlen(buf) != 0) && (enable !=0))
	{
	    ret = qca_mapbsstype_status(apIndex);
	    if ((ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) {   // MESH skip bringing up of teardown vaps
	         return RETURN_OK;
	    }
	    snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE "
	    		"%s%d",AP_PREFIX,apIndex);
	    ret = _syscmd(cmd, buf, sizeof(buf));

	    if (ret == RETURN_ERR)
	    {
	    	return RETURN_ERR;
	    }

	    snprintf(cmd, sizeof(cmd), "wpa_cli -g /var/run/hostapd/global raw ADD "
	    		"bss_config=%s%d:%s", AP_PREFIX, apIndex, conf_file);
	    ret = _syscmd(cmd, buf, sizeof(buf));
	    if(ret == RETURN_ERR)
	    {
	    	return RETURN_ERR;
	    }
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_pushSSID(int apIndex, char *ssid)
{
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,apIndex,ssid);
    return wifi_setSSIDName(apIndex, ssid);
}

INT wifi_setRadioTrafficStatsRadioStatisticsEnable(INT radioIndex,BOOL enable)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex, ret = 0;
	int param = OL_SPECIAL_PARAM_SHIFT | OL_SPECIAL_PARAM_ENABLE_OL_STATS;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
			radioIndex,enable);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "%s%d", RADIO_PREFIX, radioIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd,0,sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-radio-%s%d-enable_ol_stats %d",
			RADIO_PREFIX, radioIndex, enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}


	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_CHAN_UTIL_ENAB, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0) {
		return RETURN_ERR;
	}


	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-chutil_enab %d",
			AP_PREFIX, apIndex, enable);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioOperatingFrequencyBand(int radioIndex, char *output_string)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex, ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if (output_string == NULL)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s%d/supported_bands | cut -b 1", RADIO_PREFIX, radioIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    if (atoi(buf) == 2)
    {
        strlcpy(output_string, "2.4GHz", 7);
    }
    else if (atoi(buf) == 5)
    {
        strlcpy(output_string, "5GHz", 5);
    }
    else if (atoi(buf) == 6)
    {
        strlcpy(output_string, "6GHz", 5);
    }
    else
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApWpsDevicePIN(int apIndex, unsigned long pin)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    char ap_pin[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%lu\n",__func__, __LINE__,
                       apIndex,pin);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    params.name = "ap_pin";
    snprintf(ap_pin, sizeof(ap_pin), "%lu", pin);
    params.value = ap_pin;

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d \n", __func__,__LINE__);
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
    	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApWpsDevicePIN(int apIndex, unsigned long *output_ulong)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_ulong == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "ap_pin", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    *output_ulong = (unsigned long) strtoul(buf, (char **) NULL, 10);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d ap_pin:%lu \n",__func__, __LINE__, output_ulong);
    return RETURN_OK;
}

int wifi_setApWpsConfigMethodsEnabled(int apIndex, char *methodString)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    struct hostapd_params params;
    char config_methods[MAX_BUF_SIZE] = {0};
    int first_method_flag = 0;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,methodString);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(strstr(methodString, "PushButton") && strstr(methodString, "Keypad"))
    {
        strlcpy(config_methods, "push_button keypad label display", sizeof(config_methods));
    }
    else if(strstr(methodString, "PushButton"))
    {
        strlcpy(config_methods, "push_button", sizeof(config_methods));
    }
    else if(strstr(methodString, "Keypad"))
    {
        strlcpy(config_methods, "keypad label display", sizeof(config_methods));
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid wps method");
        return RETURN_ERR;
    }

    params.name = "config_methods";
    params.value = config_methods;

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamWrite(conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (!g_reload_oneshot) {
    	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
    	{
        	return RETURN_ERR;
   	}
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApWpsConfigMethodsEnabled(int apIndex, char *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char config_methods[MAX_BUF_SIZE] = {0};
    int first_method_flag = 0;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n", __func__);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "config_methods", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if(strstr(buf, "push_button") && strstr(buf, "keypad"))
    {
        strlcpy(config_methods, "PushButton,Keypad,Label,Display", sizeof(config_methods));
    }
    else if(strstr(buf, "push_button"))
    {
        strlcpy(config_methods, "PushButton", sizeof(config_methods));
    }
    else if(strstr(buf, "keypad"))
    {
        strlcpy(config_methods, "Keypad,Label,Display", sizeof(config_methods));
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"No wps methods found in hostapd");
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d \n", __func__,__LINE__);
        return RETURN_ERR;
    }

    strlcpy(output_string, config_methods, sizeof(config_methods));
    //output_string = config_methods;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, output_string: %s Exiting %s:%d\n",output_string, __func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApSecurityPreSharedKey(int apIndex, char *preSharedKey)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    int len;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s\n",__func__, __LINE__,
                       apIndex,preSharedKey);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    int radioIndex = 0;
    wifi_getApRadioIndex(apIndex, &radioIndex);

    len = strlen(preSharedKey);

    if (len >= 8 && len <= 64)
    {
        params.name = "wpa_passphrase";
        strlcpy(option, preSharedKey, sizeof(option));
        params.value = option;

        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
        ret = qca_FileParamWrite(conf_file, &params, 1);

        if(ret == RETURN_ERR)
        {
           return RETURN_ERR;
        }

        ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

        if(ret == RETURN_ERR)
        {
           return RETURN_ERR;
        }

	if (!g_reload_oneshot) {
        	if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
        	{
           	    return RETURN_ERR;
        	}
	}
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Preshared key value \n");
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;

}

int wifi_getApSecurityPreSharedKey(int apIndex, char *output_string)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(output_string == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    int radioIndex = 0;
    wifi_getApRadioIndex(apIndex, &radioIndex);

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "wpa_passphrase", buf, sizeof(buf));
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(output_string, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d retur value: %s\n",__func__, __LINE__, output_string);
    return RETURN_OK;
}

INT wifi_setRadioTrafficStatsMeasure(INT radioIndex, wifi_radioTrafficStatsMeasure_t *input_struct)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char iface[MAX_BUF_SIZE] = {0};
	int apIndex, ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	snprintf(iface,sizeof(iface),"%s%d",AP_PREFIX,apIndex);
	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, iface, IEEE80211_PARAM_TRAFFIC_RATE,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,
					&(input_struct->radio_RadioStatisticsMeasuringRate), sizeof(input_struct->radio_RadioStatisticsMeasuringRate))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set value for radio_RadioStatisticsMeasuringRate : %u failed\n", __func__, __LINE__,input_struct->radio_RadioStatisticsMeasuringRate);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-set_traf_rate %d",
			AP_PREFIX, apIndex, input_struct->radio_RadioStatisticsMeasuringRate);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));

	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, iface, IEEE80211_PARAM_TRAFFIC_INTERVAL,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,
					&(input_struct->radio_RadioStatisticsMeasuringInterval), sizeof(input_struct->radio_RadioStatisticsMeasuringInterval))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set_value for traffic rate failed : %u failed\n", __func__, __LINE__,input_struct->radio_RadioStatisticsMeasuringInterval);
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-set_traf_int %d",
			AP_PREFIX, apIndex, input_struct->radio_RadioStatisticsMeasuringInterval);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getBasicTrafficStats(int apIndex,
                              wifi_basicTrafficStats_t *output_struct)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    FILE *fp;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!output_struct)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "apstats -v -i %s%d",AP_PREFIX, apIndex);

    fp = popen(cmd,"r");

    while(!feof(fp))
    {
        fgets(cmd,sizeof(buf),fp);

        if(strstr(cmd,"Tx Data Bytes")!=NULL)
        sscanf(cmd,"Tx Data Bytes = %lu",&(output_struct->wifi_BytesSent));

        if(strstr(cmd,"Rx Data Bytes")!=NULL)
        sscanf(cmd,"Rx Data Bytes = %lu",&(output_struct->wifi_BytesReceived));

        if(strstr(cmd,"Tx Data Packets")!=NULL)
        sscanf(cmd,"Tx Data Packets = %lu",&(output_struct->wifi_PacketsSent));

        if(strstr(cmd,"Rx Data Packets")!=NULL)
        sscanf(cmd,"Rx Data Packets = %lu",
               &(output_struct->wifi_PacketsReceived));
    }
    pclose(fp);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioOperationalDataTransmitRates(int radioIndex, char *output_rates)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "supported_rates", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    for(int i = 0; buf[i] != '\0'; i++)
    {
        if(buf[i] == ' ')
        {
            buf[i] = ',';
        }
    }

    strlcpy(output_rates, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioBasicDataTransmitRates(int radioIndex, char *output)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       radioIndex);

    if(!output)
    {
        RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "basic_rates", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    for(int i = 0; buf[i] != '\0'; i++)
    {
        if(buf[i] == ' ')
        {
            buf[i] = ',';
        }
    }

    strlcpy(output, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApBridgeInfo(int apIndex, CHAR *bridgeName, CHAR *IP, CHAR *subnet)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if(bridgeName == NULL || IP == NULL || subnet == NULL)
    {
        return RETURN_ERR;
    }

    snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    ret = qca_FileParamRead(conf_file, "bridge", buf, sizeof(buf));

    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    strlcpy(bridgeName, buf, sizeof(buf));

    snprintf(cmd, sizeof(cmd), "ifconfig %s | awk 'NR==2 {print $2}' "
             "| cut -d':' -f2", bridgeName);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    strlcpy(IP, buf, sizeof(buf));

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "ifconfig %s | awk 'NR==2 {print $4}' "
             "| cut -d':' -f2", bridgeName);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    strlcpy(subnet, buf, sizeof(buf));

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_setApBridgeInfo(int apIndex, char *bridgeName, char *IP, char *subnet)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char option[MAX_BUF_SIZE] = {0};
    struct hostapd_params params;
    BOOL set_flag = FALSE;
    int ret = 0;

    ret = qca_mapbsstype_status(apIndex);
    if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) { // MESH skip bringing up of teardown vaps
           return RETURN_OK;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%s:%s:%s\n",__func__,
                       __LINE__,apIndex,bridgeName,IP,subnet);

     char hostapd_file[MAX_BUF_SIZE];
    hostapd_file[0] = '\0';
    snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    if (vlan_ipc_reload == 1) {
	    if(qca_reloadAp(apIndex, hostapd_file) == RETURN_ERR)
	    {
		    return RETURN_ERR;
	    }
    }

#if 0  //This needs to be removed when we enable DMCLI_SUPPORT_TO_ADD_DELETE_VAP flag
    if(bridgeName)
    {
        strlcpy(option,bridgeName,sizeof(option));
        params.name = "bridge";
        params.value = option;

        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
        ret = qca_FileParamWrite(conf_file, &params, 1);

        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }

        ret = qca_hostapdProcessUpdate(apIndex, conf_file, &params, 1);

        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }

        if(qca_reloadAp(apIndex, conf_file)==RETURN_ERR)
        {
            return RETURN_ERR;
        }
        set_flag = TRUE;
    }
    else
    {
        snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
        ret = qca_FileParamRead(conf_file, "bridge", buf, sizeof(buf));

        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        strlcpy(bridgeName, buf, sizeof(buf));
    }
#endif

    if(IP)
    {
        snprintf(cmd, sizeof(cmd), "ifconfig %s %s up", bridgeName, IP);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
        set_flag = TRUE;
    }

    if(subnet)
    {
        snprintf(cmd, sizeof(cmd), "ifconfig %s netmask %s up",
                 bridgeName,subnet);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
        set_flag = TRUE;
    }

    if(set_flag)
    {
        wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
    }
    else
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_ERR;
    }
}

static int qca_getSubstrFromBuffer(char* buf, char *start,
                                   char end, char *value, int size)
{
    char* ps;
    char* pe = NULL;
    int len;

    ps = strstr(buf, start);
    if (!ps) {
        *value = 0;
        return -1;
    }

    ps += strlen(start);
    pe = strchr(ps, end);
    if (!pe && !(pe = strchr(ps, '\n')) && !(pe = strchr(ps, '\0'))) {
        *value = 0;
        return -1;
    }

    len = pe-ps;
    len = ((size > len) && (len > 0)) ? len+1 : size;
    strlcpy(value, ps, len);
    value[len - 1] = 0;

    return 0;
}


INT wifi_getNeighboringWiFiDiagnosticResult2(INT radioIndex, wifi_neighbor_ap2_t **neighbor_ap_array, unsigned int *output_array_size) // Tr181
{
    wifi_neighbor_ap2_t *pt = NULL;
    char buf[GLOBAL_BUF_SIZE] = {0}, cmd[MAX_CMD_SIZE] = {0};
    char *p, *bitRate, tmp[100], mode[32], Rate[256];
    int apIndex, index = 0, size = 0, get_value = 1, ret = 0, res = 0, i, numofchun = 0;

    static acsreport_s acsreport[MAX_ACS_CHAN];

    wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s: %d: Index: %d\n", __func__, __LINE__, radioIndex);

    if (!neighbor_ap_array || !output_array_size)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if (radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if (!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

    if ((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_START_ACS_REPORT,
                                         QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_value, sizeof(get_value))) < 0)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d set acs_report_value failed : %d \n", __func__, __LINE__, get_value);
        return RETURN_ERR;
    }

    sleep(20);

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "wifitool %s%d acsreport | tail -n +12", AP_PREFIX, apIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    qca_getSubstrFromBuffer(buf, "channels scanned for acs report is:  ", ' ', tmp, 64);

    res = strtol(tmp, (char **)NULL, 10);

    if ((res > 59) || (res < 0))    /* 59 channels for 6G */
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR, "Error: Number of channels are %d !!!", res);
        return RETURN_ERR;
    }

    if (!(p = strchr(buf, '-')))
    {
        return RETURN_ERR;
    }

    while (*(p) == '-')
    {
        p++;
    }

    p++;

    while (res > 0)
    {
        i = sscanf(p, "%d(%d ) %d %d %d %d %d %d %d",
                   &acsreport[numofchun].freq, &acsreport[numofchun].channel,
                   &acsreport[numofchun].BSS, &acsreport[numofchun].minrssi,
                   &acsreport[numofchun].maxrssi, &acsreport[numofchun].NF,
                   &acsreport[numofchun].Chload, &acsreport[numofchun].Specload,
                   &acsreport[numofchun].Sechan);

        while (*(p) != '\n')
        {
            p++;
        }

        p++;
        res--;
        numofchun++;

        if (res == 0 || numofchun >= MAX_ACS_CHAN)
        {
            break;
        }
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "iwlist %s%d scan", AP_PREFIX, apIndex);

    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    p = buf;

    while (p = strstr(p, "Cell"))   /* Neighboring Cell count */
    {
        size++;
        p += 5;
    }

    if (size > MAX_ACS_CHAN)
    {
        size = MAX_ACS_CHAN;
    }

    *output_array_size = size;

    *neighbor_ap_array = (wifi_neighbor_ap2_t *)calloc(*output_array_size, sizeof(wifi_neighbor_ap2_t));

    p = buf;

    for (index = 0, pt = *neighbor_ap_array; index < *output_array_size; index++, pt++)
    {

        char tmp[64], *ptr;

        p = strstr(p, "Cell");

        qca_getSubstrFromBuffer(p, "phy_mode=", '\n', mode, 32);
        qca_getSubstrFromBuffer(p, "Address: ", '\n', pt->ap_BSSID, 32);
        qca_getSubstrFromBuffer(p, "ESSID:", '\n', pt->ap_SSID, 32);
        qca_getSubstrFromBuffer(p, "Mode:", '\n', pt->ap_Mode, 64);

        qca_getSubstrFromBuffer(p, "(Channel ", ')', tmp, 64);
        pt->ap_Channel = (unsigned int)strtol(tmp, (char **)NULL, 10);

        qca_getSubstrFromBuffer(p, "Signal level=", ' ', tmp, 64);
        pt->ap_SignalStrength = (int)strtol(tmp, (char **)NULL, 10);

        qca_getSubstrFromBuffer(p, "Noise level=", ' ', tmp, 64);
        pt->ap_Noise = (int)strtol(tmp, (char **)NULL, 10);

        qca_getSubstrFromBuffer(p, "Encryption key:", '\n', pt->ap_SecurityModeEnabled, 64);
        qca_getSubstrFromBuffer(p, "Pairwise Ciphers (1) : ", '\n', pt->ap_EncryptionMode, 64);

	qca_getSubstrFromBuffer(p, "Frequency:", ' ', tmp, 16);

	if(atoi(tmp) == 2)
		strlcpy(pt->ap_OperatingFrequencyBand, "2.4GHz", sizeof(pt->ap_OperatingFrequencyBand));
	else if(atoi(tmp) == 5)
		strlcpy(pt->ap_OperatingFrequencyBand, "5GHz", sizeof(pt->ap_OperatingFrequencyBand));
	else
		strlcpy(pt->ap_OperatingFrequencyBand, "6GHz", sizeof(pt->ap_OperatingFrequencyBand));


        qca_getSubstrFromBuffer(p, "bcn_int=", '\n', tmp, 16);
        pt->ap_BeaconPeriod = (unsigned int)strtol(tmp, (char **)NULL, 10);

        qca_getSubstrFromBuffer(p, "Bit Rates:", 'E', Rate, 256);
        qca_getSubstrFromBuffer(p, "dtim_period=", '\n', tmp, 64);
        pt->ap_DTIMPeriod = (unsigned int)strtol(tmp, (char **)NULL, 10);

        int l = strlen(Rate);

        for (int i = 0; i < l; i++)
        {
            if (Rate[i] == ';')
            {
                Rate[i] = ',';
            }
        }

        bitRate = strtok_r(Rate, "\r\n", &ptr);

        pt->ap_SupportedDataTransferRates[0] = ' ';
        pt->ap_SupportedDataTransferRates[1] = 0;
        strlcat(pt->ap_SupportedDataTransferRates, bitRate, sizeof(pt->ap_SupportedDataTransferRates));

        bitRate = strtok_r(NULL, "\r\n", &ptr);

        while (bitRate)
        {
            strlcat(pt->ap_SupportedDataTransferRates, ", ", sizeof(pt->ap_SupportedDataTransferRates));

            while (*bitRate == ' ')
            {
                bitRate++;
            }
            strlcat(pt->ap_SupportedDataTransferRates, bitRate, sizeof(pt->ap_SupportedDataTransferRates));
            bitRate = strtok_r(NULL, "\r\n", &ptr);
        }

        if (strncmp(pt->ap_SecurityModeEnabled, "off", strlen("off")) == 0)
            strlcpy(pt->ap_EncryptionMode, "None", sizeof(pt->ap_EncryptionMode));

        for (i = 0; i < QCA_MAX_PHYMODE; i++)
        {
            if (global_params.g_ieee80211_phymode_str[i] != NULL && strncmp(global_params.g_ieee80211_phymode_str[i], mode, strlen(mode)) == 0)
            {
                break;
            }
        }

        if (i <= 8 || i == 15 || i == 22 || i == 23 || i == 33 || i == 34)
        {
            strlcpy(pt->ap_OperatingChannelBandwidth, "20MHz",
                    sizeof(pt->ap_OperatingChannelBandwidth));
        }
        else if ((i > 8 && i < 15) || (i > 15 && i <= 18) || (i > 23 && i <= 29) || (i > 34 && i <= 40))
        {
            strlcpy(pt->ap_OperatingChannelBandwidth, "40MHz",
                    sizeof(pt->ap_OperatingChannelBandwidth));
        }
        else if (i == 19 || i == 21 || i == 30 || i == 32 || i == 41)
        {
            strlcpy(pt->ap_OperatingChannelBandwidth, "80MHz",
                    sizeof(pt->ap_OperatingChannelBandwidth));
        }
        else if (i == 43)
        {
            strlcpy(pt->ap_OperatingChannelBandwidth, "320MHz",
                    sizeof(pt->ap_OperatingChannelBandwidth));
        }
        else
        {
            strlcpy(pt->ap_OperatingChannelBandwidth, "160MHz",
                    sizeof(pt->ap_OperatingChannelBandwidth));
        }

	if (i == 1 || i == 5)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "a", sizeof(pt->ap_OperatingStandards));
        }
        else if (i == 2)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "b", sizeof(pt->ap_OperatingStandards));
        }
        else if (i == 3 || i == 6)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "g", sizeof(pt->ap_OperatingStandards));
        }
        else if (i == 7 || i == 9 || i == 10 || i == 14)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "na", sizeof(pt->ap_OperatingStandards));
        }
        else if (i == 8 || i == 11 || i == 12 || i == 13)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "ng", sizeof(pt->ap_OperatingStandards));
        }
        else if (i > 21 && i <= 32)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "ax", sizeof(pt->ap_OperatingStandards));
        }
        else if (i > 32 && i <= 43)
        {
            strlcpy(pt->ap_OperatingStandards,
			    "be", sizeof(pt->ap_OperatingStandards)); 
        }
        else
        {
            strlcpy(pt->ap_OperatingStandards,
			    "ac", sizeof(pt->ap_OperatingStandards));
        }

        strlcpy(pt->ap_SupportedStandards, pt->ap_OperatingStandards, sizeof(pt->ap_SupportedStandards));
        strlcpy(pt->ap_BasicDataTransferRates, "1, 2, 5.5, 11, 6, 9, 12, 18, 24, 36, 48, 54", sizeof(pt->ap_BasicDataTransferRates));

        for (i = 0; i < numofchun; i++)
        {
            if (pt->ap_Channel == acsreport[i].channel)
            {
                pt->ap_ChannelUtilization = acsreport[i].Chload;
                wifi_hal_dbg_print(WIFI_HAL_ERR, "chanid %d; chan %d\n", i, acsreport[i].channel);
            }
        }

        if (p != NULL)
            p += 5;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK, Exiting %s:%d\n", __func__, __LINE__);
    return RETURN_OK;
}


INT wifi_getApBasicAuthenticationMode(INT apIndex, CHAR *authMode)
{
    char conf_file[MAX_CONF_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    char securityType[MAX_BUF_SIZE] = {0};
    int ret;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(authMode == NULL)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    ret = wifi_getApBeaconType(apIndex, securityType);
    if(ret == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (strncmp(securityType,"None", strlen("None")) == 0)
    {
        strlcpy(authMode, "None", strlen("None")+1);
        return RETURN_OK;
    }
    snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
    if(qca_FileParamRead(conf_file, "wpa_key_mgmt", buf, sizeof(buf))==RETURN_ERR)
    {
        return RETURN_ERR;
    }
    if(strncmp(buf, "WPA-PSK", sizeof(buf)) == 0)
    {
        strlcpy(authMode, "SharedAuthentication",
                strlen("SharedAuthentication")+1);
    }
    else if(strncmp(buf, "WPA-EAP", sizeof(buf)) == 0)
    {
        strlcpy(authMode, "EAPAuthentication",
                strlen("EAPAuthentication")+1);
    }
    else if(strncmp(buf, "SAE", sizeof(buf)) == 0)
    {
       strlcpy(authMode, "SAEAuthentication",
                strlen("SAEAuthentication")+1);
    }
    else if(strncmp(buf, "WPA-PSK SAE", sizeof(buf)) == 0)
    {
	    strlcpy(authMode, "SAETAuthentication",strlen("SAETAuthentication")+1);
    }
    else
    {
        strlcpy(authMode, "None", strlen("None")+1);
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d return value: %s\n",
		       __func__, __LINE__, authMode);
    return RETURN_OK;
}

int wifi_kickAssociatedDevice(int apIndex, wifi_device_t *device)
{
    int ret = 0;
    char buf[MAX_BUF_SIZE] = {0};
    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,apIndex);

    if(!isValidAPIndex(apIndex))
    {
       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
       return RETURN_ERR;
    }

    snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x",
             device->wifi_devMacAddress[0], device->wifi_devMacAddress[1],
             device->wifi_devMacAddress[2], device->wifi_devMacAddress[3],
             device->wifi_devMacAddress[4], device->wifi_devMacAddress[5]);
    ret = wifi_kickApAssociatedDevice(apIndex, buf);
    if(ret == RETURN_ERR)
    {
       return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getApWMMCapability(int apIndex, unsigned char *output)
{
    return RETURN_ERR;
}

int  wifi_startHostApd()
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    snprintf(cmd,sizeof(cmd),"systemctl start hostapd.service");
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 1 > /var/Get2gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 1 > /var/Get5gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 1 > /var/GetPub2gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret =  _syscmd("echo 1 > /var/GetPub5gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 1 > /var/Get2gRadioEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 1 > /var/Get5gRadioEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int  wifi_stopHostApd()
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    snprintf(cmd,sizeof(cmd),"killall hostapd");
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/Get2gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/Get5gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/GetPub2gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/GetPub5gssidEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/Get2gRadioEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    ret = _syscmd("echo 0 > /var/Get5gRadioEnable.txt", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getAssociatedDeviceDetail(int apIndex, int devIndex, wifi_device_t *output_struct)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char assocArray[MAX_BUF_SIZE]={0};
    int ret = 0;
    int i=0;
    unsigned int iMac[6];

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,
                       apIndex, devIndex);

    snprintf(cmd,sizeof(cmd),"wlanconfig %s%d list sta | grep -v HTCAP | cut "
             "-d' ' -f1", AP_PREFIX,apIndex);
    ret = _syscmd(cmd, assocArray, sizeof(assocArray));

    if ((ret != 0) && (strlen(assocArray) == 0))
    {
        return RETURN_ERR;
    }

    if (strlen(assocArray) < 17)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid mac address \n");
        return RETURN_ERR;
    }

    sscanf(assocArray, "%x:%x:%x:%x:%x:%x", &iMac[0], &iMac[1], &iMac[2],
           &iMac[3], &iMac[4], &iMac[5]);

    for(i = 0; i < 6; i ++)
    {
        output_struct->wifi_devMacAddress[i] = (unsigned char)iMac[i];
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_BTMQueryRequest_callback_register(unsigned int apIndex, wifi_BTMQueryRequest_callback btmQueryCallback, wifi_BTMResponse_callback btmResponseCallback)
{
        return RETURN_ERR;
}

int wifi_cancelApWPS(int apIndex)
{
	char cmd[MAX_CMD_SIZE];
	char buf[MAX_BUF_SIZE]={0};
	char ctrl_interface[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	int ret = 0;

	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamRead(conf_file,"ctrl_interface",ctrl_interface,
			sizeof(ctrl_interface));
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error reading 'ctrl_interface' param "
				"from %s", conf_file);
		return RETURN_ERR;
	}
	snprintf(cmd, sizeof(cmd), "hostapd_cli -p %s -i %s%d wps_cancel", ctrl_interface, AP_PREFIX, apIndex);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Executing command : %s", cmd);
	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to Execute command : %s", cmd);
		return RETURN_ERR;
	}

	if((strstr(buf, "OK"))!=NULL)
	{
		return RETURN_OK;

	}
	else
	{
		return RETURN_ERR;
	}
}
int wifi_cancelRMBeaconRequest(unsigned int apIndex, unsigned char dialogToken)
{
        return RETURN_ERR;
}

int wifi_createHostApdConfig(int apIndex, unsigned char createWpsCfg)
{

	char cmd[MAX_CMD_SIZE] = {0};
	char def_hostapd_file[MAX_BUF_SIZE], hostapd_file[MAX_BUF_SIZE];
	char buf[MAX_BUF_SIZE] = {0};
	char output_string[MAX_CMD_SIZE] = {0};
	int ret;
	def_hostapd_file[0] = '\0';
	struct hostapd_params list[4];

	snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf",DEFAULT_HOSTAPD_AP_CONF, apIndex);
	hostapd_file[0] = '\0';
	snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);
	if( access(hostapd_file, F_OK) != -1 ) {
		wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: %s file allready exits!!\n", __func__,hostapd_file);
	}
	else{
		//wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: %s file does not exits. Preparing from %sfile\n",__func__, hostapd_file, def_hostapd_file);
		snprintf(cmd, sizeof(cmd), "cp %s %s", def_hostapd_file, hostapd_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			return RETURN_ERR;
		}
	}
	memset(cmd, 0, sizeof(cmd));
	ret = qca_FileParamRead(hostapd_file, "wps_state", buf, sizeof(buf));
	if(atoi(buf) != 0)
	{
		snprintf(output_string,sizeof(output_string), "Configured");
	}
	else
	{
		snprintf(output_string, sizeof(output_string), "Notconfigured");
	}
	if(createWpsCfg)
	{
		if (!strcmp(output_string,"Configured"))
		{
			return RETURN_OK;
		}
		else if (!strcmp(output_string,"Notconfigured")) {
			list[0].name = "wps_state";
			list[0].value = "2";
			list[1].name = "eap_server";
			list[1].value = "1";
			ret = qca_FileParamWrite(hostapd_file, list, 2);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
			ret = qca_hostapdProcessUpdate(apIndex, hostapd_file, list, 2);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
		}
		else {
			return RETURN_ERR;
		}
		if (!g_reload_oneshot) {
			if(qca_reloadAp(apIndex, hostapd_file) == RETURN_ERR)
			{
				return RETURN_ERR;
			}
		}

		return RETURN_OK;
	}
	else
	{
		if (!strcmp(output_string,"Configured"))
		{
			list[0].name = "wps_state";
			list[0].value = "0";
			list[1].name = "eap_server";
			list[1].value = "0";
			ret = qca_FileParamWrite(hostapd_file, list, 2);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
			ret = qca_hostapdProcessUpdate(apIndex, hostapd_file, list, 2);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
#if 0
			snprintf(cmd, sizeof(cmd), "sed -i '/wps_*/d' %s",hostapd_file);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0))
			{
				return RETURN_ERR;
			}
			memset(cmd, 0, sizeof(cmd));
#endif
		}
		else if (!strcmp(output_string,"Notconfigured")) {
			return RETURN_OK;
		}
		else {
			return RETURN_ERR;
		}
	}
	if (!g_reload_oneshot) {
		if(qca_reloadAp(apIndex, hostapd_file) == RETURN_ERR)
		{
			return RETURN_ERR;
		}
	}
	return RETURN_OK;
}

static INT getAssociatedDeviceMaxTxRxRate(INT apIndex, wifi_associated_dev3_t *dev, struct ieee80211req_sta_info *info)
{
       unsigned int tx_chain, rx_chain;
       char guard[64];

       int radioIndex = 0;
       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:Enter\n", __func__, __LINE__);

       if (strcmp(dev->cli_OperatingStandard, "a") == 0) {
               dev->cli_MaxDownlinkRate = 54;
               dev->cli_MaxUplinkRate = 54;
       } else if (strcmp(dev->cli_OperatingStandard, "b") == 0) {
               dev->cli_MaxDownlinkRate = 11;
               dev->cli_MaxUplinkRate = 11;
       } else if (strcmp(dev->cli_OperatingStandard, "g") == 0) {
               dev->cli_MaxDownlinkRate = 54;
               dev->cli_MaxUplinkRate = 54;
       } else {

               tx_chain = info->isi_nss & 0x0f;
               rx_chain = (info->isi_nss >> 4) & 0x0f;
               wifi_getApRDKRadioindex(apIndex,&radioIndex);

               if (wifi_getRadioGuardInterval(radioIndex, guard) != RETURN_OK) {
                       wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Error getting guard interval setting to 800nsec\n", __func__, __LINE__);
                       strlcpy(guard, "800nsec", 64);
               }

               wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:Standard:%s Bandwidth:%s Guard:%s Tx Chain:%d Rx Chain:%d\n", __func__, __LINE__,
                               dev->cli_OperatingStandard, dev->cli_OperatingChannelBandwidth, guard, tx_chain, rx_chain);

               if (strcmp(dev->cli_OperatingStandard, "n") == 0) {
                       if (strcmp(dev->cli_OperatingChannelBandwidth, "20") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 72;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 144;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 217;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 289;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 72;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 144;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 217;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 289;
                                       }
                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 65;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 130;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 195;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 260;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 65;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 130;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 195;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 260;
                                       }

                               }

                       } else if (strcmp(dev->cli_OperatingChannelBandwidth, "40") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 150;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 300;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 450;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 600;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 150;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 300;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 450;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 600;
                                       }

                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 135;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 270;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 405;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 540;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 135;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 270;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 405;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 540;
                                       }

                               }

                       }

               } else if (strcmp(dev->cli_OperatingStandard, "ac") == 0) {
                       if (strcmp(dev->cli_OperatingChannelBandwidth, "20") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 87;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 173;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 289;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 347;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 347;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 347;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 347;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 347;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 87;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 173;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 289;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 347;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 347;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 347;
                                       }

                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 78;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 156;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 260;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 312;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 312;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 312;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 312;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 312;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 78;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 156;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 260;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 312;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 312;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 312;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 312;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 312;
                                       }

                               }

                       } else if (strcmp(dev->cli_OperatingChannelBandwidth, "40") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 200;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 400;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 600;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 800;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 800;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 800;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 800;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 800;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 200;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 400;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 600;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 800;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 800;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 800;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 800;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 800;
                                       }

                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 180;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 360;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 540;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 720;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 720;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 720;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 720;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 720;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 180;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 360;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 540;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 720;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 720;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 720;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 720;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 720;
                                       }

                               }

                       } else if (strcmp(dev->cli_OperatingChannelBandwidth, "80") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 433;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 867;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 1300;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 1733;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 2167;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 2340;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 3033;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 3467;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 433;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 867;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 1300;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 1733;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 2167;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 2340;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 3033;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 3467;
                                       }


                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 390;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 780;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 1170;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 1560;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 1950;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 2106;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 2730;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 3120;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 390;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 780;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 1170;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 1560;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 1950;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 2106;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 2730;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 3102;
                                       }

                               }

                       } else if (strcmp(dev->cli_OperatingChannelBandwidth, "160") == 0) {
                               if (strcmp(guard, "400nsec") == 0) {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 867;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 1733;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 2340;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 3467;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 4333;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 5200;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 6067;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 6933;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 867;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 1733;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 2340;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 3467;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 4333;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 5200;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 6067;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 6933;
                                       }


                               } else {
                                       if (tx_chain == 1) {
                                               dev->cli_MaxUplinkRate = 780;
                                       } else if (tx_chain == 2) {
                                               dev->cli_MaxUplinkRate = 1560;
                                       } else if (tx_chain == 3) {
                                               dev->cli_MaxUplinkRate = 2106;
                                       } else if (tx_chain == 4) {
                                               dev->cli_MaxUplinkRate = 3120;
                                       } else if (tx_chain == 5) {
                                               dev->cli_MaxUplinkRate = 3900;
                                       } else if (tx_chain == 6) {
                                               dev->cli_MaxUplinkRate = 4680;
                                       } else if (tx_chain == 7) {
                                               dev->cli_MaxUplinkRate = 5460;
                                       } else if (tx_chain == 8) {
                                               dev->cli_MaxUplinkRate = 6240;
                                       }

                                       if (rx_chain == 1) {
                                               dev->cli_MaxDownlinkRate = 780;
                                       } else if (rx_chain == 2) {
                                               dev->cli_MaxDownlinkRate = 1560;
                                       } else if (rx_chain == 3) {
                                               dev->cli_MaxDownlinkRate = 2106;
                                       } else if (rx_chain == 4) {
                                               dev->cli_MaxDownlinkRate = 3120;
                                       } else if (rx_chain == 5) {
                                               dev->cli_MaxDownlinkRate = 3900;
                                       } else if (rx_chain == 6) {
                                               dev->cli_MaxDownlinkRate = 4680;
                                       } else if (rx_chain == 7) {
                                               dev->cli_MaxDownlinkRate = 5460;
                                       } else if (rx_chain == 8) {
                                               dev->cli_MaxDownlinkRate = 6240;
                                       }

                               }

                       }

               }
       }

       return RETURN_OK;
}


INT getInstantaneousNoiseFloor(INT apIndex, INT *output)
{
        INT status = RETURN_OK;
        char cmd[64] = {0};
        char buf[1024];
        char substr[64] = {0};
        char *saveptr = substr;
        char tmp[64]    = {0};
        int nf_backup[2] = {0};
        int ret = 0;
        int get_channf = 0;

        if (!output)
                return RETURN_ERR;

        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invoked: apIndex=%d\n", apIndex);

        memset(buf, 0, sizeof(buf));
        snprintf(buf , sizeof(buf), "%s%d", AP_PREFIX, apIndex);

        if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_CHAN_NOISE,
                                        QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &get_channf, sizeof(get_channf))) < 0)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR, "%s%d get chan_nf : %d failed\n", __func__, __LINE__, get_channf);
                return RETURN_ERR;
        }
        *output = get_channf;

        wifi_hal_dbg_print(WIFI_HAL_ERR,"output = %d\n", *output);

	return status;
}

INT wifi_getApAssociatedDeviceStatistics(INT apIndex, wifi_associated_dev3_t *dev)
{
       struct iwreq iwr;
       int sock;
       struct ieee80211req_sta_stats stats = {0};
       const struct ieee80211_nodestats *ns = &stats.is_stats;
       memset(&iwr, 0, sizeof(iwr));
       snprintf(iwr.ifr_name, sizeof(iwr.ifr_name), "%s%d", AP_PREFIX, apIndex);

       iwr.u.data.pointer = (void *)&stats;
       iwr.u.data.length = sizeof(stats);
       memcpy(stats.is_u.macaddr, dev->cli_MACAddress, IEEE80211_ADDR_LEN);

       sock = socket(AF_INET, SOCK_DGRAM, 0);

       if (sock < 0) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Error creating ioct socket\n", __func__, __LINE__);
               return RETURN_ERR;
       }

       if (ioctl(sock, IEEE80211_IOCTL_STA_STATS, &iwr) != 0) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Error in ioctl\n", __func__, __LINE__);
               close(sock);
               return RETURN_ERR;
       }

       close(sock);

       dev->cli_PacketsSent = ns->ns_tx_data;
       dev->cli_BytesSent = ns->ns_tx_bytes;
       dev->cli_PacketsReceived = ns->ns_rx_data;
       dev->cli_BytesReceived = ns->ns_rx_bytes;
       dev->cli_ErrorsSent = ns->ns_tx_discard;
       dev->cli_Disassociations = ns->ns_rx_disassoc;
       dev->cli_AuthenticationFailures = ns->ns_rx_deauth;
       dev->cli_Associations = 1;
       dev->cli_RetransCount = ns->ns_retry_count;
       dev->cli_RetryCount = ns->ns_retry_count;
       dev->cli_FailedRetransCount = ns->ns_failed_retry_count;
       dev->cli_MultipleRetryCount = ns->ns_multiple_retry_count;

       return RETURN_OK;
}

INT wifi_getApAssociatedDeviceCapableSpatialStream(int apIndex, char *clientMacAddress, unsigned int *output_int)
{
       char cmd[MAX_CMD_SIZE] = {0};
       char buf[MAX_CMD_SIZE] = {0};
       int ret = 0;

       wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, apIndex);

       if(!isValidAPIndex(apIndex))
       {
              wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Wrong ap index:%d\n", __func__, __LINE__, apIndex);
              return RETURN_ERR;
       }

       memset(cmd, 0, sizeof(cmd));
       memset(buf, 0, sizeof(buf));

       snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta | grep -B 0 -A 12 %s | tr -s ' ' | cut -d' ' -f24 | grep -v -e '^[[:space:]]*$'", AP_PREFIX, apIndex, clientMacAddress);

       ret =  _syscmd(cmd, buf,sizeof(buf));
       if((ret !=0) && (strlen(buf) == 0))
       {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d: Failed to fetch spatial stream value: apIndex: %d\n", __func__, __LINE__, apIndex);
               return RETURN_ERR;
       }

       *output_int = atoi(buf);

       return RETURN_OK;
}

INT wifi_getApAssociatedClientDiagnosticResult(INT apIndex, char *mac_addr, wifi_associated_dev3_t *dev_conn)
{
       struct iwreq iwr;
       int sock, nf = -95, len = MAX_BUF_SIZE;
       unsigned int i, num_sta = 0;
       struct ieee80211req_sta_info *sta_info;
       u_int32_t buflen = 0;
       u_int8_t *buf = NULL;
       u_int8_t *cp = buf;
       char phy_mode[128];
       char str_mac[12];
       int found_match = 0;

       if ((apIndex < 0) || (apIndex >= 16)) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Wrong ap index:%d\n", __func__, __LINE__, apIndex);
               return RETURN_ERR;
       }

       memset(&iwr, 0, sizeof(iwr));
       snprintf(iwr.ifr_name, sizeof(iwr.ifr_name), "ath%d", apIndex);

       buflen = LIST_STATION_IOC_ALLOC_SIZE;
       buf = (u_int8_t *)malloc(buflen);
       iwr.u.data.pointer = buf;
       iwr.u.data.length = buflen;
       iwr.u.data.flags = 0;
       memset(buf, 0, LIST_STATION_IOC_ALLOC_SIZE);

       sock = socket(AF_INET, SOCK_DGRAM, 0);  //ioctl init.
       if (sock < 0) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Error creating ioct socket\n", __func__, __LINE__);
	       free(buf);
               return RETURN_ERR;
       }
       if (ioctl(sock, IEEE80211_IOCTL_STA_INFO, &iwr) != 0) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Error in ioctl\n", __func__, __LINE__);
               close(sock);
	       free(buf);
               return RETURN_ERR;
       }
       len = iwr.u.data.length;

       wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:%d ioctl success length:%d\n", __func__, __LINE__, len);

       if (len < sizeof(struct ieee80211req_sta_info)) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:No devices are associated on apIndex:%d\n", __func__, __LINE__, apIndex);
               close(sock);
	       free(buf);
               return RETURN_OK;
       }

       cp = buf;
       sta_info = (struct ieee80211req_sta_info *)cp;
       while (len >= sizeof(struct ieee80211req_sta_info)) {
               num_sta++;
               len -= sta_info->isi_len;
               cp += sta_info->isi_len;
               sta_info = (struct ieee80211req_sta_info *)cp;
       }

       cp = buf;
       sta_info = (struct ieee80211req_sta_info *)cp;

       getInstantaneousNoiseFloor(apIndex, &nf);

       for (i = 0; i < num_sta; i++) {
               if(mac_addr == NULL){
                       close(sock);
		       free(buf);
                       return RETURN_OK;
               }
               snprintf(str_mac, sizeof(str_mac), "%02x%02x%02x%02x%02x%02x", sta_info->isi_macaddr[0], sta_info->isi_macaddr[1],
                               sta_info->isi_macaddr[2], sta_info->isi_macaddr[3], sta_info->isi_macaddr[4], sta_info->isi_macaddr[5]);

               for (int var = 0; var < 6; var++)
                        wifi_hal_dbg_print(WIFI_HAL_DBG, "MAC addr: %02x", sta_info->isi_macaddr[var]);


                wifi_hal_dbg_print(WIFI_HAL_DBG, "mac string : %s\n", mac_addr);

               if(!strncasecmp(mac_addr, str_mac, MACADDRESS_SIZE))
               {
                       found_match = 1;
                       break;
               }
               else
               {
                       cp += sta_info->isi_len;
                       sta_info = (struct ieee80211req_sta_info *)cp;
               }
       }
       if(found_match == 0){
               close(sock);
	       free(buf);
               return RETURN_OK;
       }

       memset(dev_conn, 0, sizeof(wifi_associated_dev3_t));
       memcpy(dev_conn->cli_MACAddress, sta_info->isi_macaddr, sizeof(mac_address_t));

       // get per node statistics
       wifi_getApAssociatedDeviceStatistics(apIndex, dev_conn);

       dev_conn->cli_LastDataDownlinkRate = (sta_info->isi_txratekbps == 0) ? (sta_info->isi_rates[sta_info->isi_txrate] & IEEE80211_RATE_VAL)/2:sta_info->isi_txratekbps/1000;
       dev_conn->cli_LastDataUplinkRate = sta_info->isi_rxratekbps/1000;
       dev_conn->cli_SNR = sta_info->isi_rssi;
       dev_conn->cli_RSSI = sta_info->isi_rssi - 95;
       dev_conn->cli_SignalStrength = sta_info->isi_rssi + nf;
       dev_conn->cli_MinRSSI = sta_info->isi_min_rssi;
       dev_conn->cli_MaxRSSI = sta_info->isi_max_rssi;

       if (sta_info->isi_stamode < 22) {
               strlcpy(phy_mode, global_params.g_ieee80211_phymode_str[sta_info->isi_stamode], sizeof(phy_mode));
       } else {
               strlcpy(phy_mode, "IEEE80211_MODE_11B", sizeof(phy_mode));
       }

       wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d: phy mode:%s\n", __func__, __LINE__, global_params.g_ieee80211_phymode_str[sta_info->isi_stamode]);

       if (strstr(phy_mode, "11AC") != NULL) {
               strlcpy(dev_conn->cli_OperatingStandard, "ac", sizeof(dev_conn->cli_OperatingStandard));
       } else if (strstr(phy_mode, "11N") != NULL) {
               strlcpy(dev_conn->cli_OperatingStandard, "n", sizeof(dev_conn->cli_OperatingStandard));
       } else if (strstr(phy_mode, "11A") != NULL) {
               strlcpy(dev_conn->cli_OperatingStandard, "a", sizeof(dev_conn->cli_OperatingStandard));
       } else if (strstr(phy_mode, "11G") != NULL) {
               strlcpy(dev_conn->cli_OperatingStandard, "g", sizeof(dev_conn->cli_OperatingStandard));
       } else if (strstr(phy_mode, "11B") != NULL) {
               strlcpy(dev_conn->cli_OperatingStandard, "b", sizeof(dev_conn->cli_OperatingStandard));
       }

       if ((strstr(phy_mode, "160") != NULL) || (strstr(phy_mode, "80_80") != NULL)) {
               strlcpy(dev_conn->cli_OperatingChannelBandwidth, "160", sizeof(dev_conn->cli_OperatingChannelBandwidth));
       } else if (strstr(phy_mode, "VHT80") != NULL) {
               strlcpy(dev_conn->cli_OperatingChannelBandwidth, "80", sizeof(dev_conn->cli_OperatingChannelBandwidth));
       } else if (strstr(phy_mode, "40") != NULL) {
               strlcpy(dev_conn->cli_OperatingChannelBandwidth, "40", sizeof(dev_conn->cli_OperatingChannelBandwidth));
       } else if (strstr(phy_mode, "20") != NULL) {
               strlcpy(dev_conn->cli_OperatingChannelBandwidth, "20", sizeof(dev_conn->cli_OperatingChannelBandwidth));
       } else {
               strlcpy(dev_conn->cli_OperatingChannelBandwidth, "20", sizeof(dev_conn->cli_OperatingChannelBandwidth));
       }

       wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d: phy mode:%s\n", __func__, __LINE__, global_params.g_ieee80211_phymode_str[sta_info->isi_stamode]);
       getAssociatedDeviceMaxTxRxRate(apIndex, dev_conn, sta_info);

       close(sock);
       free(buf);
       return RETURN_OK;
}

int wifi_getApAssociatedDeviceDiagnosticResult(int apIndex, wifi_associated_dev_t **associated_dev_array, unsigned int *output_array_size)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_CMD_SIZE] = {0};
	int num_of_client = 0;
	char mac[20] = {0};
	char Band_width[10] = {0};
	char *ipaddr = NULL;
	int ret = 0;
	int ctrl_interface = 0;
	int Auth_Attempt,Auth_Success;
	unsigned int Rx_Retries,Tx_Retries;
	unsigned int get_nss;
	int i=0;
	FILE *fp = NULL;

	if(!isValidAPIndex(apIndex))
	{
		return RETURN_ERR;
	}
	ret = wifi_getApRadioIndex(apIndex,&ctrl_interface);
	if(ret != 0) {
		return RETURN_ERR;
	}
#if 0
	if(apIndex == 0 || apIndex == 2 || apIndex == 4 || apIndex == 14 )
		ctrl_interface = 0;
	else if(apIndex == 1 || apIndex == 3 || apIndex == 5 || apIndex == 15 )
		ctrl_interface = 2;
	else
		ctrl_interface = 1;
#endif

	wifi_associated_dev_t *cli_stats = NULL;

	snprintf(cmd, sizeof(cmd), "hostapd_cli -p /var/run/hostapd-wifi%d -i %s%d all_sta | grep dot11RSNAStatsSTAAddress | wc -l", ctrl_interface, AP_PREFIX, apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if((ret != 0) && (strlen(buf) == 0)) {
		return RETURN_ERR;
	}

	*output_array_size = atoi(buf);
	num_of_client = atoi(buf);
	cli_stats = (wifi_associated_dev_t *)malloc( num_of_client * sizeof(wifi_associated_dev_t));

	*associated_dev_array = cli_stats;

	for(int num = 0 ; num < num_of_client; ++num)
	{
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));


		//getting connected devices MAC-ADDRESS
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p /var/run/hostapd-wifi%d -i %s%d all_sta | grep dot11RSNAStatsSTAAddress | cut -d '=' -f2 | sed '%dq;d'", ctrl_interface, AP_PREFIX, apIndex, num+1 );
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret != 0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}

		for( i = 0; i <= 16; i++)
		{
			mac[i] = buf[i];
		}

		sscanf(buf, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx", &cli_stats[num].cli_MACAddress[0],&cli_stats[num].cli_MACAddress[1],&cli_stats[num].cli_MACAddress[2],&cli_stats[num].cli_MACAddress[3],&cli_stats[num].cli_MACAddress[4],&cli_stats[num].cli_MACAddress[5]);


		// get Operating Channel Bandwidth
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg show | grep  nl80211-phyMode-%s%d-mode= | cut -d '=' -f2 | cut -b 6-", AP_PREFIX, apIndex);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		for(i =0; i < (strlen(buf)-1); i++)
		{
			Band_width[i] = buf[i];
		}
		strlcat(Band_width,"MHZ",3);
		strlcpy(cli_stats[num].cli_OperatingChannelBandwidth, Band_width, sizeof(cli_stats[num].cli_OperatingChannelBandwidth));
		memset(Band_width, 0, sizeof(Band_width));


		// Get Associated SNR VAlue
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta | grep -B 0 -A 12 %s | grep SNR | cut -d ':' -f2 | cut -b 2-", AP_PREFIX, apIndex, mac);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret != 0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_SNR = atoi(buf);


		//get Associated Device IPADDRESS
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd),"grep -i %s /nvram/dnsmasq.leases | cut -d ' ' -f3", mac);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret != 0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		strlcpy(&cli_stats[num].cli_IPAddress, buf, sizeof(cli_stats[num].cli_IPAddress));


		// Get Associated Devices sent bytes
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p /var/run/hostapd-wifi%d -i %s%d sta %s | grep tx_bytes= | cut -d '=' -f2",ctrl_interface, AP_PREFIX, apIndex, mac);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret != 0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_BytesSent = atoi(buf);


		// Get Associated Devices Received bytes
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p /var/run/hostapd-wifi%d -i %s%d sta %s | grep rx_bytes= | cut -d '=' -f2", ctrl_interface, AP_PREFIX, apIndex, mac);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret != 0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_BytesReceived = atoi(buf);


		// Get Associated cli_LastDataDownlinkRate
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "hostapd_cli -p /var/run/hostapd-wifi%d -i %s%d sta %s | grep tx_rate_info= | cut -d '=' -f2", ctrl_interface, AP_PREFIX, apIndex, mac);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_LastDataDownlinkRate = atoi(buf) / 1000;


		// Get Associated cli_LastDataUplinkRate

		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		ret = _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_LastDataUplinkRate = atoi(buf) / 1000;

		// Get Associated Cli_active
		cli_stats[num].cli_Active = 1;

		// get Signalstrength
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "iw dev %s%d station get %s | grep signal | cut -d ':' -f2 | cut -b 5- | cut -d ' ' -f1",AP_PREFIX, apIndex,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_SignalStrength = atoi(buf);

		// get Retry Transmission
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "iw dev %s%d station get %s | grep -i \"tx retries\" | cut -d ':' -f2 | cut -b 2-", AP_PREFIX, apIndex,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_Retransmissions = atoi(buf);

		// get RSSI
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta  %s | grep  %s  | cut -b 43- | cut -b -3", AP_PREFIX, apIndex,mac,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_RSSI = atoi(buf);

		// get Minimum RSSI
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta  %s | grep  %s  | cut -b 51- | cut -b -3", AP_PREFIX, apIndex,mac,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_MinRSSI = atoi(buf);

		// get Maximum RSSI

		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta  %s | grep  %s  | cut -b 59- | cut -b -3", AP_PREFIX, apIndex,mac,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_MaxRSSI = atoi(buf);

		// get Athentication Successes
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "apstats -r -i wifi%d", ctrl_interface);
		fp = popen(cmd,"r");
		while(!feof(fp))
		{
			fgets(cmd,sizeof(buf),fp);
			if(strstr(cmd,"802.11 Auth Attempts")!=NULL)
				sscanf(cmd,"802.11 Auth Attempts = %lu",&(Auth_Attempt));
			if(strstr(cmd,"802.11 Auth Success")!=NULL)
				sscanf(cmd,"802.11 Auth Success = %lu",&(Auth_Success));


		}
		pclose(fp);
		cli_stats[num].cli_AuthenticationFailures = Auth_Attempt-Auth_Success;
		// get Disassociations
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s%d -p /var/run/hostapd-wifi%d/ status | grep disassoc_rx | cut -d '=' -f2 | cut -b 2-",AP_PREFIX,apIndex,ctrl_interface);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		cli_stats[num].cli_Disassociations = atoi(buf);

//TODO: To be implemented.
		// get CapableNumSpatialStreams for associated sta
/*		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));

		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta | grep -B 0 -A 12 %s | tr -s ' ' | cut -d' ' -f24 | grep -v -e '^[[:space:]]*$'", AP_PREFIX, apIndex, mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}

		cli_stats[num].cli_CapableNumSpatialStreams = atoi(buf);
*/

		// Retransmission
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "apstats -s -m %s",mac);
		fp = popen(cmd,"r");
		while(!feof(fp))
		{
			fgets(cmd,sizeof(buf),fp);
			if(strstr(cmd,"Rx retry count")!=NULL)
				sscanf(cmd,"Rx retry count = %lu",&(Rx_Retries));
			if(strstr(cmd,"Tx Data Packets")!=NULL)
				sscanf(cmd,"Tx Data Packets = %lu",&(cli_stats[num].cli_DataFramesSentAck));
			if(strstr(cmd,"Tx failed")!=NULL)
				sscanf(cmd,"Tx failed = %lu",&(cli_stats[num].cli_DataFramesSentNoAck));

		}
		pclose(fp);

		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "iw dev %s%d station get %s | grep \"tx retries\" | cut -d ':' -f2 | cut -b 2-",AP_PREFIX,apIndex,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}
		Tx_Retries = atoi(buf);
		cli_stats[num].cli_Retransmissions = (Rx_Retries + Tx_Retries);

		//OperatingStandard
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wlanconfig %s%d list sta %s | grep \" Max STA phymode\"  | cut -d  ':' -f2", AP_PREFIX, apIndex,mac);
		ret =  _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0))
		{
			free(cli_stats);
			return RETURN_ERR;
		}

		if (strstr(buf, "11AC") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "ac",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf,"11AX") != NULL){
			strlcpy(cli_stats[num].cli_OperatingStandard, "ax",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf, "11N") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "n",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf, "11A") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "a",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf, "11G") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "g",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf, "11B") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "b",sizeof(cli_stats[num].cli_OperatingStandard));
		} else if (strstr(buf, "11BE") != NULL) {
			strlcpy(cli_stats[num].cli_OperatingStandard, "be",sizeof(cli_stats[num].cli_OperatingStandard));
		}

		// cli_InterferenceSources
		strlcpy(cli_stats[num].cli_InterferenceSources, "NULL",sizeof(cli_stats[num].cli_InterferenceSources));

	}
	return RETURN_OK;
}

int wifi_getApAssociatedDeviceDiagnosticResult2(int apIndex, wifi_associated_dev2_t **associated_dev_array, unsigned int *output_array_size)
{
        return RETURN_ERR;
}

INT wifi_getApAssociatedDeviceDiagnosticResult3(INT apIndex, wifi_associated_dev3_t **associated_dev_array, unsigned int *output_array_size)
{
       struct iwreq iwr;
       int sock, nf = -95, len = LIST_STATION_ALLOC_SIZE;
       unsigned int i, num_sta = 0;
       struct ieee80211req_sta_info *sta_info;
       unsigned char   buff[LIST_STATION_ALLOC_SIZE], *cp = buff;
       wifi_associated_dev3_t *tmp;
       char phy_mode[128];
       char *ieee80211_phymode_str[23] =  {
               "IEEE80211_MODE_AUTO",
               "IEEE80211_MODE_11A",
               "IEEE80211_MODE_11B",
               "IEEE80211_MODE_11G",
               "IEEE80211_MODE_FH",
               "IEEE80211_MODE_TURBO_A",
               "IEEE80211_MODE_TURBO_G",
               "IEEE80211_MODE_11NA_HT20",
               "IEEE80211_MODE_11NG_HT20",
               "IEEE80211_MODE_11NA_HT40PLUS",
               "IEEE80211_MODE_11NA_HT40MINUS",
               "IEEE80211_MODE_11NG_HT40PLUS",
               "IEEE80211_MODE_11NG_HT40MINUS",
               "IEEE80211_MODE_11NG_HT40",
               "IEEE80211_MODE_11NA_HT40",
               "IEEE80211_MODE_11AC_VHT20",
               "IEEE80211_MODE_11AC_VHT40PLUS",
               "IEEE80211_MODE_11AC_VHT40MINUS",
               "IEEE80211_MODE_11AC_VHT40",
               "IEEE80211_MODE_11AC_VHT80",
               "IEEE80211_MODE_11AC_VHT160",
               "IEEE80211_MODE_11AC_VHT80_80",
               (char *)NULL,
       };

       if(!isValidAPIndex(apIndex))
       {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
		return RETURN_ERR;
       }

       if (output_array_size == NULL) {
               wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d:Wrong argument\n", __func__, __LINE__);
               return RETURN_ERR;
       }

       memset(&iwr, 0, sizeof(iwr));
       snprintf(iwr.ifr_name, sizeof(iwr.ifr_name), "ath%d", apIndex);
       iwr.u.data.pointer = (void *)buff;
       iwr.u.data.length = LIST_STATION_ALLOC_SIZE;
       iwr.u.data.flags = 0;
       memset(buff, 0, LIST_STATION_ALLOC_SIZE);


       sock = socket(AF_INET, SOCK_DGRAM, 0);
       if (sock < 0) {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:Error creating ioct socket\n", __func__, __LINE__);
               return RETURN_ERR;
       }

       /*  Usually, on success zero is returned.  A few ioctl requests use the
               return value as an output parameter and return a nonnegative value on
               success.  On error, -1 is returned, and errno is set appropriately.
               */
       if (ioctl(sock, IEEE80211_IOCTL_STA_INFO, &iwr) < 0) {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:Error in ioctl\n", __func__, __LINE__);
               close(sock);
               return RETURN_ERR;
       }

       len = iwr.u.data.length;
       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:%d ioctl success length:%d\n", __func__, __LINE__, len);

       if (len < sizeof(struct ieee80211req_sta_info)) {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:No devices are associated on apIndex:%d\n", __func__, __LINE__, apIndex);
               *output_array_size = 0;
               close(sock);
               return RETURN_OK;
       }

       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:find number of associated devices\n", __func__, __LINE__);

       sta_info = (struct ieee80211req_sta_info *)cp;
       while (len >= sizeof(struct ieee80211req_sta_info)) {
               num_sta++;
               len -= sta_info->isi_len;
               cp += sta_info->isi_len;
               sta_info = (struct ieee80211req_sta_info *)cp;
       }

       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d:%d devices are associated on apIndex:%d\n", __func__, __LINE__, num_sta, apIndex);

       if(*associated_dev_array == NULL){
                *associated_dev_array = (wifi_associated_dev3_t *)malloc(num_sta * sizeof(wifi_associated_dev3_t));
                if(*associated_dev_array == NULL) {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d: Error allocating memory\n", __func__, __LINE__);
                        close(sock);
                        *output_array_size = 0;
                        return RETURN_ERR;
                }
                wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Memory Allocated in wifi_hal \n", __func__,  __LINE__);
        }
        else
        {
                wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Memory is Already Allocated  \n", __func__,  __LINE__);
        }

       memset(*associated_dev_array, 0, num_sta * sizeof(wifi_associated_dev3_t));

       *output_array_size = num_sta;
       tmp = *associated_dev_array;

       cp = buff;
       sta_info = (struct ieee80211req_sta_info *)cp;

       getInstantaneousNoiseFloor(apIndex, &nf);

       for (i = 0; i < num_sta; i++) {
               mac_addr_str_t str_mac;

               memset(tmp, 0, sizeof(wifi_associated_dev3_t));

               memcpy(tmp->cli_MACAddress, sta_info->isi_macaddr, sizeof(mac_address_t));

               // get per node statistics
               wifi_getApAssociatedDeviceStatistics(apIndex, tmp);

               tmp->cli_LastDataDownlinkRate = (sta_info->isi_txratekbps == 0) ? (sta_info->isi_rates[sta_info->isi_txrate] & IEEE80211_RATE_VAL)/2:sta_info->isi_txratekbps/1000;
               tmp->cli_LastDataUplinkRate = sta_info->isi_rxratekbps/1000;
               tmp->cli_SNR = sta_info->isi_rssi;
               tmp->cli_RSSI = sta_info->isi_rssi - 95;
               tmp->cli_SignalStrength = sta_info->isi_rssi + nf;
               tmp->cli_MinRSSI = sta_info->isi_min_rssi;
               tmp->cli_MaxRSSI = sta_info->isi_max_rssi;

               if (sta_info->isi_stamode < 22) {
                       strlcpy(phy_mode, ieee80211_phymode_str[sta_info->isi_stamode], sizeof(phy_mode));
               } else {
                       strlcpy(phy_mode, "IEEE80211_MODE_11B", sizeof(phy_mode));
               }

               if (strstr(phy_mode, "11AC") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "ac", sizeof(tmp->cli_OperatingStandard));
               } else if (strstr(phy_mode, "11N") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "n", sizeof(tmp->cli_OperatingStandard));
               } else if (strstr(phy_mode, "11A") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "a", sizeof(tmp->cli_OperatingStandard));
               } else if (strstr(phy_mode, "11G") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "g", sizeof(tmp->cli_OperatingStandard));
               } else if (strstr(phy_mode, "11B") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "b", sizeof(tmp->cli_OperatingStandard));
               } else if (strstr(phy_mode, "11AX") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "ax", sizeof(tmp->cli_OperatingStandard));
               }else if (strstr(phy_mode, "11BE") != NULL) {
                       strlcpy(tmp->cli_OperatingStandard, "be", sizeof(tmp->cli_OperatingStandard));
               }

               if ((strstr(phy_mode, "160") != NULL) || (strstr(phy_mode, "80_80") != NULL)) {
                       strlcpy(tmp->cli_OperatingChannelBandwidth, "160", sizeof(tmp->cli_OperatingChannelBandwidth));
               } else if (strstr(phy_mode, "VHT80") != NULL) {
                       strlcpy(tmp->cli_OperatingChannelBandwidth, "80", sizeof(tmp->cli_OperatingChannelBandwidth));
               } else if (strstr(phy_mode, "40") != NULL) {
                       strlcpy(tmp->cli_OperatingChannelBandwidth, "40", sizeof(tmp->cli_OperatingChannelBandwidth));
               } else if (strstr(phy_mode, "20") != NULL) {
                       strlcpy(tmp->cli_OperatingChannelBandwidth, "20", sizeof(tmp->cli_OperatingChannelBandwidth));
               } else {
                       strlcpy(tmp->cli_OperatingChannelBandwidth, "20", sizeof(tmp->cli_OperatingChannelBandwidth));

               }


               getAssociatedDeviceMaxTxRxRate(apIndex, tmp, sta_info);

               cp += sta_info->isi_len;
               sta_info = (struct ieee80211req_sta_info *)cp;
               tmp++;
       }

       close(sock);

       return RETURN_OK;
}

int wifi_getApAuthenticatedDevices(int apIndex, mac_t **mac_array, unsigned int *output_array_size)
{
        return RETURN_ERR;
}

int wifi_getApInterworkingElement(int apIndex, wifi_InterworkingElement_t *output_struct)
{
        return RETURN_ERR;
}

int wifi_getApInterworkingServiceCapability(int apIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_getApInterworkingServiceEnable(int apIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_getApWpaEncryptoinMode(int apIndex, char *output_string)
{
        return RETURN_ERR;
}

INT wifi_getBSSTransitionActivated(INT apIndex, BOOL *activate)
{
	char buf[MAX_BUF_SIZE] = {0};
	char config_file[MAX_BUF_SIZE] = {0};
	if((apIndex == 0) || (apIndex == 1))
	{
		snprintf(config_file, sizeof(config_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		qca_FileParamRead(config_file, "bss_transition", buf, sizeof(buf));
		*activate = (strncmp("1",buf,1) == 0);
	}
	else
		*activate = 0;
	return RETURN_OK;
}

int wifi_getBSSTransitionActivation(unsigned int apIndex, unsigned char *activate)
{
	char buf[MAX_BUF_SIZE] = {0};
	char config_file[MAX_BUF_SIZE] = {0};
	if((apIndex == 0) || (apIndex == 1))
	{
		snprintf(config_file, sizeof(config_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
		qca_FileParamRead(config_file, "bss_transition", buf, sizeof(buf));
		*activate = (strncmp("1",buf,1) == 0);
	}
	else
		*activate = 0;
	return RETURN_OK;
}

int wifi_getBSSTransitionImplemented(unsigned int apIndex, unsigned char *activate)
{
        return RETURN_ERR;
}

int wifi_getBTMClientCapabilityList(unsigned int apIndex, wifi_BTMCapabilities_t *extBTMCapabilities)
{
        return RETURN_ERR;
}

int wifi_getEAP_Param(unsigned int apIndex, wifi_eap_config_t *output)
{
        return RETURN_ERR;
}

int wifi_getFTMobilityDomainID(int apIndex, unsigned char mobilityDomain[2])
{
        return RETURN_ERR;
}

int wifi_getFTOverDSActivated(int apIndex, unsigned char *activate)
{
        return RETURN_ERR;
}

int wifi_getFTR0KeyHolderID(int apIndex, unsigned char *keyHolderID)
{
        return RETURN_ERR;
}

int wifi_getFTR0KeyLifetime(int apIndex, unsigned int *lifetime)
{
        return RETURN_ERR;
}

int wifi_getFTR1KeyHolderID(int apIndex, unsigned char *keyHolderID)
{
        return RETURN_ERR;
}

int wifi_getFTResourceRequestSupported(int apIndex, unsigned char *supported)
{
        return RETURN_ERR;
}

int wifi_getInterworkingAccessNetworkType(int apIndex, unsigned int *output_uint)
{
        return RETURN_ERR;
}

INT wifi_getNeighborReportActivation(unsigned int apIndex, BOOL *activate)
{
        char cmd[MAX_CMD_SIZE];
        int get_value = 0;
        int ret;

        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,apIndex);

        if(!isValidAPIndex(apIndex))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
                return RETURN_ERR;
        }
        if ((!activate) || (apIndex < 0))
                return RETURN_ERR;
        snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

        if((ret=send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_RRM_CAP,QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&get_value,sizeof(get_value))) < 0){
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get NeighborReport:get_value : %d faild \n",__func__,__LINE__,get_value);
                return RETURN_ERR;
        }
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get NeighborReport:get_value : %d success \n",__func__,__LINE__,get_value);
        *activate = get_value;

        return RETURN_OK;
}

int wifi_getRMCapabilities(char *peer, unsigned char out_Capabilities[5])
{
        return RETURN_ERR;
}

INT wifi_getVAPTelemetry(unsigned int apIndex, wifi_VAPTelemetry_t *telemetry)
{

        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_CMD_SIZE] = {0};
        int ret = 0;
        FILE *fp;
        memset(cmd, 0, sizeof(cmd));
        memset(buf, 0, sizeof(buf));

        snprintf(cmd, sizeof(cmd), "apstats -v -i %s%d",AP_PREFIX, apIndex);

        fp = popen(cmd,"r");

        while(!feof(fp)){
                fgets(cmd,sizeof(buf),fp);

                if(strstr(cmd,"Tx failures")!=NULL)
                        sscanf(cmd,"Tx failures = %lu",&(telemetry->txOverflow));
        }
        pclose(fp);
        return RETURN_OK;
}

int wifi_pushApFastTransitionConfig(int apIndex, wifi_FastTransitionConfig_t *ftData)
{
        return RETURN_ERR;
}

int wifi_pushApInterworkingElement(int apIndex, wifi_InterworkingElement_t *infoEelement)
{
        return RETURN_ERR;
}

int wifi_RMBeaconRequestCallbackRegister(unsigned int apIndex, wifi_RMBeaconReport_callback beaconReportCallback)
{
        return RETURN_ERR;
}

int wifi_RMBeaconRequestCallbackUnregister(unsigned int apIndex, wifi_RMBeaconReport_callback beaconReportCallback)
{
        return RETURN_ERR;
}

int wifi_setApCsaDeauth(int apIndex, int mode)
{
        return RETURN_ERR;
}

int wifi_setApInterworkingServiceEnable(int apIndex, unsigned char input_bool)
{
        return RETURN_ERR;
}

INT wifi_setBSSTransitionActivation(unsigned int apIndex, BOOL activate)
{
	if((apIndex == 0) || (apIndex == 1))
	{
		char config_file[MAX_BUF_SIZE] = {0};
		struct hostapd_params list;
		int ret = 0;

		list.name = "bss_transition";
		list.value = activate?"1":"0";
		snprintf(config_file, sizeof(config_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);

		ret = qca_FileParamWrite(config_file,&list, 1);
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		ret = qca_hostapdProcessUpdate(apIndex,config_file,&list, 1);
		if(ret == RETURN_ERR)
		{
			return RETURN_ERR;
		}

		if (!g_reload_oneshot) {
			ret = qca_reloadAp(apIndex,config_file);
			if(ret == RETURN_ERR)
			{
				return RETURN_ERR;
			}
		}
	}
	return RETURN_OK;
}

int wifi_setBTMRequest(unsigned int apIndex, char *peerMac, wifi_BTMRequest_t *request)
{
        return RETURN_ERR;
}

int wifi_setFastBSSTransitionActivated(int apIndex, unsigned char activate)
{
        return RETURN_ERR;
}

int wifi_setFTMobilityDomainID(int apIndex, unsigned char mobilityDomain[2])
{
        return RETURN_ERR;
}

int wifi_setFTOverDSActivated(int apIndex, unsigned char *activate)
{
        return RETURN_ERR;
}

int wifi_setFTR0KeyHolderID(int apIndex, unsigned char *keyHolderID)
{
        return RETURN_ERR;
}

int wifi_setFTR0KeyLifetime(int apIndex, unsigned int *lifetime)
{
        return RETURN_ERR;
}

int wifi_setFTR1KeyHolderID(int apIndex, unsigned char *keyHolderID)
{
        return RETURN_ERR;
}

int wifi_setFTResourceRequestSupported(int apIndex, unsigned char *supported)
{
        return RETURN_ERR;
}

int wifi_setInterworkingAccessNetworkType(int apIndex, int accessNetworkType)
{
        return RETURN_ERR;
}

INT wifi_setNeighborReportActivation(unsigned int apIndex, BOOL activate)
{
        char cmd[MAX_CMD_SIZE];
        int ret;

        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,apIndex);

        if(!isValidAPIndex(apIndex))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
                return RETURN_ERR;
        }
        snprintf(cmd,sizeof(cmd),"%s%d",AP_PREFIX,apIndex);

        if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,IEEE80211_PARAM_RRM_CAP,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&activate,sizeof(activate))) < 0){
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set NeighborReport:activate : %d faild \n",__func__,__LINE__,activate);
                return RETURN_ERR;
        }
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set  set NeighborReport:activate  : %d success \n",__func__,__LINE__,activate);


        return RETURN_OK;

}
int wifi_setNeighborReports(unsigned int apIndex, unsigned int numNeighborReports, wifi_NeighborReport_t *neighborReports)
{
        return RETURN_ERR;
}

int wifi_setRMBeaconRequest(unsigned int apIndex, char *peer, wifi_BeaconRequest_t *in_request, unsigned char *out_DialogToken)
{
        return RETURN_ERR;
}

static int  _g_wifi_ioctl_sock_fd = -1;

int _wifi_ioctl_init()
{
    _g_wifi_ioctl_sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if( 0 >= _g_wifi_ioctl_sock_fd) {
        wifi_hal_dbg_print(WIFI_HAL_DBG, "Initializing ioctl 80211 (Failed to open IOCTL socket)");
        return RETURN_ERR;
    }
    return RETURN_OK;
}

int _wifi_ioctl_fd_get()
{
    if (_g_wifi_ioctl_sock_fd < 0) {
        _wifi_ioctl_init();
    }
    return _g_wifi_ioctl_sock_fd;
}

int _wifi_ioctl(int command, void *data)
{
    return(ioctl(_wifi_ioctl_fd_get(), command, data));
}

int _wifi_ioctl_iwreq(char *ifName, int command, struct iwreq *request)
{
    strlcpy(request->ifr_name, ifName, IFNAMSIZ);
    request->ifr_name[IFNAMSIZ - 1] = '\0';
    return _wifi_ioctl(command, request);
}

INT wifi_startNeighborScan(INT apIndex, wifi_neighborScanMode_t scan_mode, INT dwell_time, unsigned int chan_num, unsigned int *chan_list)
{
   _wifi_ioctl_fd_get();
    struct iwreq request;
    struct iw_scan_req iw_scan_options;
    int iw_scan_flags = 0;
    char interface_buff[25];
    char ifName[10];

    if (!isValidAPIndex(apIndex))
    {
        return RETURN_ERR;
    }
    snprintf(interface_buff, sizeof(interface_buff), "/nvram/hostapd%d.conf", apIndex);

    GetInterfaceName(ifName, interface_buff);

    int rc;

    /* Scan is composed with two parts
       - SIOCSIWSCAN : start scanning
       - SIOCGIWSCAN : fetch results
     */

    memset(&iw_scan_options, 0, sizeof(iw_scan_options));
    memset(&request, 0, sizeof(request));

    // WIFI_RADIO_SCAN_MODE_FULL
    if (scan_mode == WIFI_RADIO_SCAN_MODE_ONCHAN)
    {
        return RETURN_OK;
    }

    /* If channels are not specified use default driver params */
    if (chan_num)
    {
        uint32_t chan_index;

        for (chan_index = 0; chan_index < chan_num; chan_index++)
        {
            iw_scan_options.channel_list[iw_scan_options.num_channels++].m =
                chan_list[chan_index];
        }

        iw_scan_options.scan_type = IW_SCAN_TYPE_PASSIVE;
        iw_scan_options.min_channel_time = dwell_time;
        iw_scan_options.max_channel_time = dwell_time;
        iw_scan_flags |= IW_SCAN_THIS_FREQ;

        wifi_hal_dbg_print(WIFI_HAL_DBG,
                "Initiating %s %d scan (chan=%d num %d time %d)",
                ifName,
                scan_mode,
                iw_scan_options.channel_list[0].m,
                iw_scan_options.num_channels,
                iw_scan_options.min_channel_time);
    }
    request.u.data.pointer = &iw_scan_options;
    request.u.data.length = sizeof(iw_scan_options);
    request.u.data.flags = iw_scan_flags;

    /* Initiate wireless scanning */
    rc = _wifi_ioctl_iwreq(ifName, SIOCSIWSCAN, &request);
    if (rc < 0) {
        wifi_hal_dbg_print(WIFI_HAL_DBG, "Initiating scan %s %d (%s)", ifName, errno, strerror(errno));
        return RETURN_ERR;
    }

    return RETURN_OK;
}

int wifihal_getBaseBSSID(char *interface_name, char *mac, int index)
{
        return RETURN_ERR;
}

void wifihal_GettingNeighbouringAPScanningDetails(char *interface_name, wifi_neighbor_ap2_t **neighbor_ap_array, unsigned int *output_array_size)
{

}

int wifi_getBandSteeringApGroup(char *output_ApGroup)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringCapability(unsigned char *support)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringEnable(unsigned char *enable)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringIdleInactiveTime(int radioIndex, int *idleInactiveTime)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringLog(int record_index, unsigned long *pSteeringTime, char *pClientMAC, int *pSourceSSIDIndex, int *pDestSSIDIndex, int *pSteeringReason)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringOverloadInactiveTime(int radioIndex, int *overloadInactiveTime)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringPhyRateThreshold(int radioIndex, int *pPrThreshold)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringRSSIThreshold(int radioIndex, int *pRssiThreshold)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringApGroup(char *ApGroup)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringBandUtilizationThreshold(int radioIndex, int buThreshold)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringEnable(unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringIdleInactiveTime(int radioIndex, int idleInactiveTime)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringOverloadInactiveTime(int radioIndex, int overloadInactiveTime)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringPhyRateThreshold(int radioIndex, int prThreshold)
{
        return RETURN_ERR;
}

int wifi_setBandSteeringRSSIThreshold(int radioIndex, int rssiThreshold)
{
        return RETURN_ERR;
}

int wifi_steering_clientDisconnect(unsigned int steeringgroupIndex, int apIndex, mac_address_t client_mac, wifi_disconnectType_t type, unsigned int reason)
{
        return RETURN_ERR;
}

int wifi_steering_clientMeasure(unsigned int steeringgroupIndex, int apIndex, mac_address_t client_mac)
{
        return RETURN_ERR;
}

int wifi_steering_clientRemove(unsigned int steeringgroupIndex, int apIndex, mac_address_t client_mac)
{
        return RETURN_ERR;
}

int wifi_steering_clientSet(unsigned int steeringgroupIndex, int apIndex, mac_address_t client_mac, wifi_steering_clientConfig_t *config)
{
        return RETURN_ERR;
}

int wifi_steering_eventRegister(wifi_steering_eventCB_t event_cb)
{
        return RETURN_ERR;
}

int wifi_steering_eventUnregister(void)
{
        return RETURN_ERR;
}

int wifi_steering_setGroup(unsigned int steeringgroupIndex, wifi_steering_apConfig_t *cfg_2, wifi_steering_apConfig_t *cfg_5)
{
        return RETURN_ERR;
}

unsigned char wifi_steering_supported(void)
{
        return RETURN_ERR;
}

int GetScanningValues(char *file, char *value)
{
        return RETURN_ERR;
}

int wifi_down()
{
    int radioIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    for(radioIndex = 0 ; radioIndex < MAX_NUM_RADIOS ; radioIndex ++)
    {
        ret = qca_DisableWiFi(radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_getRadioChannelStats2(int radioIndex, wifi_channelStats2_t *outputChannelStats2)
{
        return RETURN_ERR;
}

int wifi_getRadioDcsChannelMetrics(int radioIndex, wifi_channelMetrics_t *input_output_channelMetrics_array, int array_size)
{
        return RETURN_ERR;
}

int wifi_getRadioDCSChannelPool(int radioIndex, char *output_pool)
{
        return RETURN_ERR;
}

int wifi_getRadioDcsDwelltime(int radioIndex, int *output_millisecond)
{
        return RETURN_ERR;
}

int wifi_getRadioDcsScanning(int radioIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_getRadioDCSScanTime(int radioIndex, int *output_interval_seconds, int *output_dwell_milliseconds)
{
        return RETURN_ERR;
}

int wifi_getRadioDfsSupport(int radioIndex, BOOL *output_bool)
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int apIndex;
	int get_dfsenable = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	if (output_bool == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	snprintf(buf, sizeof(buf),"%s%d", RADIO_PREFIX, radioIndex);
	if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_DFS_SUPPORT,QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&get_dfsenable, sizeof(get_dfsenable))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  get_dfsenable:value : %d failed \n", __func__, __LINE__, get_dfsenable);
		return RETURN_ERR;
	}

	*output_bool = get_dfsenable;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_halgetRadioChannelBW(char *file, char *Value)
{
        return RETURN_ERR;
}

int wifi_halgetRadioExtChannel(char *file, char *Value)
{
        return RETURN_ERR;
}

int wifi_halsetRadioChannelBW_20(char *file)
{
        return RETURN_ERR;
}

int wifi_halsetRadioChannelBW_40(char *file)
{
        return RETURN_ERR;
}

int wifi_pushRadioChannel(int radioIndex, unsigned int channel)
{
        return RETURN_ERR;
}

int wifi_pushRadioChannel2(int radioIndex, unsigned int channel, unsigned int channel_width_MHz, unsigned int csa_beacon_count)
{
        return RETURN_ERR;
}

INT wifi_setRadioAutoChannelRefreshPeriod(INT radioIndex, ULONG seconds)
{

	char cmd[MAX_CMD_SIZE];
	int ret;
	BOOL value;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACS_CTRLFLAG;
	int param1 = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACS_ENABLE_BK_SCANTIMEREN;
	int param2 = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ACS_SCANTIME;



	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			radioIndex);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	if(seconds > 0)
		value = 1;
	else
		value = 0;

	snprintf(cmd, sizeof(cmd), "%s%d", RADIO_PREFIX, radioIndex);

	if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,param,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&value,sizeof(value))) < 0){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set  RadioAutoChannelRefreshPeriod : %d faild \n",__func__,__LINE__,value);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set   RadioAutoChannelRefreshPeriod  : %d success \n",__func__,__LINE__,value);
	if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,param1,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&value,sizeof(value))) < 0){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set  RadioAutoChannelRefreshPeriod : %d faild \n",__func__,__LINE__,value);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set   RadioAutoChannelRefreshPeriod : %d success \n",__func__,__LINE__,value);
	if((ret=send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx,cmd,param2,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS,&seconds,sizeof(seconds))) < 0){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set  RadioAutoChannelRefreshPeriod : %d faild \n",__func__,__LINE__,seconds);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set   RadioAutoChannelRefreshPeriod : %d success \n",__func__,__LINE__,seconds);
	return RETURN_OK;
}



int wifi_setRadioDCSChannelPool(int radioIndex, char *pool)
{
        return RETURN_ERR;
}

int wifi_setRadioDcsDwelltime(int radioIndex, int millisecond)
{
        return RETURN_ERR;
}

int wifi_setRadioDCSEnable(int radioIndex, unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setRadioDcsScanning(int radioIndex, unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setRadioDCSScanTime(int radioIndex, int interval_seconds, int dwell_milliseconds)
{
        return RETURN_ERR;
}

int wifi_setRadioExtChannel(int radioIndex, char *string)
{
        return RETURN_ERR;
}

void wifi_storeprevchanval(int radioIndex)
{

}

void wifi_updateRadiochannel(int radioIndex, unsigned long channel)
{

}

int wifi_getAllAssociatedDeviceDetail(int apIndex, unsigned long *output_ulong, wifi_device_t **output_struct)
{
        return RETURN_ERR;
}

void qca_adjusting_the_stringsize(char *src_str,char *dest_str)
{
       int count = 0;
       if(strlen(src_str) > 0)
       {
               for(count = 0;src_str[count]!='\n';count++)
                       dest_str[count]=src_str[count];
               dest_str[count]='\0';
       }
}

INT wifi_getApAssociatedDevice(int apIndex, char *output_buf, int output_buf_size)
{
	char cmd[128];
	char buf[128];
	int ret = 0;

	char *start = NULL, *end = NULL, mac_buff[128] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, apIndex);

	if (!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
		return RETURN_ERR;
	}

	snprintf(cmd, sizeof(cmd),"wlanconfig %s%d list sta | grep -v HTCAP | cut -d' ' -f1 | grep -v -e '^[[:space:]]*$'", AP_PREFIX, apIndex);

	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR, "No_Associated_device");
		return RETURN_ERR;
	}

	start = end = buf;
	while((end = strchr(start, '\n')))
	{
		char tmp[20];

		snprintf(tmp, sizeof(tmp), "%.*s,", (int)(end - start), start);
		strlcat(mac_buff, tmp, sizeof(mac_buff));
		start = end + 1;
	}

	strlcpy(output_buf, mac_buff, output_buf_size);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getApAssociatedDevicesHighWatermark(int apIndex, unsigned int *output)
{
        return RETURN_ERR;
}

int wifi_getApAssociatedDevicesHighWatermarkDate(int apIndex, unsigned long *output_in_seconds)
{
        return RETURN_ERR;
}

int wifi_getApAssociatedDevicesHighWatermarkThreshold(int apIndex, unsigned int *output)
{
        return RETURN_ERR;
}

int wifi_getApAssociatedDevicesHighWatermarkThresholdReached(int apIndex, unsigned int *output)
{
        return RETURN_ERR;
}

INT wifi_getApAssociatedDeviceStats(INT apIndex, mac_address_t *clientMacAddress, wifi_associated_dev_stats_t *associated_dev_stats, ULLONG *handle)
{
	wifi_associated_dev_stats_t *dev_stats = associated_dev_stats;
	char cmd[1024] =  {0};
	char buf[1024] = {0};
	char mac_str[18] = {0};
	int ret = 0;
	FILE *fp = NULL;
	volatile int j=0,i_Value=1;
	unsigned long long Rx_Retries,Tx_Retries;
	unsigned char *mac;
	mac = clientMacAddress;
	snprintf(mac_str, sizeof(mac_str), "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx", mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
	memset(cmd, 0, sizeof(cmd));
	memset(buf, 0, sizeof(buf));
	snprintf(cmd, sizeof(cmd), "apstats -s -m %s" ,mac_str);
	fp = popen(cmd,"r");

	while(!feof(fp))
	{
		fgets(cmd,sizeof(buf),fp);
		if(strstr(cmd,"Tx Data Packets")!=NULL)
			sscanf(cmd,"Tx Data Packets = %lu",&(dev_stats->cli_tx_frames));
		if(strstr(cmd,"Rx Data Packets")!=NULL)
			sscanf(cmd,"Rx Data Packets = %lu",&(dev_stats->cli_rx_frames));
		if(strstr(cmd,"Tx Data Bytes")!=NULL)
			sscanf(cmd,"Tx Data Bytes = %lu",&(dev_stats->cli_tx_bytes));
		if(strstr(cmd,"Rx Data Bytes")!=NULL)
			sscanf(cmd,"Rx Data Bytes = %lu",&(dev_stats->cli_rx_bytes));
		if(strstr(cmd,"Rx retry count")!=NULL)
			sscanf(cmd,"Rx retry count = %lu",&(dev_stats->cli_rx_retries));
		if(strstr(cmd,"Tx failed")!=NULL)
			sscanf(cmd,"Tx failed = %lu",&(dev_stats->cli_tx_errors));
		if(strstr(cmd,"Rx errors")!=NULL)
			sscanf(cmd,"Rx errors = %lu",&(dev_stats->cli_rx_errors));
		if(strstr(cmd,"Average Rx Rate (kbps)")!=NULL)
			sscanf(cmd,"Average Rx Rate (kbps) = %lu",&(dev_stats->cli_rx_rate));
		if(strstr(cmd,"Average Tx Rate (kbps)")!=NULL)
			sscanf(cmd,"Average Tx Rate (kbps) = %lu",&(dev_stats->cli_tx_rate));
		if(strstr(cmd,"Rx retry count")!=NULL)
			sscanf(cmd,"Rx retry count = %lld",&(Rx_Retries));
	}
	pclose(fp);
	memset(cmd, 0, sizeof(cmd));
	memset(buf, 0, sizeof(buf));
	snprintf(cmd, sizeof(cmd), "iw dev %s%d station get %s | grep \"tx retries\" | cut -d ':' -f2 | cut -b 2-",AP_PREFIX,apIndex,mac_str);
	ret = _syscmd(cmd, buf,sizeof(buf));
	if((ret !=0) && (strlen(buf) == 0)) {
		return RETURN_ERR;
	}
	Tx_Retries = atoi(buf);
	dev_stats->cli_tx_retries = (Rx_Retries + Tx_Retries);
	for (i_Value = 1; i_Value <= 4; i_Value++) {
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wifitool %s%d get_last_ack_rssi %s | grep -E '^%d ' | awk '{print $2}'",AP_PREFIX,apIndex,mac_str,i_Value);
		ret = _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0)) {
			return RETURN_ERR;

		}
		dev_stats->cli_rssi_ack.rssi[j] = atoi(buf);
		memset(cmd, 0, sizeof(cmd));
		memset(buf, 0, sizeof(buf));
		snprintf(cmd, sizeof(cmd), "wifitool %s%d get_last_beacon_rssi %s | grep -E '^%d ' | awk '{print $2}'",AP_PREFIX,apIndex,mac_str,i_Value);
		ret = _syscmd(cmd, buf,sizeof(buf));
		if((ret !=0) && (strlen(buf) == 0)) {
			return RETURN_ERR;
		}
		dev_stats->cli_rssi_bcn.rssi[j] = atoi(buf);
		j++;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}
int wifi_getApAssociatedDeviceTidStatsResult(int radioIndex, mac_address_t *clientMacAddress, wifi_associated_dev_tid_stats_t *tid_stats, unsigned long long *handle)
{
        return RETURN_ERR;
}

int wifi_getApAssociatedDeviceTxStatsResult(int radioIndex, mac_address_t *clientMacAddress, wifi_associated_dev_rate_info_tx_stats_t **stats_array, unsigned int *output_array_size, unsigned long long *handle)
{
        return RETURN_ERR;
}

int wifi_getApDeviceRSSI(int ap_index, char *MAC, int *output_RSSI)
{
        return RETURN_ERR;
}

int wifi_setApAssociatedDevicesHighWatermarkThreshold(int apIndex, unsigned int Threshold)
{
        return RETURN_ERR;
}

int wifihal_AssociatedDevicesstats(int apIndex, char *interface_name, wifi_associated_dev_t **associated_dev_array, unsigned int *output_array_size)
{
        return RETURN_ERR;
}

int wifi_reset()
{
    int apIndex;
    static unsigned int count = 0;
    int radioIndex;
    char conf_file[MAX_CONF_SIZE] = {0};
    int ret = 0;
    struct hostapd_params params;
    BOOL output_bool;
    char buf[MAX_BUF_SIZE] ={0};
    char cmd[MAX_CMD_SIZE] = {0};

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    for(apIndex = 0; apIndex < MAX_INTERFACES; apIndex++)
    {
        ret = wifi_getApEnable(apIndex,&output_bool);
        if(ret == RETURN_ERR)
        {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"Invalid AP Index %s:%d\n",AP_PREFIX,apIndex);
            continue;
        }

        ret = qca_DisableInterface(apIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        ret = qca_EnableInterface(apIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }

    for(radioIndex = 0; radioIndex < MAX_NUM_RADIOS; radioIndex++)
    {
        ret = qca_DisableWiFi(radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        ret = qca_EnableWiFi(radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }

    for(radioIndex = 0; radioIndex < MAX_NUM_RADIOS; radioIndex++)
    {
        ret = wifi_getRadioResetCount(radioIndex,&count);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }
    count = count+1;

    for(apIndex = 0; apIndex < MAX_INTERFACES; apIndex++)
    {
        ret = wifi_getApEnable(apIndex,&output_bool);
        if(ret == RETURN_ERR)
        {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"Invalid AP Index %s:%d\n",AP_PREFIX,apIndex);
            continue;
        }

        snprintf(cmd,sizeof(cmd), "syscfg set radio_reset_count %s%d %d",
                 AP_PREFIX,apIndex,count);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }

        ret = _syscmd("syscfg commit", buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_createInitialConfigFiles()
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int apIndex;
	int ret = 0;

	ret = qca_copyDefConfigFromSyscfg();
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, apIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	for(apIndex = 0; apIndex < MAX_INTERFACES; apIndex++)
	{
		ret = qca_prepareHostapdConf(apIndex);
		if(ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error preparing Hostapd Conf for "
					"Interface : %s%d\n", __func__, AP_PREFIX, apIndex);
			continue;
		}
	}
	ret = qca_copyDefConfigFromSyscfg();
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error preparing Hostapd Conf for "
				"Interface : %s%d\n", __func__, AP_PREFIX, apIndex);
	}
	return RETURN_OK;
}

int wifi_getApATMAirTimePercent(int apIndex, unsigned int *output_ap_AirTimePercent)
{
        return RETURN_ERR;
}

int wifi_getApATMSta(int apIndex, unsigned char *output_sta_MAC_ATM_array, unsigned int buf_size)
{
        return RETURN_ERR;
}

int wifi_getApRetryLimit(int apIndex, unsigned int *output)
{
	if(!output)
		return RETURN_ERR;
	*output = 51;
	return RETURN_OK;
}

INT wifi_getRadioChannelsInUse(INT radioIndex, CHAR *output_string)
{
	char IFName[50] ={0};
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	int count = 0;
	if (NULL == output_string)
		return RETURN_ERR;


	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == QCA_2G_RADIO)
	{
		GetInterfaceName(IFName,"/nvram/hostapd0.conf");
		wifi_hal_dbg_print(WIFI_HAL_DBG,"The Interface is : %s", IFName);
		snprintf(cmd,sizeof(cmd),"%s %s %s","iwlist",IFName,"channel  | grep Channel | grep -v 'Current Frequency' | grep 2'\\.' | cut -d ':' -f1 | tr -s ' ' | cut -d ' ' -f3 | tr '\\n' ' ' | sed 's/ /,/g' | sed 's/,$/ /g'");
	}
	else if(radioIndex == QCA_5G_RADIO)
	{
		GetInterfaceName(IFName,"/nvram/hostapd1.conf");
		wifi_hal_dbg_print(WIFI_HAL_DBG,"The Interface is : %s", IFName);
		snprintf(cmd,sizeof(cmd),"%s %s %s","iwlist",IFName,"channel  | grep Channel | grep -v 'Current Frequency' | grep 5'\\.[1-9]' | cut -d ':' -f1 | tr -s ' ' | cut -d ' ' -f3 |tr '\\n' ' ' | sed 's/ /,/g' | sed 's/,$/ /g'");
	}
	else if(radioIndex == QCA_6G_RADIO)
	{
		GetInterfaceName(IFName,"/nvram/hostapd16.conf");
		wifi_hal_dbg_print(WIFI_HAL_DBG,"The Interface is : %s", IFName);
		snprintf(cmd,sizeof(cmd),"%s %s %s","iwlist",IFName,"channel  | grep Channel | grep -v 'Current Frequency' | grep 6'\\.[1-9]' | cut -d ':' -f1 | tr -s ' ' | cut -d ' ' -f3 |tr '\\n' ' ' | sed 's/ /,/g' | sed 's/,$/ /g'");
	}

	_syscmd(cmd,buf, sizeof(buf));
	if(strlen(buf) > 0)
	{
		strlcpy(output_string,buf,sizeof(buf));
		wifi_hal_dbg_print(WIFI_HAL_INFO,"wifi_getRadioChannelsInUse is successfull : %s", buf);
	}
	else
	{
		strlcpy(output_string,"0", strlen("0")+1);
		wifi_hal_dbg_print(WIFI_HAL_INFO,"wifi_getRadioChannelsInUse failed");
	}
	return RETURN_OK;

}

int wifi_getRadioMode(int radioIndex, char *output_string,
                      unsigned int *pureMode)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int apIndex = 0;
    int ret = 0;
    unsigned char gOnly = FALSE, nOnly = FALSE,
                  acOnly = FALSE, axOnly = FALSE;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d,%s,%lu",
                       __func__, __LINE__,radioIndex,output_string,*pureMode);

    if(output_string == NULL || !pureMode)
    {
        return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
                           , AP_PREFIX, apIndex);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "iwconfig %s%d | awk 'NR==1 {print $3}' | cut "
             "-b 7-", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    strlcpy(output_string, buf, 3);

    ret = qca_getChannelMode(apIndex,&gOnly,&nOnly,&acOnly,&axOnly);

    if (ret != 0)
    {
        return RETURN_ERR;
    }

    if (gOnly == TRUE)
    {
        *pureMode = COSA_DML_WIFI_STD_g;
    }
    else if (nOnly == TRUE)
    {
        *pureMode = COSA_DML_WIFI_STD_n;
    }
    else if (acOnly == TRUE)
    {
        *pureMode = COSA_DML_WIFI_STD_ac;
    }
    else if (axOnly == TRUE)
    {
        *pureMode = COSA_DML_WIFI_STD_ax;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d",
                       __func__, __LINE__);
    return RETURN_OK;
}

int wifi_getATMCapable(unsigned char *output_bool)
{
        return RETURN_ERR;
}


int wifi_getRadioRxChainMask(int radioIndex, int *output_int)
{

	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int stats_int = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_RXCHAINMASK;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,radioIndex);


	if (output_int == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(buf, sizeof(buf), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &stats_int, sizeof(stats_int))) < 0) {

		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d get RadioStatsEnable:value : %d failed \n", __func__,  __LINE__, stats_int);
		return RETURN_ERR;
	}
	*output_int =  stats_int;
	wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d get value : %d success \n", __func__,  __LINE__, stats_int);

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);

	return RETURN_OK;
}

int wifi_getATMEnable(unsigned char *output_enable)
{
        return RETURN_ERR;
}

int wifi_getRadioTxChainMask(int radioIndex, int *output_int)
{
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int stats_int = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_TXCHAINMASK;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,radioIndex);

	if (output_int == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(buf, sizeof(buf), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &stats_int, sizeof(stats_int))) < 0) {

		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d failed %d \n", __func__,  __LINE__, stats_int);
		return RETURN_ERR;
	}
	*output_int =  stats_int;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getNeighboringWiFiDiagnosticResult(wifi_neighbor_ap_t **neighbor_ap_array, unsigned int *output_array_size)
{
        return RETURN_ERR;
}

int wifi_getNeighboringWiFiStatus(int radioIndex, wifi_neighbor_ap2_t **neighbor_ap_array, unsigned int *output_array_size)
{
        return RETURN_ERR;
}

INT wifi_setLED(INT radioIndex, BOOL enable)
{
        char led_cmd[MAX_CMD_SIZE] = {0};
        char buf[32] = {0};
        int ret = 0;

        if(!isValidRadioIndex(radioIndex)) {
                return RETURN_ERR;
        }

        if (radioIndex == wifi_radios.index_2g) {
            if (enable == 1) {
                memset(led_cmd, 0, sizeof(led_cmd));
                snprintf(led_cmd, sizeof(led_cmd), "echo default-on > %s", LED_FILE_PATH);
                ret = _syscmd(led_cmd, buf, sizeof(buf));
                if (ret != 0) {
                    return RETURN_ERR;
                }
            }
            else if (enable == 0){
                memset(led_cmd, 0, sizeof(led_cmd));
                snprintf(led_cmd, sizeof(led_cmd), "echo none > %s", LED_FILE_PATH);
                ret = _syscmd(led_cmd, buf, sizeof(buf));
                if (ret != 0){
                    return RETURN_ERR;
                }
            }
            else{
                 return RETURN_ERR;
            }
        }
        else if (radioIndex == wifi_radios.index_6g) {
             return  RETURN_OK;
        }
        else if (radioIndex == wifi_radios.index_5g) {
             return RETURN_OK;
	}

        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
}

int wifi_setRadioReverseDirectionGrantEnable(int radioIndex, unsigned char enable)
{
        return RETURN_ERR;
}

void converting_lowercase_to_uppercase(char *Value)
{

}

int wifi_getHalVersion(char *output_string)
{
        return RETURN_ERR;
}

int wifi_getApUAPSDCapability(int apIndex, unsigned char *output)
{
        return RETURN_ERR;
}

INT wifi_setApWmmOgAckPolicy(INT apIndex, INT class, BOOL ackPolicy)
{

	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	unsigned int value[3]={class,0,ackPolicy};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,apIndex);


	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
		return RETURN_ERR;
	}

	if(class > QCA_HAL_WMM_MAX_CLASS)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Class  value \n");
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd,IEEE80211_WMMPARAMS_NOACKPOLICY,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDORSUBCMD_WMM_PARAMS , &value[0], value[1])) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Failed output : %d\n",__func__, __LINE__, ackPolicy);
		return RETURN_ERR;
	}
	return RETURN_OK;
}


int wifi_factoryResetRadios()
{
    int radioIndex;
    int ret = 0;
    char cmd[MAX_CMD_SIZE] = {0}, buf[MAX_BUF_SIZE] = {0};
    char *mld_del = NULL;
    char *out_token = NULL;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d\n",__func__, __LINE__);

    for(radioIndex =0; radioIndex<MAX_NUM_RADIOS; radioIndex++)
    {
       //Resetting the syscfg commands used for controlling radio level behaviour
       snprintf(cmd, sizeof(cmd), "syscfg set wireless.wifi%d.enable 1", radioIndex);
       system(cmd);
       snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-11BEenabled 0", radioIndex);
       system(cmd);

       snprintf(cmd,sizeof(cmd),"syscfg get mlo_%d_grp_names", radioIndex);
       _syscmd(cmd, buf, sizeof(buf));
       buf[strcspn(buf, "\n")] = '\0';
       mld_del = buf;
       out_token = strtok_r(mld_del," ",&mld_del);
       while(out_token != NULL)
       {
           qca_destroyMLD(out_token);
           out_token = strtok_r(NULL, " ", &mld_del);
       }

        ret = wifi_factoryResetRadio(radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
    }

    snprintf(cmd,sizeof(cmd),"syscfg show | grep -i mlo | cut -d \'=\' -f1 | xargs -I {} syscfg unset {}", radioIndex);
    system(cmd);
    snprintf(cmd,sizeof(cmd),"syscfg set mlo-mld-last-idx 0");
    system(cmd);
    snprintf(cmd, sizeof(cmd), "syscfg commit");
    system(cmd);

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_factoryReset()
{
    int apIndex;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);

    for(apIndex = 0 ; apIndex < MAX_INTERFACES ;apIndex++)
    {
	ret = wifi_factoryResetAP(apIndex);
        if(ret == RETURN_ERR)
        {
           wifi_hal_dbg_print(WIFI_HAL_DBG,"Invalid AP Index %s%d\n", AP_PREFIX, apIndex);
           continue;
        }
    }

    ret = wifi_factoryResetRadios();
    if(ret == RETURN_ERR)
    {
       wifi_hal_dbg_print(WIFI_HAL_DBG,"wifi_factoryResetRadios returned error");
       return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_factoryResetRadio(int radioIndex)
{
	int ret = 0;
	char cmd[MAX_CMD_SIZE];
	char buf[MAX_BUF_SIZE];

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n",__func__, __LINE__,radioIndex);
	if(!isValidRadioIndex(radioIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERROR,"Invalid radio index %s:%d",__func__, __LINE__);
		return RETURN_ERR;
	}
	// settubg variant of operating to factory reset values for dml update.
	if(radioIndex == QCA_2G_RADIO)
	{
		qca_applyWiFiConfigFromSyscfg(PRI_2G);
		snprintf(cmd,sizeof(cmd),"syscfg set dml-%s%d-variant g,ax", RADIO_PREFIX, radioIndex);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}
	}
	else if(radioIndex == QCA_5G_RADIO)
	{
		qca_applyWiFiConfigFromSyscfg(PRI_5G);
		snprintf(cmd,sizeof(cmd),"syscfg set dml-%s%d-variant a,ax", RADIO_PREFIX, radioIndex);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}
	}
#ifndef _PLATFORM_IPQ807x
	else if(radioIndex == QCA_6G_RADIO)
	{
		qca_applyWiFiConfigFromSyscfg(PRI_6G);
		snprintf(cmd,sizeof(cmd),"syscfg set dml-%s%d-variant ax", RADIO_PREFIX, radioIndex);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}
	}
#endif
	else
	{
		return RETURN_ERR;
	}

	memset(buf,0,sizeof(buf));
	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int GettingHostapdSsid(int ssidIndex, char *hostapd_conf, char *val)
{
        return RETURN_ERR;
}

int Hostapd_PrivateWifi_status(char status[50])
{
        return RETURN_ERR;
}

int Hostapd_PublicWifi_status(char status[50])
{
        return RETURN_ERR;
}

int hostapd_restarting_process(int apIndex)
{
        return RETURN_ERR;
}

void KillHostapd()
{

}

void KillHostapd_2g(int ssidIndex)
{

}

void KillHostapd_5g(int ssidIndex)
{

}

void KillHostapd_xfinity_2g(int ssidIndex)
{

}

void KillHostapd_xfinity_5g(int ssidIndex)
{

}

int killXfinityWiFi()
{
        return RETURN_ERR;
}

void RestartHostapd()
{

}

int wifi_getRadioCarrierSenseThresholdRange(int radioIndex, int *output)
{
        return RETURN_ERR;
}

void xfinitywifi_2g(int ssidIndex)
{

}

void xfinitywifi_5g(int ssidIndex)
{

}

int wifi_halGetIfStats(char *ifname, wifi_radioTrafficStats2_t *pStats)
{
        return RETURN_ERR;
}

int wifi_halGetIfStatsNull(wifi_radioTrafficStats2_t *output_struct)
{
        return RETURN_ERR;
}

int wifi_pushApEnable(int apIndex, unsigned char Enable)
{
        return RETURN_ERR;
}

int wifi_pushBridgeInfo(int apIndex)
{
        return RETURN_ERR;
}

int wifi_pushCountryCode(char *CountryCode)
{
        return RETURN_ERR;
}

int wifi_pushRadioChannelMode(int radioIndex)
{
        return RETURN_ERR;
}

int wifi_pushRadioRxChainMask(int radioIndex)
{
        return RETURN_ERR;
}

int wifi_pushRadioTxChainMask(int radioIndex)
{
        return RETURN_ERR;
}

int wifi_pushSsidAdvertisementEnable(int apIndex, unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setApATMAirTimePercent(int apIndex, unsigned int ap_AirTimePercent)
{
        return RETURN_ERR;
}

int wifi_setApATMSta(int apIndex, unsigned char *sta_MAC, unsigned int sta_AirTimePercent)
{
        return RETURN_ERR;
}

int wifi_setApRadioIndex(int apIndex, int radioIndex)
{
#if 0
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        char hostapd_file[MAX_BUF_SIZE] = {0};
        char str[MAX_BUF_SIZE] ={0};
        struct hostapd_params list;
        int ret = 0;
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,apIndex);
        if(!isValidAPIndex(apIndex)){
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
                return RETURN_ERR;
        }
        snprintf(hostapd_file,sizeof(hostapd_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd),"syscfg show | grep nl80211 | grep ssid" );
        ret = _syscmd(cmd,buf,sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0))
        {
                return RETURN_ERR;
        }
        stringToCommand(buf);
        char nl_cmd[NL_CMD_MAX], nl_type[NL_CMD_MAX], nl_op[NL_CMD_MAX], iface[NL_CMD_MAX],nl_value[NL_CMD_MAX], nl_extra[NL_CMD_MAX];
        sscanf(buf, "%s %s %s %s %s", nl_cmd, nl_type, iface,nl_op, nl_value);
        if(!strcmp(nl_op,"ssid")){
                list.name = nl_op;
                list.value = nl_value;
                ret = qca_FileParamWrite(hostapd_file, &list, 1);
                if(ret == RETURN_ERR)
                {
                        return RETURN_ERR;
                }
                ret = qca_hostapdProcessUpdate(apIndex, hostapd_file, &list, 1);
                if(ret == RETURN_ERR)
                {
                        return RETURN_ERR;
                }
                if (!g_reload_oneshot) {
                        if(qca_reloadAp(apIndex, hostapd_file) == RETURN_ERR)
                        {
                                return RETURN_ERR;
                        }
                }
        }
        wifi_reset();
#endif
        return RETURN_OK;
}

INT wifi_setApRetryLimit(INT apIndex, unsigned int number)
{
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        int ret = 0;
        if(!isValidAPIndex(apIndex)){
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
                return RETURN_ERR;
        }
        if(number < 1 || number > 31 )
        {
                return RETURN_ERR;
        }
        snprintf(cmd, sizeof(cmd), "iw phy phy%d set retry short %d", apIndex, number);
        ret = _syscmd(cmd,buf, sizeof(buf));
        if((ret != 0) && (strlen(buf)) == 0)
        {
                return RETURN_ERR;
        }
        return RETURN_OK;

}

int wifi_setApVlanEnable(int apIndex, unsigned char VlanEnabled)
{
        return RETURN_ERR;
}

// Deprecated$
int wifi_setATMEnable(BOOL enable)
{
        return RETURN_ERR;
}

int wifihal_interfacestatus(char *wifi_status, char *interface_name)
{
        return RETURN_ERR;
}

int CcspHal_change_config_value(char *field_name, char *field_value, char *buf, unsigned int *nbytes)
{
        return RETURN_ERR;
}

unsigned char checkLanInterface ()
{
        return RETURN_ERR;
}

unsigned char checkWifi ()
{
        return RETURN_ERR;
}

void defaultwifi_restarting_process ()
{

}

void DisableWifi(int InstanceNumber)
{

}

void get_mac(unsigned char *mac)
{

}

int get_wifiMaxbitrate(int radioIndex, char *output_string)
{
        return RETURN_ERR;
}

int GetIfacestatus(char *interface_name, char *status)
{
        return RETURN_ERR;
}

int GetInterfaceName_virtualInterfaceName_2G(char interface_name[50])
{
        return RETURN_ERR;
}

void privatewifi_2g(int ssidIndex)
{

}

void privatewifi_5g(int ssidIndex)
{

}

int SetWPSButton(char *interface_name)
{
        return RETURN_ERR;
}

int wifi_getRadio11nGreenfieldEnable(int radioIndex, unsigned char *output_bool)
{
	char cmd[MAX_CMD_SIZE] = {0};
	int ret = 0;
	int res = 0;
	int apIndex = 0;

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREN, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &res, sizeof(res))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d set puren value : %d failed\n", __func__, __LINE__, res);
		return RETURN_ERR;
	}
	*output_bool = res;
	return RETURN_OK;
}

int wifi_getRadio11nGreenfieldSupported(int radioIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_getRadioClientInactivityTimout(int radioIndex, int *output_timout_sec)
{
        return RETURN_ERR;
}

int wifi_getRadioDeclineBARequestEnable(int radioIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_getRadioReverseDirectionGrantEnable(int radioIndex, unsigned char *output_bool)
{
        return RETURN_ERR;
}

int wifi_setAutoChannelEnableVal(int radioIndex, unsigned long channel)
{
        return RETURN_ERR;
}

INT wifi_setRadioCarrierSenseThresholdInUse(INT radioIndex, INT threshold)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_CCA_THRESHOLD;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, radioIndex);

	if (threshold == NULL) {
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR) {
		return RETURN_ERR;
	}

	snprintf(buf, sizeof(buf), "%s%d", RADIO_PREFIX, radioIndex);

	if ((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, param, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &threshold, sizeof(threshold))) < 0) {
		return RETURN_ERR;
	}


	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioDeclineBARequestEnable(int radioIndex, unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setRadioIGMPSnoopingEnable(int radioIndex, BOOL enable)
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    int apIndex;
    int ret = 0, igmp_enable = 0, value = 0, mcastenhance = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s:%d:%d:%c\n", __func__, __LINE__, radioIndex, enable);

    snprintf(cmd,sizeof(cmd),"syscfg get ezmesh.config.Enable");
    _syscmd(cmd, buf, sizeof(buf));
    if (atoi(buf) == 1)
    {
	wifi_hal_dbg_print(WIFI_HAL_ERR,"IGMPSnooping cannot be enabled with ezmesh enabled");
	return RETURN_ERR;
    }

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    memset(buf,0, sizeof(buf));
    snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, apIndex);

    if (ret = (send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_ME, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &value, sizeof(value))) < 0) {
	return RETURN_ERR;
    } else {
        wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success %d\n",__func__, __LINE__, value);
    }

    if (enable && value != 6) {
        mcastenhance = 6;
    }

    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_ME, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &mcastenhance, sizeof(mcastenhance))) < 0) {
                return RETURN_ERR;
        } else {
                wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success %d\n",__func__, __LINE__, &mcastenhance);
        }


    if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, IEEE80211_PARAM_IGMP_ME, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &enable, sizeof(enable))) < 0) {
                return RETURN_ERR;
        }
        else {
                wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d Success %d\n",__func__, __LINE__, enable);
        }


    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-mcastenhance %d", AP_PREFIX, apIndex, mcastenhance);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"syscfg set nl80211-vap-%s%d-igmpmcasten %d", AP_PREFIX, apIndex, enable);

    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

/*Function for enabling Partner VAPs. While in MLO, a specific interface's param will be
 * changed, Then it will be reloaded using wpa_cli. But the MLO partner VAPs also goes
 * down during this procedure, which also needs to be brought up*/
INT qca_setMLOPartnerVAPEnable(int apIndex)
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char *out_token = NULL;
    int ret = 0;

    //Find mld interface
    snprintf(cmd,sizeof(cmd),"syscfg get mlo-ath%d-mld",apIndex);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';

    //Find the Partner vaps
    snprintf(cmd,sizeof(cmd),"cat /sys/class/net/%s/bonding/slaves",buf);
    _syscmd(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';

    //Bring the VAPs up
    char *vap = buf;
    out_token = strtok_r(vap," ",&vap);
    while(out_token != NULL)
    {
        snprintf(cmd,sizeof(cmd),"ifconfig %s up", out_token);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret != 0)
                return RETURN_ERR;
        out_token = strtok_r(NULL, " ", &vap);
    }
    return RETURN_OK;
}

INT wifi_setRadioMode(INT radioIndex, CHAR *channelMode, unsigned int pureMode)
{
	char buf[MAX_CMD_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	char channel_mode[20] = {0};
	char old_mode[20] = {0};
	int apIndex, enable = -1, be_enabled = -1;
	int ret = 0, link = SINGLE_LINK_MLO;
	unsigned char gOnly = FALSE, nOnly = FALSE,
		      acOnly = FALSE, axOnly = FALSE;
	int gOnly_flag = 0, nOnly_flag = 0, acOnly_flag = 0, axOnly_flag = 0;
	int max = 0; int *ptr = NULL;
	char *out_token = NULL;
	wifi_mlo_info_t mlo_info;

	g_puncture_bitmap_flag = 1 ;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d:%s,%u\n",__func__, __LINE__,
			radioIndex,channelMode,pureMode);

	if(channelMode == NULL)
	{
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled"
				,AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	if (radioIndex == wifi_radios.index_2g){
		ptr = RADIO_VAPS_2G;
	}else if (radioIndex == wifi_radios.index_5g){
		ptr = RADIO_VAPS_5G;
	}else if (radioIndex == wifi_radios.index_6g){
		ptr = RADIO_VAPS_6G;
	}

	snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, apIndex);
	ret = _syscmd(cmd, old_mode, sizeof(old_mode));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	strlcpy(channel_mode, channelMode, sizeof(channel_mode));

	for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
		if(isValidAPIndex(*(ptr+i))) {
                        if (apIndex == PRI_2G)
                           {
                                 if (strstr(channel_mode, "80") != NULL || strstr(channel_mode, "160") != NULL || strstr(channel_mode, "320") != NULL )
                                     {return RETURN_ERR; }
                           }

			if(strncmp(channelMode, "11N", 3) == 0)
			{
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211be/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/punct_bitmap/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211ax/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211ac/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				if(apIndex == PRI_2G || apIndex == PRI_5G ){
					snprintf(cmd, sizeof(cmd), "sed -i '/sae_pwe/d' /nvram/hostapd%d.conf",*(ptr+i));
					system(cmd);
				}
			}

			if(strncmp(channelMode, "11AC", 4) == 0) //Remove 11BE and 11AX parameters for channel configuration in 11AC
			{
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211be/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/punct_bitmap/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211ax/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				if(apIndex == PRI_2G || apIndex == PRI_5G ){
                                        snprintf(cmd, sizeof(cmd), "sed -i '/sae_pwe/d' /nvram/hostapd%d.conf",*(ptr+i));
                                        system(cmd);
                                }
			}

			if(strncmp(channelMode, "11AX", 4) == 0)
			{
				snprintf(cmd, sizeof(cmd), "sed -i '/ieee80211be/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/eht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/punct_bitmap/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				if(apIndex == PRI_2G || apIndex == PRI_5G ){
                                        snprintf(cmd, sizeof(cmd), "sed -i '/sae_pwe/d' /nvram/hostapd%d.conf",*(ptr+i));
                                        system(cmd);
                                }
				if(apIndex == PRI_2G)
				{
					snprintf(channel_mode, sizeof(channel_mode), "11G%s", strchr(channelMode, 'H'));

					snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
					_syscmd(cmd, buf, sizeof(buf));
					buf[strcspn(buf, "\n")] = '\0';
					be_enabled = atoi(buf);

					if(be_enabled)
					{
					    snprintf(mlo_info.vap_id, sizeof(mlo_info.vap_id), "%d", *(ptr+i));
					    if(!strncmp(old_mode, channel_mode, 5) == 0) {
					    	ret = qca_ProcessMLO(SINGLE_LINK_MLO, &mlo_info, MLO_DISABLE, channel_mode);
					    	if(ret != RETURN_OK)
					    	{
					    	    wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed to disable 11BE\n",__func__, __LINE__);
					    	    return RETURN_ERR;
					    	}
					    	snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-11BEenabled %d", radioIndex, MLO_DISABLE);
					    	system(cmd);
					    	enable = MLO_DISABLE;//For handling MLD interface delete condition
					    }
					}
				}
				else
				{
					snprintf(channel_mode, sizeof(channel_mode), "11A%s", strchr(channelMode, 'H'));

					snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
					_syscmd(cmd, buf, sizeof(buf));
					buf[strcspn(buf, "\n")] = '\0';
					be_enabled = atoi(buf);

					if(be_enabled)
					{
					    snprintf(mlo_info.vap_id, sizeof(mlo_info.vap_id), "%d", *(ptr+i));
					    if(!strncmp(old_mode, channel_mode, 5) == 0) {
					    	ret = qca_ProcessMLO(SINGLE_LINK_MLO, &mlo_info, MLO_DISABLE, channel_mode);
					    	if(ret != RETURN_OK)
					    	{
					    	    wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed to disable 11BE\n",__func__, __LINE__);
					    	    return RETURN_ERR;
					    	}
					    	snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-11BEenabled %d", radioIndex, MLO_DISABLE);
					    	system(cmd);
					    	enable = MLO_DISABLE;//For handling MLD interface delete condition
					    }
					}
				}
			}

			if(strncmp(channelMode, "11BE", 4) == 0)
			{
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/he_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_centr_freq_seg0_idx/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				snprintf(cmd, sizeof(cmd), "sed -i '/vht_oper_chwidth/d' /nvram/hostapd%d.conf",*(ptr+i));
				system(cmd);
				if(apIndex == PRI_2G)
				{
					snprintf(channel_mode, sizeof(channel_mode), "11G%s",strchr(channelMode, 'E'));
					if(!strncmp(old_mode, channel_mode, 6) == 0) {
						snprintf(mlo_info.vap_id, sizeof(mlo_info.vap_id), "%d", *(ptr+i));
						ret = qca_ProcessMLO(SINGLE_LINK_MLO, &mlo_info, MLO_ENABLE, channel_mode);
						if(ret != RETURN_OK)
						{
						    wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed to enable 11BE\n",__func__, __LINE__);
						    return RETURN_ERR;
						}
						snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-11BEenabled %d", radioIndex, MLO_ENABLE);
						system(cmd);
						enable = MLO_ENABLE;//For handling MLD interface delete condition
					}
				}
				else
				{
					snprintf(channel_mode, sizeof(channel_mode), "11A%s",strchr(channelMode, 'E'));
					snprintf(mlo_info.vap_id, sizeof(mlo_info.vap_id), "%d", *(ptr+i));
					if(!strncmp(old_mode, channel_mode, 6) == 0) {
						ret = qca_ProcessMLO(SINGLE_LINK_MLO, &mlo_info, MLO_ENABLE, channel_mode);
						if(ret != RETURN_OK)
						{
						    wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed to enable 11BE\n",__func__, __LINE__);
						    return RETURN_ERR;
						}
						snprintf(cmd, sizeof(cmd), "syscfg set wifi%d-11BEenabled %d", radioIndex, MLO_ENABLE);
						system(cmd);
						enable = MLO_ENABLE;//For handling MLD interface delete condition
					}
				}
			}
		}
		else {
			continue;
		}
	}
	snprintf(cmd,sizeof(cmd),"syscfg get mlo_%d_grp_names", radioIndex);
	_syscmd(cmd, buf, sizeof(buf));
	buf[strcspn(buf, "\n")] = '\0';
	char* mld_del = buf;
	if(enable == MLO_DISABLE && link == SINGLE_LINK_MLO) {
	    out_token = strtok_r(mld_del," ",&mld_del);
	    while(out_token != NULL)
	    {
	        qca_destroyMLD(out_token);
	        out_token = strtok_r(NULL, " ", &mld_del);
	    }
	    snprintf(cmd,sizeof(cmd),"syscfg set mlo-mld-last-idx 0");
	    system(cmd);
	    snprintf(cmd,sizeof(cmd),"syscfg unset mlo_%d_grp_names", radioIndex);
	    _syscmd(cmd, buf, sizeof(buf));
	}

	memset(cmd, 0, sizeof(cmd));
	memset(buf,0,sizeof(buf));

	snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d mode %s", AP_PREFIX, apIndex, channel_mode);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Failed output : %s\n",__func__, __LINE__, channel_mode);
		return RETURN_ERR;
	}
	strlcpy(g_5g_default_mode, channel_mode, sizeof(g_5g_default_mode));
	system("sleep 1");
	qca_host_apd_sync(radioIndex, channel_mode);
	if (radioIndex == wifi_radios.index_6g) {
    	    for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
	        if(isValidAPIndex(*(ptr+i))) {
		    qca_EnableInterface(*(ptr+i));
		}
	    }
	}

	snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
	_syscmd(cmd, buf, sizeof(buf));
	buf[strcspn(buf, "\n")] = '\0';
	be_enabled = atoi(buf);
	if(be_enabled)
	{
    	    for(int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
    		if(isValidAPIndex(*(ptr+i))) {
    	    	    qca_setMLOPartnerVAPEnable(*(ptr+i));
    		}
    	    }
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg set nl80211-phyMode-%s%d-mode %s",
			AP_PREFIX, apIndex,channel_mode);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	if (pureMode == COSA_DML_WIFI_STD_g )
	{
		gOnly = TRUE;
	}
	else if (pureMode == COSA_DML_WIFI_STD_n)
	{
		nOnly = TRUE;
	}
	else if (pureMode == COSA_DML_WIFI_STD_ac)
	{
		acOnly = TRUE;
	}
	else if (pureMode == COSA_DML_WIFI_STD_ax)
	{
		axOnly = TRUE;
	}
	if (gOnly == TRUE)
		gOnly_flag = 1;
	else
		gOnly_flag = 0;

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREG,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &gOnly_flag, sizeof(gOnly_flag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d gOnly value : %d failed \n", __func__,  __LINE__, gOnly_flag);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-pureg %d",
			AP_PREFIX, apIndex, gOnly_flag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}
	if (nOnly == TRUE)
		nOnly_flag = 1;
	else
		nOnly_flag = 0;

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PUREN,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &nOnly_flag, sizeof(nOnly_flag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d nOnly value : %d failed \n", __func__,  __LINE__, nOnly_flag);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-puren %d",
			AP_PREFIX, apIndex, nOnly_flag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	if (acOnly == TRUE)
		acOnly_flag = 1;
	else
		acOnly_flag = 0;

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd,IEEE80211_PARAM_PURE11AC,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &acOnly_flag, sizeof(acOnly_flag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d acOnly value : %d failed \n", __func__,  __LINE__, acOnly_flag);
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "syscfg set nl80211-vap-%s%d-pure11ac %d",
			AP_PREFIX, apIndex, acOnly_flag);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	if (axOnly == TRUE)
		axOnly_flag = 1;
	else
		axOnly_flag = 0;

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);
	if (ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_PURE11AX,
					QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &axOnly_flag, sizeof(axOnly_flag))) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d axOnly value : %d failed \n", __func__,  __LINE__, axOnly_flag);
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d",
			__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioRxChainMask(int radioIndex, int numStreams)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_RXCHAINMASK;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,radioIndex,numStreams);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",RADIO_PREFIX,radioIndex);
	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &numStreams, sizeof(numStreams))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg set nl80211-radio-%s%d-rxchainmask %d",RADIO_PREFIX, radioIndex, numStreams);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_setRadioTxChainMask(int radioIndex, int numStreams)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int param = OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_TXCHAINMASK;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d:%d\n",__func__, __LINE__,radioIndex,numStreams);

	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"%s%d",RADIO_PREFIX,radioIndex);
	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, param, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &numStreams, sizeof(numStreams))) < 0) {
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg set nl80211-radio-%s%d-txchainmask %d",RADIO_PREFIX, radioIndex, numStreams);

	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	ret = _syscmd("syscfg commit", buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

void wlan_bitrate_to_operated_standards_string(char *bitrate, char *string, char *freq)
{

}

void wlan_operated_standards_to_channel_bandwidth_string(char *wireless_mode, char *string)
{

}

void wlan_wireless_mode_to_supported_standards_string(char *wireless_mode, char *string, char *freq)
{

}

INT wifi_addApAclDevice(INT apIndex, CHAR *DeviceMacAddress)
{
	int ret = 0;
	int mac_mode = 0 ;
	char conf_file[MAX_CONF_SIZE] = {0};
	char accept[MAX_BUF_SIZE] = {0};
	char deny[MAX_BUF_SIZE]    = {0};
	char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
	struct hostapd_params params;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d \n",__func__, __LINE__);

	snprintf(accept, sizeof(accept), "/nvram/hostapd%d.accept",apIndex);
	snprintf(deny, sizeof(deny), "/nvram/hostapd%d.deny",apIndex);

	if(DeviceMacAddress == NULL)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Null value in MacAddress \n",__func__, __LINE__);
		return RETURN_ERR;
	}

	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Invalid AP Index value \n",__func__, __LINE__);
		return RETURN_ERR;
	}
	snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	wifi_getApMacAddressControlMode(apIndex, &mac_mode);

	if(mac_mode == 1 || mac_mode == 2 )
	{
		FILE *fp = fopen(accept, "a+");
		if(fp == NULL)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d file open failed \n",__func__,__LINE__);
			return RETURN_ERR;
		}
		snprintf(cmd, sizeof(cmd), "grep -w %s %s", DeviceMacAddress, deny);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (strlen(buf) == 0) {
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d MacAddress: %s \n",__func__,__LINE__, DeviceMacAddress);
			fprintf(fp, "%s\n",DeviceMacAddress);
			fclose(fp);
			memset(cmd, '\0', sizeof(cmd));
			memset(buf, '\0', sizeof(buf));
			snprintf(cmd, sizeof(cmd), "grep -w accept_mac_file %s", conf_file);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (strlen(buf) == 0) /* Insert */
			{
				params.name   = "accept_mac_file";
				params.value  = accept;
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d param name: %s param value: %s\n",__func__,__LINE__, params.name, params.value);
				ret = qca_FileParamWrite(conf_file, &params, 1);

				if (ret != RETURN_OK) {
					wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to write in hostapd file\n", __func__, __LINE__);
					return RETURN_ERR;
				}
			}
		}
	}
	else if(mac_mode == 0 )
	{
		FILE *fp = fopen(deny, "a+");
		if(fp == NULL)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d file open failed \n",__func__,__LINE__);
			return RETURN_ERR;
		}
		snprintf(cmd, sizeof(cmd), "grep -w %s %s", DeviceMacAddress, deny);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (strlen(buf) == 0) {
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d MacAddress: %s \n",__func__,__LINE__, DeviceMacAddress);
			fprintf(fp, "%s\n",DeviceMacAddress);
			fclose(fp);
			memset(cmd, '\0', sizeof(cmd));
			memset(buf, '\0', sizeof(buf));
			snprintf(cmd, sizeof(cmd), "grep -w deny_mac_file %s", conf_file);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if (strlen(buf) == 0) /* Insert */
			{
				params.name   = "deny_mac_file";
				params.value  = deny;
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d param name: %s param value: %s\n",__func__,__LINE__, params.name, params.value);
				ret = qca_FileParamWrite(conf_file, &params, 1);
				if (ret != RETURN_OK) {
					wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to write in hostapd file\n", __func__, __LINE__);
					return RETURN_ERR;
				}
			}
		}
	}
	else {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Invalid macaddr_acl value \n",__func__,__LINE__);
		return RETURN_ERR;
	}
	if(qca_hostapdRaw_Rem_Add(apIndex) == RETURN_ERR){
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Exiting %s:%d\n",__func__, __LINE__);
		g_reload_oneshot = 0;
		return RETURN_ERR;
	}
#if 0
	char cmd[17] = {0};
	uint8_t buf[6] = {0};
	int ret = 0;

	sscanf(DeviceMacAddress, "%02x:%02x:%02x:%02x:%02x:%02x", &buf[0], &buf[1], &buf[2], &buf[3], &buf[4], &buf[5]);
	snprintf(cmd,sizeof(cmd),"%s%d", AP_PREFIX,apIndex);
	if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, 0, QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION,QCA_NL80211_VENDORSUBCMD_ADDMAC,buf,MACADDRESS_SIZE)) < 0) {
		return RETURN_ERR;
	}
#endif
	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_createAp(int apIndex, int radioIndex, char *essid, unsigned char hideSsid)
{
        return RETURN_ERR;
}

int wifi_enableGreylistAccessControl(unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_getApDASRadiusServer(int apIndex, char *IP_output, unsigned int *Port_output, char *RadiusdasSecret_output)
{
       char conf_file[MAX_CONF_SIZE] = {0};
       char buf[MAX_BUF_SIZE] = {0};
       int ret = 0;

       wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

       if(IP_output == NULL || !Port_output || RadiusdasSecret_output == NULL)
       {
               return RETURN_ERR;
       }

       if(!isValidAPIndex(apIndex))
       {
               wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
               return RETURN_ERR;
       }

       snprintf(conf_file,sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF,apIndex);

       ret = qca_FileParamRead(conf_file, "radius_das_client", buf, sizeof(buf));

       if(ret == RETURN_ERR)
       {
               return RETURN_ERR;
       }
       sscanf(buf, "%s %s", IP_output, RadiusdasSecret_output);

       ret = qca_FileParamRead(conf_file, "radius_das_port", buf, sizeof(buf));

       if(ret == RETURN_ERR)
       {
               return RETURN_ERR;
       }

       *Port_output = atoi(buf);

       wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
       return RETURN_OK;
}

int wifi_pushApSsidAdvertisementEnable(int apIndex, unsigned char enable)
{
        return RETURN_ERR;
}

int wifi_setApAuthMode(int apIndex, int mode)
{
        return RETURN_ERR;
}

int do_MacFilter_Addrule()
{
        return RETURN_ERR;
}

int do_MacFilter_Delrule()
{
        return RETURN_ERR;
}

int wifi_setEAP_Param(unsigned int apIndex, unsigned int value, char *param)
{
        return RETURN_ERR;
}

void wlan_encryption_mode_to_string(char *encryption_mode, char *string)
{

}

int wifi_getRadioStatsReceivedSignalLevel(int radioIndex, int signalIndex, int *SignalLevel)
{
        return RETURN_ERR;
}

INT wifi_getRadioUpTime(INT radioIndex, ULONG *output)
{
	char cmd[MAX_CMD_SIZE] = {0};
	int apIndex = 0;
	int ret = 0;
	int i = 0;
	unsigned long hrs, min, sec = 0;
	char radio_uptime[20];
	char uptime_tokens[10][10];
	char *context = NULL;
	unsigned long uptime_seconds = 0;
	char *token_t;
	int uptime[20] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG, "Inside %s:%d:%d\n", __func__, __LINE__, radioIndex);
	apIndex = qca_getDefaultApIndex(radioIndex);

	wifi_hal_dbg_print(WIFI_HAL_DBG, "%s%d apIndex: %d \n", __func__, __LINE__, apIndex);
	*output = 0;

	snprintf(cmd, sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if ((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd, IEEE80211_PARAM_UPTIME, QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION, QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS, &uptime, sizeof(uptime))) < 0) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s%d wifi_getRadioUpTime failed \n", __func__, __LINE__);
		return RETURN_ERR;
	}

	snprintf(radio_uptime, sizeof(radio_uptime), "%s", (char*)uptime);

	token_t =  strtok_r(radio_uptime, " ", &context);
	while(token_t != NULL) {
		strlcpy(&uptime_tokens[i], token_t, sizeof(uptime_tokens));
		token_t = strtok_r(NULL, " ", &context);
		i++;
	}

	/* Convert to seconds from hh:mm:ss format */
	hrs = atoi(uptime_tokens[0]);
	min = atoi(uptime_tokens[2]);
	sec = atoi(uptime_tokens[4]);

	uptime_seconds = ((hrs * 3600) + (min * 60) + (sec));
	*output = uptime_seconds;

	return RETURN_OK;
}

int wifi_getWifiTrafficStats(int apIndex, wifi_trafficStats_t *output_struct)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    FILE *fp;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
                       apIndex);

    if(!output_struct)
    {
        return RETURN_ERR;
    }

    if(!isValidAPIndex(apIndex))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "apstats -v -i %s%d",AP_PREFIX, apIndex);

    fp = popen(cmd,"r");

    while(!feof(fp))
    {
        fgets(cmd,sizeof(buf),fp);

        if(strstr(cmd,"Tx failures")!=NULL)
        sscanf(cmd,"Tx failures = %lu",&(output_struct->wifi_ErrorsSent));

        if(strstr(cmd,"Rx errors")!=NULL)
        sscanf(cmd,"Rx errors = %lu",&(output_struct->wifi_ErrorsReceived));

        if(strstr(cmd,"Tx Unicast Data Packets")!=NULL)
        sscanf(cmd,"Tx Unicast Data Packets = %lu",
               &(output_struct->wifi_UnicastPacketsSent));

        if(strstr(cmd,"Rx Unicast Data Packets")!=NULL)
        sscanf(cmd,"Rx Unicast Data Packets = %lu",
               &(output_struct->wifi_UnicastPacketsReceived));

        if(strstr(cmd,"Host Discard")!=NULL)
        sscanf(cmd,"Host Discard = %lu",
               &(output_struct->wifi_DiscardedPacketsSent));

        if(strstr(cmd,"Rx Dropped")!=NULL)
        sscanf(cmd,"Rx Dropped = %lu",
               &(output_struct->wifi_DiscardedPacketsReceived));

        if(strstr(cmd,"Tx multicast Data Packets")!=NULL)
        sscanf(cmd,"Tx multicast Data Packets = %lu",
               &(output_struct->wifi_MulticastPacketsSent));

        if(strstr(cmd,"Rx multicast Data Packets")!=NULL)
        sscanf(cmd,"Rx multicast Data Packets = %lu",
               &(output_struct->wifi_MulticastPacketsReceived));

        if(strstr(cmd,"Tx Broadcast Data Packets")!=NULL)
        sscanf(cmd,"Tx Broadcast Data Packets = %lu",
               &(output_struct->wifi_BroadcastPacketsSent));

        if(strstr(cmd,"Rx Broadcast Data Packets")!=NULL)
        sscanf(cmd,"Rx Broadcast Data Packets = %lu",
               &(output_struct->wifi_BroadcastPacketsRecevied));
    }
    pclose(fp);

    output_struct->wifi_UnknownPacketsReceived = 0;

    wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK, Exiting %s:%d\n",__func__, __LINE__);
    return RETURN_OK;
}

int wifi_applyGASConfiguration(wifi_GASConfiguration_t *input_struct)
{
        return RETURN_ERR;
}

int wifi_connect(INT ap_index, wifi_bss_info_t *bss)
{
        return RETURN_ERR;
}

int check_duplicate(char *buf, char *match)
{
    char *context;
    char *token = strtok_r(buf, " ", &context);

    while(token != NULL) {
          if (strcmp(match, token) == 0) {
              return 1;
          }
          token = strtok_r(NULL, " ", &context);
    }
    return 0;
}

int qca_wireless_section_sync()
{
    char buf[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char wireless_sec[MAX_CMD_SIZE] = {0};
    char vap_list[MAX_CMD_SIZE] = {0};
    char wifi_list[MAX_BUF_SIZE] = {0};
    char radio_2g[10] = {0};
    char radio_5g[10] = {0};
    char virtual_vap[10] = {0};
    char vifs_2g[MAX_CMD_SIZE] = {0};
    char vifs_5g[MAX_CMD_SIZE] = {0};
    char *vifs = NULL;
    char *ifname=NULL;
    char* rest = NULL;
    int enable = -1;
    int frequency = -1;
    int ret = -1;

    memset(cmd,0,sizeof(cmd));
    memset(buf,0,sizeof(buf));

    snprintf(cmd, sizeof(cmd), "ip link show | grep ' wifi'| awk -F': ' '{print $2}' |tr \"\\n\" ' '");
    ret = _syscmd(cmd, wifi_list, sizeof(wifi_list));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    wifi_list[strcspn(wifi_list, "\n")] = '\0';

    rest = wifi_list;

    ifname = strtok_r(rest, " ", &rest);
    while (ifname != NULL)
    {

        memset(cmd,0,sizeof(cmd));
        memset(buf,0,sizeof(buf));

        snprintf(cmd,sizeof(cmd),"syscfg get wireless.%s.enable",ifname);
        ret = _syscmd(cmd, buf, sizeof(buf));
        buf[strcspn(buf, "\n")] = '\0';
        if ((ret != 0) && (strlen(buf) == 0))
        {
            return RETURN_ERR;
        }
        enable = atoi(buf);
        if(!enable)
        {
            ifname = strtok_r(NULL, " ", &rest);
            continue;
        }
        else
        {
            memset(cmd,0,sizeof(cmd));
            memset(buf,0,sizeof(buf));

            snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/supported_bands | cut -b 1", ifname);
            buf[strcspn(buf, "\n")] = '\0';
            ret = _syscmd(cmd, buf, sizeof(buf));
            if((ret != 0) || (strlen(buf) == 0)) {
                return RETURN_ERR;
            }
            frequency = atoi(buf);
            if (frequency == 2) {
                strlcpy(radio_2g,ifname,sizeof(radio_2g));
            }
            else if (frequency == 5) {
                strlcpy(radio_5g,ifname,sizeof(radio_5g));
            }
       }

        ifname = strtok_r(NULL, " ", &rest);
    }
    //ath loop
    memset(cmd,0,sizeof(cmd));
    memset(buf,0,sizeof(buf));

    snprintf(cmd, sizeof(cmd), "ip link show | grep 'ath'| awk -F': ' '{print $2}' |tr \"\\n\" ' '");
    ret = _syscmd(cmd, vap_list, sizeof(vap_list));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }
    vap_list[strcspn(vap_list, "\n")] = '\0';

    rest = vap_list;
    //ifname = NULL;

    ifname = strtok_r(rest, " ", &rest);
    while (ifname != NULL)
    {
        if ((strncmp(ifname,"ath",strlen("ath")) == 0) && (strstr(ifname,".") == NULL) ) {
            memset(cmd,0,sizeof(cmd));
            memset(buf,0,sizeof(buf));

            snprintf(cmd,sizeof(cmd),"syscfg get wireless.%s.MapBSSType",ifname);
            ret = _syscmd(cmd, buf, sizeof(buf));
            buf[strcspn(buf, "\n")] = '\0';
            if ((ret != 0) && (strlen(buf) == 0))
            {
                return RETURN_ERR;
            }
            enable = atoi(buf);
            if (enable <= 16) {
                ifname = strtok_r(NULL, " ", &rest);
                continue;
            }

            memset(cmd,0,sizeof(cmd));
            memset(buf,0,sizeof(buf));

            snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/parent",ifname);
            ret = _syscmd(cmd, buf, sizeof(buf));
            buf[strcspn(buf, "\n")] = '\0';
            if ((ret != 0) && (strlen(buf) == 0))
            {
                return RETURN_ERR;
            }

            if (!strncmp(buf ,radio_2g, sizeof(buf))) {
                strlcat(vifs_2g, ifname, MAX_CMD_SIZE);
                strlcat(vifs_2g, " ", MAX_CMD_SIZE);
            }
            else if (!strncmp(buf ,radio_5g, sizeof(buf))) {
                strlcat(vifs_5g, ifname, MAX_CMD_SIZE);
                strlcat(vifs_5g, " ", MAX_CMD_SIZE);
            }
        }
        ifname = strtok_r(NULL, " ", &rest);
    }

    memset(cmd,0,sizeof(cmd));
    memset(buf,0,sizeof(buf));

    snprintf(cmd, sizeof(cmd), "syscfg get wireless.ezmesh.virtual_vap_index");
    ret = _syscmd(cmd, vap_list, sizeof(vap_list));
    vap_list[strcspn(vap_list, "\n")] = '\0';

    snprintf(wireless_sec, sizeof(wireless_sec), "%s %s%s %s%s",radio_2g,vifs_2g,radio_5g,vifs_5g,vap_list);
    snprintf(cmd, sizeof(cmd), "syscfg set wireless_section \"%s\"",wireless_sec);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "syscfg commit");
        system(cmd);

    return RETURN_OK;
}

//syscfg wireless section update from rdk_hleper.sh[EasyMesh]
int wifi_wireless_section_update(int apIndex) 
{ 
    char buf_radio[MAX_BUF_SIZE] = {0};
    char buf_vifs[MAX_BUF_SIZE] = {0};
    char vap_name[MAX_BUF_SIZE] = {0};
    char temp[MAX_BUF_SIZE] = {0};
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret;
    int len = 0;
        snprintf(vap_name, sizeof(vap_name), "%s%d", AP_PREFIX, apIndex);
	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg get wireless_section");
	ret = _syscmd(cmd, buf, sizeof(buf));
	len = strlen(buf);
	buf[len-1]= '\0';

	memset(buf_radio, '\0', sizeof(buf_radio));
	strlcpy(buf_radio, buf, sizeof(buf_radio));
	if (!check_duplicate(buf_radio, vap_name)) {
		if (buf[0] == '\0') {
			memset(cmd, '\0', sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", vap_name);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0)) {
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}
		} else {
			memset(cmd, '\0', sizeof(cmd));
			memset(temp, '\0', sizeof(temp));
			snprintf(temp, sizeof(temp), "\"%s %s\"", buf, vap_name);
			char *tmp = strstr(buf, "wifi0");
			char w0[256] = "\0";
			char w1[256] = "\0";
			if ((tmp != NULL) && (apIndex % 2 == 0)) {
				strlcpy(w0, tmp, sizeof(w0));
				strlcpy(w1, buf, tmp - buf);

				snprintf(temp, sizeof(temp), "\"%s %s %s\"", w1, vap_name, w0);
			} else {
				snprintf(temp, sizeof(temp), "\"%s %s\"", buf, vap_name);
			}
			snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", temp);
			ret = _syscmd(cmd, buf, sizeof(buf));
	                if ((ret != 0) && (strlen(buf) == 0)) {
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}
		}
	}
	return RETURN_OK;
}

int wifi_createVAP(wifi_radio_index_t index, wifi_vap_info_map_t *map)
{
	int i, apIndex, ret,enable,acl_mode;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	char radio_name[8] = {0};
	char buf_radio[MAX_BUF_SIZE] = {0};
	char buf_vifs[MAX_BUF_SIZE] = {0};
	char temp[MAX_BUF_SIZE] = {0};
	char mac_addr[MAX_BUF_SIZE] = {0};
	char vap_name[MAX_BUF_SIZE] = {0};
	g_reload_oneshot = 1;
	int  len = 0;
	int value;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d radioIndex: %d\n",__func__, __LINE__,index);

	wifi_getRadioIfName(index, radio_name);

	for (i = 0; i < map->num_vaps; i++)
	{
		apIndex = map->vap_array[i].vap_index;

		wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d apindex: %d\n",__func__, __LINE__, i);

		wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d apindex: %d SSIDEnable: %d\n",__func__, __LINE__, apIndex, map->vap_array[i].u.bss_info.enabled);

		//Updating the MapBSSType value when enabling or disabling VAP through dmcli
		if(map->vap_array[i].u.bss_info.enabled)
		{
			snprintf(cmd, sizeof(cmd), "syscfg set wireless.ath%d.MapBSSType %d", apIndex, MAP_BSS_TYPE_FRONTHAUL);
		}
		else
		{
			snprintf(cmd, sizeof(cmd), "syscfg set wireless.ath%d.MapBSSType %d", apIndex, MAP_BSS_TYPE_TEARDOWN);
		}

		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			return RETURN_ERR;
		}

		memset(buf, 0, sizeof(buf));
		ret = _syscmd("syscfg commit", buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			return RETURN_ERR;
		}

		ret = wifi_setSSIDEnable(apIndex, map->vap_array[i].u.bss_info.enabled);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setSSIDEnable failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}

                ret = qca_mapbsstype_status(apIndex);
                if ( (ret == MAP_BSS_TYPE_TEARDOWN ) || (ret == RETURN_ERR )) { // MESH skip bringing up of teardown vaps
                        continue;
                }

		// Fetching the VAP Name
		snprintf(vap_name, sizeof(vap_name), "%s%d", AP_PREFIX, apIndex);

		// Updating Enabled or disabled of VAP Status
		if (isValidAPIndex(apIndex)) {
			memset(cmd, '\0', sizeof(cmd));
			memset(buf, '\0', sizeof(buf));
			snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.disabled %d", vap_name, !map->vap_array[i].u.bss_info.enabled);
			ret = _syscmd(cmd, buf, sizeof(buf));
			if ((ret != 0) && (strlen(buf) == 0)) {
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
				return RETURN_ERR;
			}
		}

		if (!map->vap_array[i].u.bss_info.enabled)
		{
			continue;
		}

		// wireless section
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg get wireless_section");
		ret = _syscmd(cmd, buf, sizeof(buf));
		len = strlen(buf);
		buf[len-1]= '\0';

		//Updating VAPs to respective radios in the wireless_section for ezmesh during runtime VAP enable/disable
		memset(buf_radio, '\0', sizeof(buf_radio));
		strlcpy(buf_radio, buf, sizeof(buf_radio));
		if (!check_duplicate(buf_radio, vap_name)) {
			if (buf[0] == '\0') {
				memset(cmd, '\0', sizeof(cmd));
				snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", vap_name);
				ret = _syscmd(cmd, buf, sizeof(buf));
			} else {
				memset(cmd, '\0', sizeof(cmd));
				memset(temp, '\0', sizeof(temp));
				snprintf(temp, sizeof(temp), "\"%s %s\"", buf, vap_name);
				char *tmp = strstr(buf, "wifi0");
				char w0[256] = "\0";
				char w1[256] = "\0";
				if ((tmp != NULL) && (apIndex % 2 == 0)) {
					strlcpy(w0, tmp, sizeof(w0));
					strlcpy(w1, buf, tmp - buf);

					snprintf(temp, sizeof(temp), "\"%s %s %s\"", w1, vap_name, w0);
				} else {
					snprintf(temp, sizeof(temp), "\"%s %s\"", buf, vap_name);
				}
				snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", temp);
				ret = _syscmd(cmd, buf, sizeof(buf));
			}
		}

		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		// vifs configuration
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg get wireless.%s.vifs", radio_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		len = strlen(buf);
		buf[len-1]= '\0';

		memset(buf_vifs, '\0', sizeof(buf_vifs));
		strlcpy(buf_vifs, buf, sizeof(buf_vifs));

		if (!check_duplicate(buf_vifs, vap_name)) {
			if (buf[0] == '\0') {
				memset(cmd, '\0', sizeof(cmd));
				snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.vifs %s", radio_name, vap_name);
				ret = _syscmd(cmd, buf, sizeof(buf));
			} else {
				memset(cmd, '\0', sizeof(cmd));
				memset(temp, '\0', sizeof(temp));
				snprintf(temp, sizeof(temp), "\"%s %s\"", buf, vap_name);
				snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.vifs %s", radio_name, temp);
				ret = _syscmd(cmd, buf, sizeof(buf));
			}
		}
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"RAM check here Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		// VAP Configuration
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s wifi-iface", vap_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.TYPE wifi-iface", vap_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.device %s", vap_name, radio_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.ifname %s", vap_name, vap_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.ssid %s", vap_name, map->vap_array[i].u.bss_info.ssid);
		wifi_hal_dbg_print(WIFI_HAL_ERR,"  SSID cmd [%s]", cmd);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		// wps_pbc
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.wps_pbc %d", vap_name, map->vap_array[i].u.bss_info.wps.enable);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		// mode
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.mode ap", vap_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg commit");
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		ret = wifi_setSSIDName(apIndex,map->vap_array[i].u.bss_info.ssid);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setSSIDName failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_setApSsidAdvertisementEnable(apIndex,map->vap_array[i].u.bss_info.showSsid);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApSsidAdvertisementEnable failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_setApIsolationEnable(apIndex,map->vap_array[i].u.bss_info.isolation);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApIsolationEnable failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		wifi_setApManagementFramePowerControl(apIndex,map->vap_array[i].u.bss_info.mgmtPowerControl);
		if (map->vap_array[i].u.bss_info.bssMaxSta == 0) {
			/* To be modified */
			map->vap_array[i].u.bss_info.bssMaxSta = 75;
		}

		ret = wifi_setApMaxAssociatedDevices(apIndex, map->vap_array[i].u.bss_info.bssMaxSta);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApMaxAssociatedDevices failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_setBSSTransitionActivation(apIndex,map->vap_array[i].u.bss_info.bssTransitionActivated);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setBSSTransitionActivation failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_setNeighborReportActivation(apIndex,map->vap_array[i].u.bss_info.nbrReportActivated);
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setNeighborReportActivation failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		if (map->vap_array[i].u.bss_info.mac_filter_enable == false)
			acl_mode = 0;
		else
		{
			if (map->vap_array[i].u.bss_info.mac_filter_mode == wifi_mac_filter_mode_black_list)
				acl_mode = 2;
			else
				acl_mode = 1;
		}
		ret = wifi_setApMacAddressControlMode(apIndex, acl_mode);
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApMacAddressControlMode failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret =  wifi_setApWpsConfiguration(apIndex, &(map->vap_array[i].u.bss_info.wps));
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApWpsConfiguration failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_updateApSecurity(apIndex, &(map->vap_array[i].u.bss_info.security));
		if (ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_updateApSecurity failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		ret = wifi_setApWmmEnable(apIndex,map->vap_array[i].u.bss_info.wmm_enabled);
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setApWmmEnable failed %s:%d\n",__func__, __LINE__);
			//return RETURN_ERR;
		}
		//wifi_applySSIDSettings(apIndex);
		if (g_reload_oneshot){
			if(qca_hostapdRaw_Rem_Add(apIndex) == RETURN_ERR){
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Exiting %s:%d\n",__func__, __LINE__);
				g_reload_oneshot = 0;
				return RETURN_ERR;
			}
			ret = qca_dpp_reload(apIndex);
			if (ret == RETURN_ERR)
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"RETURN_ERR, Exiting %s:%d\n",__func__,__LINE__);
			}
		}
		// Network Config
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/upper_b*/uevent | grep INTERFACE | cut -d '=' -f 2-", vap_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		len = strlen(buf);
		buf[len-1]= '\0';
		wifi_hal_dbg_print(WIFI_HAL_ERR," cmd [%s] buf[%s]", cmd, buf);
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.network %s", vap_name, buf);
		wifi_hal_dbg_print(WIFI_HAL_ERR,"  Network cmd [%s]", cmd);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}
		//enabling RRM
		snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d rrm 1", AP_PREFIX, apIndex);
		system(cmd);
		/*Handling for 11BE - While VAP params are changed for a single vap, wpa_cli remove add is done,
		Which brings all other link vaps down. Hence handled it*/
		qca_setMLOPartnerVAPEnable(apIndex);
	}

	if(global_boot_time_trigger)
	{
		snprintf(cmd, sizeof(cmd), "syscfg get ACS_global_Enable-%s%d-mode",RADIO_PREFIX,index);
		_syscmd(cmd, buf, sizeof(buf));
		value = atoi(buf);
		if (value == 1)
		{
			global_acs_syscfg_enable =1;
			wifi_setRadioAutoChannelEnable(index,1);
#ifndef _PLATFORM_IPQ807x
			if(index == RDK_6G_RADIO)
			{
				global_boot_time_trigger = 0;
				global_acs_syscfg_enable = 1;
			}
#else
			if(index == RDK_5G_RADIO)
			{
				global_boot_time_trigger = 0;
				global_acs_syscfg_enable = 1;
			}
#endif
		}
	}
#ifndef _PLATFORM_IPQ807x
	if (index == RDK_6G_RADIO)      //6G iterate all VAPs and reload
	{
		for (int j = 0; j<MAX_6G_INTERFACES; j++)
		{
			if(isValidAPIndex(VAP_RADIO_6G[j]))
			{
				qca_EnableInterface(VAP_RADIO_6G[j]);
			}
		}
	}
#endif
	g_reload_oneshot = 0; //global value for reload optimisation
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

static void qca_getIndextoCopy(int apIndex, int* indexToCopy)
{
#ifndef _PLATFORM_IPQ807x
	if((apIndex >= MIN_6G_ADD_VAP_IDX && apIndex <= MAX_6G_ADD_VAP_IDX) || (apIndex == MAX_ADDITIONAL_VAP_IDX))
	{
		*indexToCopy = PRI_6G;
	}
	else if(apIndex % 2)
#else
    if(apIndex % 2)
#endif
	{
		*indexToCopy = PRI_5G;
	}
	else
	{
		*indexToCopy = PRI_2G;
	}

}

static INT qca_createVapPrepareHostapdConf(int apIndex)
{
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d, Start of function\n",__func__, __LINE__, apIndex);

	char cmd[MAX_CMD_SIZE] = {0};
	char def_hostapd_file[MAX_BUF_SIZE], hostapd_file[MAX_BUF_SIZE];
	char buf[MAX_BUF_SIZE] = {0};
	char ctrl_interface[MAX_BUF_SIZE], def_ssid[MAX_BUF_SIZE];
	char def_mode[MAX_BUF_SIZE];
	int ret, radioIndex;

	int index = 0;
	qca_getIndextoCopy(apIndex, &index);

	wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: Default file does not exits. Getting file from index: %d ",__func__, index);
	snprintf(def_hostapd_file, sizeof(def_hostapd_file), "%s%d.conf", DEFAULT_HOSTAPD_AP_CONF, index);
	if(( access(def_hostapd_file, F_OK) != -1 ))
	{
		wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: Default file %s successfull!!\n", __func__,
				def_hostapd_file);
	}

	hostapd_file[0] = '\0';
	snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF,
			apIndex);
	if( access(hostapd_file, F_OK) != -1 )
	{
		wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: %s file allready exits!!\n", __func__,
				hostapd_file);
	}
	else
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file does not exits. Preparing from %s "
				"file\n",__func__, hostapd_file, def_hostapd_file);
		snprintf(cmd, sizeof(cmd), "cp %s %s", def_hostapd_file, hostapd_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			return RETURN_ERR;
		}
		char ssid_name[MAX_BUF_SIZE] = {0};
		char interface_name[MAX_BUF_SIZE] = {0};
		struct hostapd_params params;
		int ret = 0;

#ifndef _PLATFORM_IPQ807x
                snprintf(ssid_name,sizeof(ssid_name), "rdkb_alder%d", apIndex);
#else
                snprintf(ssid_name,sizeof(ssid_name), "rdkb_hawkeye%d", apIndex);
#endif

		snprintf(interface_name,sizeof(interface_name), "%s%d", AP_PREFIX, apIndex);
		params.name = "ssid";
		params.value = ssid_name;
		ret = qca_FileParamWrite(hostapd_file, &params, 1);

		if(ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Set ssid failed at line %d with apIndex %d\n",__func__, __LINE__, apIndex);
			return RETURN_ERR;
		}

		params.name = "interface";
		params.value = interface_name;
		ret = qca_FileParamWrite(hostapd_file, &params, 1);

		if(ret == RETURN_ERR)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Set interface failed at line %d with apIndex %d\n",__func__, __LINE__, apIndex);
			return RETURN_ERR;
		}
#if defined (_PLATFORM_IPQ807x) || defined (_PLATFORM_IPQ53xx)
        ret = wifi_getApRadioIndex(apIndex, &radioIndex);
        if(ret == RETURN_ERR)
        {
            return RETURN_ERR;
        }
        snprintf(ctrl_interface, sizeof(ctrl_interface), "\/var\/run\/hostapd-wifi%d", radioIndex);
        snprintf(cmd,sizeof(cmd),"sed -i \"s~^ctrl_interface=.*~ctrl_interface=%s~\" %s",ctrl_interface,hostapd_file);
        system(cmd);
#endif
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

static void qca_stringToCommand(char *str)
{
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
	for(int i = 0; str[i] != '\0'; i++)
	{
		if(str[i] == '=')
		{
			str[i] = ' ';
		}
		else if(str[i] == '\n')
		{
			str[i] = '\0';
			break;
		}
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
}

static int qca_createVapSetCfg(int apIndex, int indexToCopy)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char temp_file[MAX_BUF_SIZE] = "/tmp/createVapSetCfg_file.txt";
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,
			apIndex);
	if(apIndex < MIN_ADDITIONAL_VAP_IDX || apIndex > MAX_ADDITIONAL_VAP_IDX)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"syscfg show | grep nl80211 | grep -w %s%d | sed 's/^/syscfg set /' | sed 's/%s%d/%s%d/g' > %s",
			AP_PREFIX, indexToCopy, AP_PREFIX, indexToCopy, AP_PREFIX, apIndex, temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg show | grep iwconfig | grep -w %s%d | sed 's/^/syscfg set /' | sed 's/%s%d/%s%d/g' >> %s",
			AP_PREFIX, indexToCopy, AP_PREFIX, indexToCopy, AP_PREFIX, apIndex, temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	FILE *fp = fopen(temp_file, "r");
	if(fp == NULL)
	{
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		return RETURN_ERR;
	}

	memset(cmd, 0, sizeof(cmd));
	while( fgets(cmd, MAX_BUF_SIZE, fp) != NULL )
	{
		qca_stringToCommand(cmd);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (ret != 0)
		{
			fclose(fp);
			memset(cmd, 0, sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
			ret = _syscmd(cmd, buf, sizeof(buf));
			return RETURN_ERR;
		}
		memset(cmd, 0, sizeof(cmd));
	}
	snprintf(cmd, sizeof(cmd), "syscfg commit");
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		fclose(fp);
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		return RETURN_ERR;
	}
	fclose(fp);
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int qca_additionalVapInfoMap (unsigned int vap_index, wifi_vap_info_t *map)
{
	int ret = 0;
	BOOL enabled = FALSE;
	char buf[256];
	INT mode;
	char security_mode[128] = {'\0'}, encryption[128] = {'\0'},mfpstr[128] = {'\0'};
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d\n",__func__, __LINE__);
	if(map == NULL)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s NULL return error \n",__func__);
                return RETURN_ERR;
        }
	if(!isValidAPIndex(vap_index))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}
	ret=wifi_getSSIDName(vap_index, buf);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG," %s unable to get SSID Name %dand %d:%s\n",__func__, (int)index,vap_index,buf);
		map->u.bss_info.ssid[0] = '\0';
		//return RETURN_ERR;
	}
	strlcpy(map->u.bss_info.ssid, buf, sizeof(map->u.bss_info.ssid));
	ret = wifi_getSSIDEnable(vap_index, &enabled); //##
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s failed to get SSIDEnable for index %d\n",__func__, vap_index);
		map->u.bss_info.enabled= FALSE;
		//return RETURN_ERR;
	}
	map->u.bss_info.enabled= enabled;
	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s SSID Enable status %d: %d: %d\n",__FUNCTION__,vap_index,enabled,map->u.bss_info.enabled);
	ret=wifi_getApSsidAdvertisementEnable(vap_index, &enabled);	//##
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get showSSID status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
		map->u.bss_info.showSsid= TRUE;
		//return RETURN_ERR;
	}
	map->u.bss_info.showSsid= enabled;
	ret=wifi_getApIsolationEnable(vap_index,&enabled);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get ApIsolation %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
		map->u.bss_info.isolation= FALSE;
		//return RETURN_ERR;
	}
	map->u.bss_info.isolation= enabled;
	map->u.bss_info.mgmtPowerControl= 0;//not supported
	ret=wifi_getApMaxAssociatedDevices(vap_index,&map->u.bss_info.bssMaxSta);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get MaxAssDev %dand %d:%d\n",__func__, (int)index,vap_index,ret);
		map->u.bss_info.bssMaxSta= 75;
		//return RETURN_ERR;
	}
	ret=wifi_getBSSTransitionActivation(vap_index, &enabled);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get BSSTransistion status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
		map->u.bss_info.bssTransitionActivated= FALSE;
		//return RETURN_ERR;
	}
	map->u.bss_info.bssTransitionActivated= enabled;
	ret=wifi_getNeighborReportActivation(vap_index, &enabled);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get neighborreport Activation status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
		map->u.bss_info.nbrReportActivated= FALSE;
		//return RETURN_ERR;
	}
	map->u.bss_info.nbrReportActivated= enabled;
	ret = wifi_getApSecurity(vap_index, &map->u.bss_info.security);
	if(ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApSecurity failed, apIndex=[%d]\n",
				__FUNCTION__, vap_index);
		//return RETURN_ERR;
	}
	ret=wifi_getApSecurityKeyPassphrase(vap_index,map->u.bss_info.security.u.key.key);
	if(ret == RETURN_OK)
	{
		map->u.bss_info.security.u.key.type= wifi_security_key_type_pass;
	}
	else
	{
		if(wifi_getApSecurityPreSharedKey(vap_index,map->u.bss_info.security.u.key.key) == RETURN_OK)
			map->u.bss_info.security.u.key.type= wifi_security_key_type_psk;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: security.key.type: %d, ath%d\n",  __FUNCTION__,map->u.bss_info.security.u.key.type, vap_index);
	ret=wifi_getApMacAddressControlMode(vap_index, &mode);
	if(ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApMacAddressControlMode failed, apIndex=[%d]\n",
				__FUNCTION__, vap_index);
		map->u.bss_info.mac_filter_enable= FALSE;
		//return RETURN_ERR;
	}

	if(mode == 0)
		map->u.bss_info.mac_filter_enable= FALSE;
	else
		map->u.bss_info.mac_filter_enable= TRUE;
	if(mode == 1)
		map->u.bss_info.mac_filter_mode= wifi_mac_filter_mode_white_list;
	else if(mode == 2)
		map->u.bss_info.mac_filter_mode= wifi_mac_filter_mode_black_list;
	ret = wifi_getApWpsConfiguration(vap_index, &(map->u.bss_info.wps));
	if(ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApWpsConfiguration failed, vapIndex=[%d]\n",
				__FUNCTION__, vap_index);
		//return RETURN_ERR;
	}
	ret=wifi_getApWmmEnable(vap_index, &(map->u.bss_info.wmm_enabled));
	if(ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApWmmEnable failed, vapIndex=[%d]\n",
				__FUNCTION__, vap_index);
		//return RETURN_ERR;
	}
	memset(buf, 0, sizeof(buf));
	ret=wifi_getBaseBSSID(vap_index, buf);
	if(ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getBaseBSSID failed, vapIndex=[%d]\n",
				__FUNCTION__, vap_index);
		//return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s BSSID buf: %s\n", __FUNCTION__, buf);
	sscanf(buf, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
			&map->u.bss_info.bssid[0],
			&map->u.bss_info.bssid[1],
			&map->u.bss_info.bssid[2],
			&map->u.bss_info.bssid[3],
			&map->u.bss_info.bssid[4],
			&map->u.bss_info.bssid[5]);
	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK Exiting %s\n", __FUNCTION__);
	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d vapIndex :%d SSID Enbale: %d\n",__FUNCTION__,__LINE__,vap_index,map->u.bss_info.enabled);
	return RETURN_OK;

}

int wifi_createDynamicVAP(int apIndex)
{
	int ret;
	int indexToCopy = 0;
	int  radioIndex = 0;
	BOOL ssid_advertisement_enable;
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};

	wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Inside "
			"Interface : %s%d\n", __func__, AP_PREFIX, apIndex);

	qca_getIndextoCopy(apIndex, &indexToCopy);
	radioIndex = indexToCopy;

	snprintf(cmd, sizeof(cmd), "syscfg get wifi%d-ppe_vp", radioIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		return RETURN_ERR;
	}

	char ppe_vp_from_syscfg [MAX_BUF_SIZE] = {0};
	memset(ppe_vp_from_syscfg, 0 , sizeof(ppe_vp_from_syscfg));
	strlcpy(ppe_vp_from_syscfg, buf, strlen(buf));

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d  wlanmode ap ppe_vp %s -cfg80211", AP_PREFIX, apIndex, RADIO_PREFIX, radioIndex, ppe_vp_from_syscfg);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
	wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing wlanconfig command for apIndex - %s%d in function%s : %d\n", AP_PREFIX, apIndex, __func__, __LINE__);
	}

	ret = qca_createVapPrepareHostapdConf(apIndex);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error preparing Hostapd Conf for "
				"Interface : %s%d\n", __func__, AP_PREFIX, apIndex);
	}
	qca_getIndextoCopy(apIndex, &indexToCopy);

	ret = qca_createVapSetCfg(apIndex, indexToCopy);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error in Set Cfg for %s%d\n", __func__, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	ret = qca_addInterface(apIndex);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	ret = wifi_setApEnable(apIndex, TRUE);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

#if 0
	if(apIndex == HOME_2G || apIndex == HOME_5G )
	{
		ssid_advertisement_enable = FALSE;
	}
	else
	{
		ssid_advertisement_enable = TRUE;
	}

	ret = wifi_setApSsidAdvertisementEnable(apIndex, ssid_advertisement_enable);
	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}

	if(qca_applyWiFiConfigFromSyscfg(apIndex) == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Config for Interface : %s%d is not "
				"present, or apply error\n", __func__, AP_PREFIX, apIndex);
	}
#endif
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

static INT qca_deleteVapDelHostapdConf(int apIndex)
{
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d, Start of function\n",__func__, __LINE__, apIndex);
	char cmd[MAX_CMD_SIZE] = {0};
	char hostapd_file[MAX_BUF_SIZE];
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;

	hostapd_file[0] = '\0';
	snprintf(hostapd_file, sizeof(hostapd_file), "%s%d.conf", HOSTAPD_AP_CONF, apIndex);
	if( access(hostapd_file, F_OK) != -1 )
	{
		wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: %s File exits!! Deleting the file!!\n", __func__, hostapd_file);
		snprintf(cmd, sizeof(cmd), "rm %s", hostapd_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"\n[%s]: Error in deletion of hostapd file!!\n", __func__);
			return RETURN_ERR;
		}
	}
	else
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s File doesn't exit!! Exiting %s\n", __func__,
				hostapd_file, __func__);
		return RETURN_OK;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Exiting %s\n", __func__, __func__);
	return RETURN_OK;
}

static int qca_deleteVapUnsetCfg(int apIndex)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char temp_file[MAX_BUF_SIZE] = "/tmp/deleteVapUnsetCfg_file.txt";
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, apIndex);
	if(apIndex < 0 || apIndex > 50)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Invalid AP Index value \n",__func__);
		return RETURN_ERR;
	}

	snprintf(cmd,sizeof(cmd),"syscfg show | grep nl80211 | grep -w %s%d | sed 's/^/syscfg unset /' | sed 's/=[a-z,A-Z,0-9]*$//g' > %s",
			AP_PREFIX, apIndex, temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"syscfg show | grep iwconfig | grep -w %s%d | sed 's/^/syscfg unset /' | sed 's/=[a-z,A-Z,0-9]*$//g' >> %s",
			AP_PREFIX, apIndex, temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
	{
		return RETURN_ERR;
	}

	FILE *fp = fopen(temp_file, "r");
	if(fp == NULL)
	{
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		return RETURN_ERR;
	}
	memset(cmd, 0, sizeof(cmd));
	while( fgets(cmd, MAX_BUF_SIZE, fp) != NULL )
	{
		ret = _syscmd(cmd, buf, sizeof(buf));
		if (ret != 0)
		{
			fclose(fp);
			memset(cmd, 0, sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
			ret = _syscmd(cmd, buf, sizeof(buf));
			return RETURN_ERR;
		}
		memset(cmd, 0, sizeof(cmd));
	}
	snprintf(cmd, sizeof(cmd), "syscfg commit");
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		fclose(fp);
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
		ret = _syscmd(cmd, buf, sizeof(buf));
		return RETURN_ERR;
	}

	fclose(fp);
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "rm %s", temp_file);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if (ret != 0)
	{
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;

}

static int qca_deleteVapDelInterface(int apIndex)
{
	char cmd[MAX_CMD_SIZE] = {0};
	char hostapd_file[MAX_BUF_SIZE];
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__, apIndex);

	snprintf(cmd, sizeof(cmd), "iw dev %s%d del", AP_PREFIX, apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"Error in deleting Interface!! Exiting %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_deleteDynamicVAP(int apIndex)
{
	int ret;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Inside Interface : %s%d\n", __func__, AP_PREFIX, apIndex);

	//Delete HostapdX.conf
	ret  = qca_deleteVapDelHostapdConf(apIndex);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Error in Deletion of Hostapd %s%d\n", __func__, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	//Delete syscfg
	ret = qca_deleteVapUnsetCfg(apIndex);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Error in Deleting Cfg %s%d\n", __func__, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	//Delete Interface
	ret = qca_deleteVapDelInterface(apIndex);
	if(ret == RETURN_ERR)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: Error in Deleting Interface %s%d\n", __func__, AP_PREFIX, apIndex);
		return RETURN_ERR;
	}

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_disconnect(int ap_index)
{
        return RETURN_ERR;
}

int wifi_enableCSIEngine(int apIndex, mac_address_t sta, BOOL enable)
{
        return RETURN_ERR;
}

int wifi_findNetworks(int ap_index, wifi_channel_t *channel, wifi_bss_info_t **bss, unsigned int *num_bss)
{
        return RETURN_ERR;
}

int wifi_get80211axDefaultParameters(int radio_index, wifi_80211ax_params_t *params)
{
        return RETURN_ERR;
}

int wifi_getAPCapabilities(int ap_index, wifi_ap_capabilities_t *apCapabilities)
{
        return RETURN_ERR;
}

int wifi_getApHotspotElement(int apIndex, BOOL *enabled)
{
        return RETURN_ERR;
}

int wifi_getApRoamingConsortiumElement(int apIndex, wifi_roamingConsortiumElement_t *infoElement)
{
        return RETURN_ERR;
}

int wifi_getApSecurity(int ap_index, wifi_vap_security_t *security)
{
	int ret,i;
	char security_mode[128] = {'\0'}, encryption[128] = {'\0'},mfpstr[128] = {'\0'};
	unsigned char IPAddress[45];
	unsigned char s_IPAddress[45];
	unsigned short port, s_port;
	char RadiusSecret[64] = {0}, s_RadiusSecret[64] = {0};
	ip_addr_t       dasip;
	unsigned int          dasport;
	char            daskey[64] = {0};
	char            _dasip[64];

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d", __func__, __LINE__, ap_index);

	memset(security, 0, sizeof(wifi_vap_security_t));
	ret=wifi_getApSecurityModeEnabled(ap_index,security_mode);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApSecurityModeEnabled failed\n");
		return RETURN_ERR;

	}
	for (i = 0; security_mode_table[i].str_val != NULL; ++i) {
		if (!strcmp(security_mode_table[i].str_val, security_mode)) {
			security->mode = security_mode_table[i].enum_val;
			break;
		}
	}

	ret=wifi_getApSecurityMFPConfig(ap_index,mfpstr);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApSecurityMFPConfig failed\n");
		return RETURN_ERR;
	}
	for (i = 0; mfp_table[i].str_val != NULL; ++i) {
		if (!strcmp(mfp_table[i].str_val, mfpstr)) {
			security->mfp= mfp_table[i].enum_val;
			break;
		}
	}

	ret=wifi_getApWpaEncryptionMode(ap_index,encryption);
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getApWpaEncryptionMode failed\n");
		return RETURN_ERR;
	}

	for (i = 0; encryption_table[i].str_val != NULL; ++i) {
		if (!strcmp(encryption_table[i].str_val, encryption)) {
			security->encr = encryption_table[i].enum_val;
			break;
		}
	}

	/* get wpa psk or passphrase */
	if (security->mode == wifi_security_mode_wpa_personal
			|| security->mode == wifi_security_mode_wpa2_personal
			|| security->mode == wifi_security_mode_wpa3_personal
			|| security->mode == wifi_security_mode_wpa3_transition
			|| security->mode == wifi_security_mode_wpa_wpa2_personal){
		ret=wifi_getApSecurityKeyPassphrase(ap_index,security->u.key.key);
		if(ret == RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s setting Security key type to pass\n", __func__);
			security->u.key.type = wifi_security_key_type_pass;
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s Security key type: %d\n", __func__, security->u.key.type);
		}
		else
		{
			if(wifi_getApSecurityPreSharedKey(ap_index,security->u.key.key) == RETURN_OK)
			{
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s setting Security key type to psk\n", __func__);
				security->u.key.type = wifi_security_key_type_psk;
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s Security key type: %d\n", __func__, security->u.key.type);
			}
		}
	}
	security->wpa3_transition_disable = false;
	if (security->mode == wifi_security_mode_wpa_enterprise
                        || security->mode == wifi_security_mode_wpa2_enterprise
			|| security->mode == wifi_security_mode_wpa_wpa2_enterprise) {
		ret = wifi_getApSecurityRadiusServer(ap_index, IPAddress,&port,RadiusSecret);
		if(ret == RETURN_ERR)
		{
			snprintf(security->u.radius.ip, sizeof(security->u.radius.ip), "0.0.0.0");
			security->u.radius.port = 1812;
			snprintf(security->u.radius.key, sizeof(security->u.radius.key), "qrdk@123");
			return RETURN_ERR;
		}
		snprintf(security->u.radius.ip, sizeof(security->u.radius.ip), IPAddress); //radiusip
		security->u.radius.port = port; //radiusport
		snprintf(security->u.radius.key, sizeof(security->u.radius.key), RadiusSecret); //radiuskey

		ret = wifi_getApSecuritySecondaryRadiusServer(ap_index, s_IPAddress, &s_port, s_RadiusSecret);
		if(ret == RETURN_ERR)
		{
			snprintf(security->u.radius.s_ip, sizeof(security->u.radius.s_ip), "0.0.0.0");
			security->u.radius.s_port = 1812;
			snprintf(security->u.radius.s_key, sizeof(security->u.radius.s_key), "qrdk@123");
			return RETURN_ERR;
		}
		snprintf(security->u.radius.s_ip, sizeof(security->u.radius.s_ip), s_IPAddress); //radiusserverip
		security->u.radius.s_port = s_port; //radiusserverport
		snprintf(security->u.radius.s_key, sizeof(security->u.radius.s_key), s_RadiusSecret); //radiusserverkey

		ret = wifi_getApDASRadiusServer(ap_index, _dasip, &dasport, daskey);
		if(ret == RETURN_ERR)
		{
			security->u.radius.dasport = 3799;
			snprintf(security->u.radius.daskey, 8, "qrdk@123");
			security->u.radius.dasip.family = wifi_ip_family_ipv4;
			if (inet_aton(_dasip, &security->u.radius.dasip.u.IPv4addr) == 0) {
				wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d:%d", __func__, __LINE__, ap_index);
			}

		}
		security->u.radius.dasport = dasport; //radiusdasport
		snprintf(security->u.radius.daskey, sizeof(security->u.radius.daskey), daskey); //radiusdaskey.
		security->u.radius.dasip.family = wifi_ip_family_ipv4;
		if (inet_aton(_dasip, &security->u.radius.dasip.u.IPv4addr) == 0) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error %s:%d:%d", __func__, __LINE__, ap_index);
		}
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d:%d", __func__, __LINE__, ap_index);
	return RETURN_OK;

}
int wifi_getApWpsConfiguration(int apIndex, wifi_wps_t *wpsConfig)
{
	int len;
	ULONG pin;
	char enabled_methods[512], *method, *rest;
	int i;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d", __func__, __LINE__, apIndex);
	memset(wpsConfig, 0, sizeof(*wpsConfig));
	/* Get WPS enable */
	if(wifi_getApWpsEnable(apIndex, &wpsConfig->enable) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s wifi_getApWpsEnable failed , apIndex[%d] \n",__FUNCTION__,apIndex);
		return RETURN_ERR;
	}
	/* Get WPS device PIN */
	if(wifi_getApWpsDevicePIN(apIndex,&pin) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s wifi_getApWpsDevicePIN failed , apIndex[%d] \n",__FUNCTION__,apIndex);
		return RETURN_ERR;
	}
	snprintf(wpsConfig->pin, sizeof(wpsConfig->pin), "%lu",pin);
	/* Get enabled WPS config methods */
	if(wifi_getApWpsConfigMethodsEnabled(apIndex,enabled_methods) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s wifi_getApWpsConfigMethodsEnabled failed , apIndex[%d] \n",__FUNCTION__,apIndex);
		return RETURN_ERR;
	}
	method = strtok_r(enabled_methods, ",", &rest);
	while (method != NULL) {
		i = 0;
		while (TRUE) {
			if (wps_config_method_table[i].str_val == NULL) {
				wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: %d: unsupported method [%s]\n",
						__FUNCTION__, apIndex, method);
				break;
			}

			if (!strcmp(method, wps_config_method_table[i].str_val)) {
				wpsConfig->methods |= wps_config_method_table[i].enum_val;
				break;
			}
			++i;
		}
		method = strtok_r(NULL, ",", &rest);
	}

	wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK Exiting %s \n",__FUNCTION__);
	return RETURN_OK;
}

int wifi_getAvailableBSSColor(int radio_index, int maxNumberColors, UCHAR *colorList, int *numColorReturned)
{
        return RETURN_ERR;
}

int wifi_getBandSteeringBandUtilizationThreshold(int radioIndex, int *pBuThreshold)
{
        return RETURN_ERR;
}

int wifi_getBSSColor(int radio_index, UCHAR *color)
{
        return RETURN_ERR;
}

int wifi_getBssLoad(int apIndex, BOOL *enabled)
{
        return RETURN_ERR;
}

int wifi_getCountryIe(int apIndex, BOOL *enabled)
{
        return RETURN_ERR;
}

int wifi_getDownlinkMuType(int radio_index, wifi_dl_mu_type_t *mu_type)
{
        return RETURN_ERR;
}

int wifi_getGuardInterval(int radio_index, wifi_guard_interval_t *guard_interval)
{
        return RETURN_ERR;
}

int qca_str2uintArray(char *istr, char *delim, unsigned int *count,
        unsigned int *uarray, unsigned int maxCount)
{
	char *tmp_str, *tok, *rest;
	int i = 0;

	if ((istr == NULL) || (delim == NULL) || (count == NULL) || (uarray == NULL)) {
		printf("%s, Error Input param\n", __FUNCTION__);
		return RETURN_ERR;
	}
	tmp_str = strdup(istr);
	if (tmp_str == NULL) {
		printf("%s, Error strdup\n", __FUNCTION__);
		return RETURN_ERR;
	}
	tok = strtok_r(tmp_str, delim, &rest);
	while (tok && (i < maxCount)) {
		uarray[i] = atoi(tok);
                wifi_hal_dbg_print(WIFI_HAL_DBG,"\n %s: value stroed in array[%d]: %d\n", __func__, i, uarray[i]);
		i++;
		tok = strtok_r(NULL, delim, &rest);
	}
	free(tmp_str);
	*count = i;
	return RETURN_OK;
}

INT qca_getRadioCapabilities(int radioIndex, wifi_radio_capabilities_t *rcap)
{
	int ret, radIndx;
	char band[128],possiblechannels[128],buf[128],SecurityMode[50]={0};
	if (MAX_NUM_RADIOS == 3)
	    rcap->numSupportedFreqBand = 3;
	else
	    rcap->numSupportedFreqBand = 2;
	memset(band, 0, sizeof(band));
	char supportedstandards[128] = {0};
	bool acs_supported;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"\nInside %s:%d\n", __func__, __LINE__);
	radIndx = qca_getRadioIndexFromRDKIndex(radioIndex);
	ret=wifi_getRadioOperatingFrequencyBand(radioIndex,band);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get radio band for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}

	wifi_getRadioSupportedStandards(radioIndex,supportedstandards);

	if (!strcmp(band, "2.4GHz"))
	{
		//GetInterfaceName(rcap->ifaceName,"/nvram/hostapd0.conf");
		snprintf(rcap->ifaceName, sizeof(rcap->ifaceName),"wifi%d", radIndx);	
		rcap->band[radioIndex] = WIFI_FREQUENCY_2_4_BAND;
		rcap->mode[radioIndex] = WIFI_80211_VARIANT_B | WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_N | WIFI_80211_VARIANT_AX;
		rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_20MHZ | WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_160MHZ;
                if (strstr(supportedstandards, "be") != NULL)
                {
                    rcap->mode[radioIndex] = WIFI_80211_VARIANT_B | WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_N | WIFI_80211_VARIANT_AX | WIFI_80211_VARIANT_BE;
		    rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_20MHZ | WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_160MHZ | WIFI_CHANNELBANDWIDTH_320MHZ;
                }
		rcap->maxBitRate[radioIndex] = 144;
		rcap->supportedBitRate[radioIndex] |= (WIFI_BITRATE_1MBPS | WIFI_BITRATE_2MBPS |
				WIFI_BITRATE_5_5MBPS | WIFI_BITRATE_6MBPS | WIFI_BITRATE_9MBPS |
				WIFI_BITRATE_11MBPS | WIFI_BITRATE_12MBPS | WIFI_BITRATE_18MBPS |
				WIFI_BITRATE_24MBPS | WIFI_BITRATE_36MBPS | WIFI_BITRATE_48MBPS |
				WIFI_BITRATE_54MBPS);
	}
	else if (!strcmp(band, "5GHz"))
	{
		//GetInterfaceName(rcap->ifaceName,"/nvram/hostapd1.conf");
		snprintf(rcap->ifaceName, sizeof(rcap->ifaceName),"wifi%d", radIndx);
		rcap->band[radioIndex] = WIFI_FREQUENCY_5_BAND;
		rcap->mode[radioIndex] = WIFI_80211_VARIANT_AC | WIFI_80211_VARIANT_N | WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AX;
		rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_160MHZ | WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_20MHZ;
		rcap->maxBitRate[radioIndex] = 300;
                if (strstr(supportedstandards, "be") != NULL)
                {
                    rcap->mode[radioIndex] = WIFI_80211_VARIANT_AC | WIFI_80211_VARIANT_N | WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AX | WIFI_80211_VARIANT_BE;
                    rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_160MHZ | WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_20MHZ | WIFI_CHANNELBANDWIDTH_320MHZ;
                }

                rcap->supportedBitRate[radioIndex] |= (WIFI_BITRATE_1MBPS | WIFI_BITRATE_2MBPS |
                                WIFI_BITRATE_5_5MBPS | WIFI_BITRATE_6MBPS | WIFI_BITRATE_9MBPS |
                                WIFI_BITRATE_11MBPS | WIFI_BITRATE_12MBPS | WIFI_BITRATE_18MBPS |
                                WIFI_BITRATE_24MBPS | WIFI_BITRATE_36MBPS | WIFI_BITRATE_48MBPS |
                                WIFI_BITRATE_54MBPS);

	}
	else if (!strcmp(band, "6GHz"))
        {
		//GetInterfaceName(rcap->ifaceName,"/nvram/hostapd16.conf");
		snprintf(rcap->ifaceName, sizeof(rcap->ifaceName),"wifi%d", radIndx);
                rcap->band[radioIndex] = WIFI_FREQUENCY_6_BAND;
                rcap->mode[radioIndex] = WIFI_80211_VARIANT_AX;
                rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_160MHZ | WIFI_CHANNELBANDWIDTH_20MHZ ;
                if ( strstr(supportedstandards, "be") != NULL)
                {
                    rcap->mode[radioIndex] = WIFI_80211_VARIANT_AX | WIFI_80211_VARIANT_BE;
                    rcap->channelWidth[radioIndex] = WIFI_CHANNELBANDWIDTH_80MHZ | WIFI_CHANNELBANDWIDTH_40MHZ | WIFI_CHANNELBANDWIDTH_160MHZ | WIFI_CHANNELBANDWIDTH_20MHZ | WIFI_CHANNELBANDWIDTH_320MHZ;
                }
		rcap->maxBitRate[radioIndex] = 300;
		rcap->supportedBitRate[radioIndex] |= (WIFI_BITRATE_1MBPS | WIFI_BITRATE_2MBPS |
                                WIFI_BITRATE_5_5MBPS | WIFI_BITRATE_6MBPS | WIFI_BITRATE_9MBPS |
                                WIFI_BITRATE_11MBPS | WIFI_BITRATE_12MBPS | WIFI_BITRATE_18MBPS |
                                WIFI_BITRATE_24MBPS | WIFI_BITRATE_36MBPS | WIFI_BITRATE_48MBPS |
                                WIFI_BITRATE_54MBPS);
	}
	memset(possiblechannels,0,sizeof(possiblechannels));
	ret=wifi_getRadioPossibleChannels(radioIndex,possiblechannels);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get Possible Channels list for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}
	qca_str2uintArray(possiblechannels, ", ", &(rcap->channel_list[radioIndex].num_channels),
			rcap->channel_list[radioIndex].channels_list,
			MAX_CHANNELS);
	memset(buf,0,sizeof(buf));
	ret=wifi_getRadioTransmitPowerSupported(radioIndex,buf);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get TransmitPowerSupported list for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}
	qca_str2uintArray(buf, ", ", &(rcap->transmitPowerSupported_list[radioIndex].numberOfElements),
			rcap->transmitPowerSupported_list[radioIndex].transmitPowerSupported,
			MAXNUMBEROFTRANSMIPOWERSUPPORTED);
	ret=wifi_getRadioAutoChannelSupported(radioIndex,&acs_supported);
        if (ret != RETURN_OK)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get acs Supported value %d\n", __func__, index);
                return RETURN_ERR;
        }
        rcap->autoChannelSupported = acs_supported;
	rcap->DCSSupported = FALSE;
	rcap->zeroDFSSupported = FALSE;
	/* csi */
	rcap->csi.maxDevices = 0;
	rcap->csi.soudingFrameSupported = FALSE;
	ret=wifi_getApSecurityModeEnabled(radioIndex,&SecurityMode);
	if((strcmp(SecurityMode,"WPA-Personal") == 0))
		rcap->cipherSupported = 1;
	else if((strcmp(SecurityMode,"WPA2-Personal") == 0))
		rcap->cipherSupported = 2;
	else if((strcmp(SecurityMode,"WPA-WPA2-Personal") == 0))
		rcap->cipherSupported = 3;
	rcap->numcountrySupported = 1;
	rcap->maxNumberVAPs = MAX_NUM_VAP_PER_RADIO;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"\nRETURN_OK Exiting %s:%d\n", __func__, __LINE__);
	return RETURN_OK;
}

int wifi_getHalCapability(wifi_hal_capability_t *cap)
{
	int i,ret = 0;
	wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: Inside\n", __func__);
	memset(cap, 0, sizeof(wifi_hal_capability_t));
	/* version */
	cap->version.major = WIFI_HAL_MAJOR_VERSION;
	cap->version.minor = WIFI_HAL_MINOR_VERSION;
	wifi_getRadioNumberOfEntries(&cap->wifi_prop.numRadios);
	/* get RadioCapabilities */
	for (i = 0; i < cap->wifi_prop.numRadios; i++) {
		wifi_hal_dbg_print(WIFI_HAL_INFO,"\n[%s]: Calling radio capabilities for Radio : %d\n", __func__, i);
		ret = qca_getRadioCapabilities(i, &(cap->wifi_prop.radiocap[i]));
		if (ret < 0) {
			wifi_hal_dbg_print(WIFI_HAL_INFO,"%s: qca_getRadioCapabilities idx = %d\n", __FUNCTION__, i);
			return RETURN_ERR;
		}
	}
	cap->BandSteeringSupported = FALSE; /*not supported now*/
	wifi_hal_dbg_print(WIFI_HAL_INFO,"\nRETURN_OK Exiting %s\n", __FUNCTION__);
	return RETURN_OK;
}

int wifi_getLayer2TrafficInspectionFiltering(int apIndex, BOOL *enabled)
{
        return RETURN_ERR;
}

int wifi_getLibhostapd(BOOL *output_bool)
{
        return RETURN_ERR;
}

int wifi_getMuEdca(int radio_index, wifi_access_category_t ac, wifi_edca_t *edca)
{
        return RETURN_ERR;
}

int wifi_getP2PCrossConnect(int apIndex, BOOL *disabled)
{
        return RETURN_ERR;
}

int wifi_getProxyArp(int apIndex, BOOL *enable)
{
        return RETURN_ERR;
}

int operatingStdStrToEnum(char *pOperatingStdStr, wifi_ieee80211Variant_t *p80211VarEnum)
{
    unsigned int seqCounter = 0;
    bool isOperatingStdInvalid = TRUE;
    char *token;
    char tmpInputString[128] = {0};
    char *saveptr = pOperatingStdStr;


    if ((pOperatingStdStr == NULL) || (p80211VarEnum == NULL))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d Invalid Argument\n",__func__, __LINE__);
        return RETURN_OK;
    }

    *p80211VarEnum = 0;
    snprintf(tmpInputString, sizeof(tmpInputString), "%s", pOperatingStdStr);

    token = strtok_r(tmpInputString, ",", &saveptr);
    while (token != NULL)
    {
        isOperatingStdInvalid = TRUE;
        for (seqCounter = 0; seqCounter < ARRAY_SZ(operatingStdMap); seqCounter++)
        {

            if (strcmp(token, operatingStdMap[seqCounter].operatingStdName) == 0)
            {
                *p80211VarEnum |= operatingStdMap[seqCounter].halWifiStd;
                wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: pOperatingStdStr : %s OperatingStandardenum : %d\n", __func__, pOperatingStdStr, *p80211VarEnum);
                isOperatingStdInvalid = FALSE;
            }
        }

        if (isOperatingStdInvalid == TRUE)
        {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: Invalid pOperatingStdStr : %s OperatingStandardenum : %d\n", __func__, pOperatingStdStr, *p80211VarEnum);
            return RETURN_ERR;
        }

        token = strtok_r(NULL, ",", &saveptr);
    }
    return RETURN_OK;
}

int wifi_getRadioOperatingParameters(wifi_radio_index_t index, wifi_radio_operationParam_t *operationParam)
{
	char band[128];
	ULONG lval;
	BOOL enabled;
	ULONG RefreshPeriod;
	unsigned int  basicDataTransmitRates,operationalDataTransmitRates;
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_CONF_SIZE] = {0};
        char def_variant[MAX_BUF_SIZE] = {0};
        wifi_ieee80211Variant_t  tmpHalWifiStd = 0;
	int i = 0, ret = 0, len = 0, mode = 0, apIndex = 0, radioIndex = -1;

	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
	g_testget++;
	memset(operationParam, 0, sizeof(wifi_radio_operationParam_t));

	ret = wifi_getRadioEnable(index, &enabled);
	if (ret != RETURN_OK)
	{
		 wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get enabled state for radio index %d\n", __func__,
				index);
		return RETURN_ERR;
	}
	operationParam->enable = enabled;

	memset(band, 0, sizeof(band));
	ret = wifi_getRadioOperatingFrequencyBand(index, band);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot get radio band for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}

	radioIndex = qca_getRadioIndexFromRDKIndex(index);
	apIndex = qca_getDefaultApIndex(radioIndex);

	if(!isValidAPIndex(apIndex)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
		//return RETURN_ERR;
	}

    memset(def_variant, 0 , sizeof(def_variant));

    snprintf(cmd, sizeof(cmd), "syscfg get dml-%s%d-variant", RADIO_PREFIX, radioIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));

    if ((ret != 0) && (strlen(buf) == 0))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"syscfg get for operating variant failed %s:%d\n",__func__, __LINE__);
    }

    len = strlen(buf);
    buf[len-1]= '\0';
    strlcpy(def_variant, buf, sizeof(buf));

    if (operatingStdStrToEnum(def_variant, &tmpHalWifiStd) != RETURN_OK)
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Variant not found for %s enum: %d ", def_variant, tmpHalWifiStd);
    }

    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));

	snprintf(cmd, sizeof(cmd),"syscfg get nl80211-phyMode-%s%d-mode",AP_PREFIX,apIndex);
	ret = _syscmd(cmd, buf, sizeof(buf));

	if ((ret != 0) && (strlen(buf) == 0))
        {
             wifi_hal_dbg_print(WIFI_HAL_ERR,"syscfg get for radio mode  failed %s:%d\n",__func__, __LINE__);
             if (!strcmp(band, "2.4GHz"))
             {
                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                     operationParam->variant = WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_AX ;
             }
             else if (!strcmp(band, "5GHz"))
             {
                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                     operationParam->variant = WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AX;
             }
             else if (!strcmp(band, "6GHz"))
             {
                     operationParam->band = WIFI_FREQUENCY_6_BAND;
                     operationParam->variant = WIFI_80211_VARIANT_AX;
             }
             else
             {
                      wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot decode band for radio index %d ('%s')\n", __func__, index,band);
                      return RETURN_ERR;
             }

	}
    else {
        if(tmpHalWifiStd != 0){
            buf[strcspn(buf, "\n")] = '\0';
            for (i = 0; i < QCA_HAL_IEEE80211_PHYMODE_INVALID; i++) {
                if (strncmp(phymode_strings[i], buf,
                            strlen(buf) + 1) == 0) {
                    mode = i;
                    break;
                }
            }
            switch(mode) {

                case QCA_HAL_IEEE80211_PHYMODE_11A:
                    operationParam->band = WIFI_FREQUENCY_5_BAND;
                    operationParam->variant = tmpHalWifiStd;
                    break;
                case QCA_HAL_IEEE80211_PHYMODE_11G:
                    operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                    operationParam->variant = tmpHalWifiStd;
                    break;
                case QCA_HAL_IEEE80211_PHYMODE_11B:
                    operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                    operationParam->variant = tmpHalWifiStd;
                    break;
                case QCA_HAL_IEEE80211_PHYMODE_11NA_HT20:
                case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40:
                    if (!strcmp(band, "5GHz")) {
                        operationParam->band = WIFI_FREQUENCY_5_BAND;
                        operationParam->variant = tmpHalWifiStd;
                        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-puren",AP_PREFIX, apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if (ret == 0)
                        {
                            if (!strcmp(buf, "1"))
                                operationParam->variant = WIFI_80211_VARIANT_N;
                        }
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11NG_HT20:
                case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40:

                    if (!strcmp(band, "2.4GHz")) {
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                        operationParam->variant = tmpHalWifiStd;
                        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-puren",AP_PREFIX, apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if (ret == 0)
                        {
                            if (!strcmp(buf, "1"))
                                operationParam->variant = WIFI_80211_VARIANT_N;
                        }
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT160:
                case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80:
                    if (!strcmp(band, "5GHz")) {
                        operationParam->band = WIFI_FREQUENCY_5_BAND;
                        operationParam->variant = tmpHalWifiStd;
                        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ac",AP_PREFIX, apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if (ret == 0)
                        {
                            if (!strcmp(buf, "1"))
                                operationParam->variant = WIFI_80211_VARIANT_AC;
                        }
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE160:
                case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80:
                    if (!strcmp(band, "5GHz")) {
                        operationParam->band = WIFI_FREQUENCY_5_BAND;
                        operationParam->variant = tmpHalWifiStd;
                        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ax",AP_PREFIX, apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if (ret == 0)
                        {
                            if (!strcmp(band, "1"))
                                operationParam->variant = WIFI_80211_VARIANT_AX;
                        }
                    }
                    if (!strcmp(band, "6GHz")) {
                        operationParam->band = WIFI_FREQUENCY_6_BAND;
                        operationParam->variant = tmpHalWifiStd;
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE20:
                case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40:
                case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40MINUS:
                    if (!strcmp(band, "2.4GHz")) {
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                        operationParam->variant = tmpHalWifiStd;
                        snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ax",AP_PREFIX, apIndex);
                        ret = _syscmd(cmd, buf, sizeof(buf));
                        if (ret == 0)
                        {
                            if (!strcmp(band, "1"))
                                operationParam->variant = WIFI_80211_VARIANT_AX;
                        }
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT20:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT80:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT160:
                case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320:
                    if (!strcmp(band, "5GHz")) {
                        operationParam->band = WIFI_FREQUENCY_5_BAND;
                        operationParam->variant = tmpHalWifiStd;
                    }
                    if (!strcmp(band, "6GHz")) {
                        operationParam->band = WIFI_FREQUENCY_6_BAND;
                        operationParam->variant = tmpHalWifiStd;
                    }
                    break;

                case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20:
                case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40PLUS:
                case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40MINUS:
                case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40:

                    if (!strcmp(band, "2.4GHz")) {
                        operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                        operationParam->variant = tmpHalWifiStd;
                    }
                    break;
            }
        }

        else {
             buf[strcspn(buf, "\n")] = '\0';
             for (i = 0; i < QCA_HAL_IEEE80211_PHYMODE_INVALID; i++) {
                 if (strncmp(phymode_strings[i], buf,
                             strlen(buf) + 1) == 0) {
                     mode = i;
                     break;
                 }
             }
             switch(mode) {

                     case QCA_HAL_IEEE80211_PHYMODE_11A:
                                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_A;
                            break;
                     case QCA_HAL_IEEE80211_PHYMODE_11G:
                                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_G;
                            break;
                     case QCA_HAL_IEEE80211_PHYMODE_11B:
                                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_B;
                            break;
                     case QCA_HAL_IEEE80211_PHYMODE_11NA_HT20:
                     case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11NA_HT40:
                            if (!strcmp(band, "5GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_N;
                                     snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-puren",AP_PREFIX, apIndex);
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     if (ret == 0)
	                 			     {
					                      if (!strcmp(buf, "1"))
                           	                   operationParam->variant = WIFI_80211_VARIANT_N;
				                     }
			                }
			                break;

                     case QCA_HAL_IEEE80211_PHYMODE_11NG_HT20:
                     case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11NG_HT40:

                              if (!strcmp(band, "2.4GHz")) {
                              ret = _syscmd(cmd, buf, sizeof(buf));
                                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_N;
                                     snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-puren",AP_PREFIX, apIndex);
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     if (ret == 0)
                                     {
                                          if (!strcmp(buf, "1"))
                                                  operationParam->variant = WIFI_80211_VARIANT_N;
                                     }
                             }
                             break;

                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT20:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT40:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT160:
                     case QCA_HAL_IEEE80211_PHYMODE_11AC_VHT80_80:

                             if (!strcmp(band, "5GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AC;
                                     snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ac",AP_PREFIX, apIndex);
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     if (ret == 0)
                                     {
                                          if (!strcmp(buf, "1"))
                                                      operationParam->variant = WIFI_80211_VARIANT_AC;
                                     }
                             }
                             break;

                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE20:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE40:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE160:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXA_HE80_80:
                              if (!strcmp(band, "5GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AX;
                                     snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ax",AP_PREFIX, apIndex);
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     if (ret == 0)
                                     {
                                          if (!strcmp(band, "1"))
                                                      operationParam->variant = WIFI_80211_VARIANT_AX;
                                     }
                              }
                              if (!strcmp(band, "6GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_6_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_AX;
                              }
			                  break;

                     case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE20:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40:
                     case QCA_HAL_IEEE80211_PHYMODE_11AXG_HE40MINUS:
                             if (!strcmp(band, "2.4GHz")) {
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_AX;
                                     snprintf(cmd, sizeof(cmd), "syscfg get nl80211-vap-%s%d-pure11ax",AP_PREFIX, apIndex);
                                     ret = _syscmd(cmd, buf, sizeof(buf));
                                     if (ret == 0)
                                     {
                                          if (!strcmp(band, "1"))
                                                      operationParam->variant = WIFI_80211_VARIANT_AX;
                                     }
                             }
                             break;

                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT20:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT40:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT80:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT160:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEA_EHT320:
                             if (!strcmp(band, "5GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_5_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_BE;
                             }
                             if (!strcmp(band, "6GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_6_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_BE;
                             }
                             break;

                     case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT20:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40PLUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40MINUS:
                     case QCA_HAL_IEEE80211_PHYMODE_11BEG_EHT40:

                              if (!strcmp(band, "2.4GHz")) {
                                     operationParam->band = WIFI_FREQUENCY_2_4_BAND;
                                     operationParam->variant = WIFI_80211_VARIANT_BE;
                             }
                             break;
                     }
             }
        }

#if 0
	if (!strcmp(band, "2.4GHz"))
	{
		operationParam->band = WIFI_FREQUENCY_2_4_BAND;
		operationParam->variant = WIFI_80211_VARIANT_G | WIFI_80211_VARIANT_AX ;
	}
	else if (!strcmp(band, "5GHz"))
	{
		operationParam->band = WIFI_FREQUENCY_5_BAND;
		operationParam->variant = WIFI_80211_VARIANT_A | WIFI_80211_VARIANT_AX;
	}
	else if (!strcmp(band, "6GHz"))
	{
		operationParam->band = WIFI_FREQUENCY_6_BAND;
		operationParam->variant = WIFI_80211_VARIANT_AX;
	}
	else
	{
		 wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: cannot decode band for radio index %d ('%s')\n", __func__, index,
				band);
		 return RETURN_ERR;
	}
#endif
	memset(buf, 0, sizeof(buf));
	ret = wifi_getRadioOperatingChannelBandwidth(index, buf);
	if (!strcmp(buf, "20MHz")) operationParam->channelWidth = WIFI_CHANNELBANDWIDTH_20MHZ;
	else if (!strcmp(buf, "40MHz")) operationParam->channelWidth = WIFI_CHANNELBANDWIDTH_40MHZ;
	else if (!strcmp(buf, "80MHz")) operationParam->channelWidth = WIFI_CHANNELBANDWIDTH_80MHZ;
	else if (!strcmp(buf, "160MHz")) operationParam->channelWidth = WIFI_CHANNELBANDWIDTH_160MHZ;
	else if (!strcmp(buf, "320MHz")) operationParam->channelWidth = WIFI_CHANNELBANDWIDTH_320MHZ;
	else
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Unknown HT mode: %s\n", buf);
		return RETURN_ERR;
	}
	/* Channel */
	ret = wifi_getRadioChannel(index, &lval);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: Failed to get channel number for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:channel for radio index %d: %d\n", __func__, index, lval);
	operationParam->channel = lval;
	wifi_getRadioAutoChannelEnable(index,&enabled);
	wifi_getRadioAutoChannelRefreshPeriod(index,&RefreshPeriod);
	global_init = 1;
	wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:channelEnable for radio index %d: %d\n", __func__, index, enabled);
	operationParam->autoChannelRefreshPeriodEnable = RefreshPeriod;
	operationParam->autoChannelEnabled = enabled;
	operationParam->csa_beacon_count = 15; // XXX: hardcoded for now

	/* countryCode */

	i = 0;
	char tmpCountryStr[4] = {0};

	wifi_getRadioCountryCode(index, tmpCountryStr);

	for (i = 0; i < sizeof(wifiCountryMap)/sizeof(wifiCountryMap[0]); i++)
	{
	    if(wifiCountryMap[i].countryStr != NULL && strncmp(wifiCountryMap[i].countryStr, tmpCountryStr, strlen(wifiCountryMap[i].countryStr)) == 0)
	    {
		break;
	    }
	}

	operationParam->countryCode = wifiCountryMap[i].countryCode;
	operationParam->numSecondaryChannels =  0;
	operationParam->DCSEnabled = FALSE;
	operationParam->dtimPeriod = 1;
	operationParam->beaconInterval = 100;
	operationParam->operatingClass = 0;
	/* UINT basicDataTransmitRates */
	memset(buf, 0, sizeof(buf));
	ret = wifi_getRadioBasicDataTransmitRates(index,buf);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: Failed to get basicData TansmitRates for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}
	qca_map_str2enum_fromTable(buf, &basicDataTransmitRates, ",", wifi_bitrate_infoTable);
	operationParam->basicDataTransmitRates = basicDataTransmitRates;
	/* UINT operationalDataTransmitRates */
	memset(buf, 0, sizeof(buf));
	ret = wifi_getRadioOperationalDataTransmitRates(index,buf);
	if (ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s: Failed to get OperationalData TansmitRates for radio index %d\n", __func__, index);
		return RETURN_ERR;
	}
	qca_map_str2enum_fromTable(buf, &operationalDataTransmitRates, ",", wifi_bitrate_infoTable);
	operationParam->operationalDataTransmitRates = operationalDataTransmitRates;
	operationParam->fragmentationThreshold = 2346;
	operationParam->rtsThreshold = 2347;
	wifi_getRadioTransmitPower(index,&lval);
	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d Transmit power: %d\n",__func__, __LINE__, lval);
	operationParam->transmitPower=lval;
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

int wifi_getRadioVapInfoMap(wifi_radio_index_t index, wifi_vap_info_map_t *map)
{
	int i,j;
	BOOL enabled = FALSE;
	char buf[256];
	int ret;
	unsigned int vap_index;
	INT mode;
	char security_mode[128] = {'\0'}, encryption[128] = {'\0'},mfpstr[128] = {'\0'};
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d\n",__func__, __LINE__);
	map->num_vaps = MAX_NUM_VAP_PER_RADIO;
	for(i = 0; i < map->num_vaps; i++)
	{
		map->vap_array[i].radio_index = index;
		if(index == RDK_2G_RADIO)//2.4GHz	//0, 2, 4, 6, 8, 10, 12, 14, 16
		{
			vap_index = RADIO_VAPS_2G[i];
		}
		else if(index == RDK_5G_RADIO) //5GHz //1, 3,5 ,7, 9, 11, 13, 15, 17
		{
			vap_index = RADIO_VAPS_5G[i];
		}
		else if(index == RDK_6G_RADIO) //6GHz //16, 17, 18, 19, 20, 21, 22, 23
		{
			vap_index = RADIO_VAPS_6G[i];
		}
		else
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s : Wrong radio index (%d)\n",__func__, index);
			return RETURN_ERR;
		}
		strlcpy(map->vap_array[i].bridge_name, "brlan0", sizeof(map->vap_array[i].bridge_name));
		map->vap_array[i].vap_index= vap_index;
		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf), "%s%d", AP_PREFIX, vap_index);
		strlcpy(map->vap_array[i].vap_name, buf, sizeof(map->vap_array[i].vap_name));
		//getting SSID Name
		memset(buf, 0, sizeof(buf));
		ret=wifi_getSSIDName(vap_index, buf);
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG," %s unable to get SSID Name %dand %d:%s\n",__func__, (int)index,vap_index,buf);
			map->vap_array[i].u.bss_info.ssid[0] = '\0';
			//return RETURN_ERR;
		}
		strlcpy(map->vap_array[i].u.bss_info.ssid, buf, sizeof(map->vap_array[i].u.bss_info.ssid));
		 wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d ssid: %s\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.ssid);
		ret = wifi_getSSIDEnable(vap_index, &enabled); //##
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s failed to get SSIDEnable for index %d\n",__func__, i);
			map->vap_array[i].u.bss_info.enabled= FALSE;
			//return RETURN_ERR;
		}
		map->vap_array[i].u.bss_info.enabled= enabled;
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s SSID Enable status %d: %d: %d\n",__FUNCTION__,vap_index,enabled,map->vap_array[i].u.bss_info.enabled);
		ret=wifi_getApSsidAdvertisementEnable(vap_index, &enabled);	//##
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get showSSID status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
			map->vap_array[i].u.bss_info.showSsid= TRUE;
			//return RETURN_ERR;
		}
		map->vap_array[i].u.bss_info.showSsid= enabled;
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d showssid: %d\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.showSsid);
		ret=wifi_getApIsolationEnable(vap_index,&enabled);
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get ApIsolation %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
			map->vap_array[i].u.bss_info.isolation= FALSE;
			//return RETURN_ERR;
		}
		map->vap_array[i].u.bss_info.isolation= enabled;
		map->vap_array[i].u.bss_info.mgmtPowerControl= 0;//not supported
		ret=wifi_getApMaxAssociatedDevices(vap_index,&map->vap_array[i].u.bss_info.bssMaxSta);
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get MaxAssDev %dand %d:%d\n",__func__, (int)index,vap_index,ret);
			map->vap_array[i].u.bss_info.bssMaxSta= 75;
			//return RETURN_ERR;
		}
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d maxNumSta: %d\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.bssMaxSta);
		ret=wifi_getBSSTransitionActivation(vap_index, &enabled);
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get BSSTransistion status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
			map->vap_array[i].u.bss_info.bssTransitionActivated= FALSE;
			//return RETURN_ERR;
		}
		map->vap_array[i].u.bss_info.bssTransitionActivated= enabled;
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d bssTransitionActivated: %d\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.bssTransitionActivated);
		ret=wifi_getNeighborReportActivation(vap_index, &enabled);
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s unable to get neighborreport Activation status %dand %d:%d\n",__func__, (int)index,vap_index,enabled);
			map->vap_array[i].u.bss_info.nbrReportActivated= FALSE;
			//return RETURN_ERR;
		}
		map->vap_array[i].u.bss_info.nbrReportActivated= enabled;
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d nbrReportActivated: %d\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.nbrReportActivated);
		ret = wifi_getApSecurity(vap_index, &map->vap_array[i].u.bss_info.security);
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApSecurity failed, apIndex=[%d]\n",
					__FUNCTION__, vap_index);
			//return RETURN_ERR;
		}
		ret=wifi_getApSecurityKeyPassphrase(vap_index,map->vap_array[i].u.bss_info.security.u.key.key);
		if(ret == RETURN_OK)
		{
			map->vap_array[i].u.bss_info.security.u.key.type= wifi_security_key_type_pass;
		}
		else
		{
			if(wifi_getApSecurityPreSharedKey(vap_index,map->vap_array[i].u.bss_info.security.u.key.key) == RETURN_OK)
				map->vap_array[i].u.bss_info.security.u.key.type= wifi_security_key_type_psk;
		}
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s ath%d security.key: %d\n",__FUNCTION__,vap_index, map->vap_array[i].u.bss_info.security.u.key.key);
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s: security.key.type: %d, ath%d\n",  __FUNCTION__,map->vap_array[i].u.bss_info.security.u.key.type, vap_index);
		ret=wifi_getApMacAddressControlMode(vap_index, &mode);
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApMacAddressControlMode failed, apIndex=[%d]\n",
					__FUNCTION__, vap_index);
			map->vap_array[i].u.bss_info.mac_filter_enable= FALSE;
			//return RETURN_ERR;
		}

		if(mode == 0) {
			map->vap_array[i].u.bss_info.mac_filter_enable= FALSE;
			map->vap_array[i].u.bss_info.mac_filter_mode= wifi_mac_filter_mode_white_list;
		}
		else
			map->vap_array[i].u.bss_info.mac_filter_enable= TRUE;
		if(mode == 1)
			map->vap_array[i].u.bss_info.mac_filter_mode= wifi_mac_filter_mode_white_list;
		else if(mode == 2)
			map->vap_array[i].u.bss_info.mac_filter_mode= wifi_mac_filter_mode_black_list;
		ret = wifi_getApWpsConfiguration(vap_index, &(map->vap_array[i].u.bss_info.wps));
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApWpsConfiguration failed, vapIndex=[%d]\n",
					__FUNCTION__, vap_index);
			//return RETURN_ERR;
		}
		ret=wifi_getApWmmEnable(vap_index, &(map->vap_array[i].u.bss_info.wmm_enabled));
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getApWmmEnable failed, vapIndex=[%d]\n",
					__FUNCTION__, vap_index);
			//return RETURN_ERR;
		}
		memset(buf, 0, sizeof(buf));
		ret=wifi_getBaseBSSID(vap_index, buf);
		if(ret != RETURN_OK) {
			wifi_hal_dbg_print(WIFI_HAL_DBG,"%s: wifi_getBaseBSSID failed, vapIndex=[%d]\n",
					__FUNCTION__, vap_index);
			//return RETURN_ERR;
		}
		wifi_hal_dbg_print(WIFI_HAL_INFO,"%s BSSID buf: %s\n", __FUNCTION__, buf);
		sscanf(buf, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
				&map->vap_array[i].u.bss_info.bssid[0],
				&map->vap_array[i].u.bss_info.bssid[1],
				&map->vap_array[i].u.bss_info.bssid[2],
				&map->vap_array[i].u.bss_info.bssid[3],
				&map->vap_array[i].u.bss_info.bssid[4],
				&map->vap_array[i].u.bss_info.bssid[5]);
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK Exiting %s\n", __FUNCTION__);
	return RETURN_OK;
}

int wifi_getScanResults(wifi_radio_index_t index, wifi_channel_t *channel, wifi_bss_info_t **bss, unsigned int *num_bss)
{
        return RETURN_ERR;
}

int wifi_getStationCapability(int ap_index, wifi_sta_capability_t *cap)
{
        return RETURN_ERR;
}

int wifi_getStationStats(int ap_index, wifi_station_stats_t *sta)
{
        return RETURN_ERR;
}

int wifi_getTWTsessions(int ap_index, unsigned int maxNumberSessions, wifi_twt_sessions_t *twtSessions, unsigned int *numSessionReturned)
{
        return RETURN_ERR;
}

int wifi_getUplinkMuType(int radio_index, wifi_ul_mu_type_t *mu_type)
{
        return RETURN_ERR;
}

int wifi_getZeroDFSState(unsigned int radioIndex, BOOL *enable, BOOL *precac)
{
        return RETURN_ERR;
}

int wifi_mgmt_frame_callbacks_register(wifi_receivedMgmtFrame_callback mgmtRxCallback)
{
        return RETURN_ERR;
}

int wifi_pushApHotspotElement(int apIndex, BOOL enabled)
{
        return RETURN_ERR;
}

int wifi_pushApRoamingConsortiumElement(int apIndex, wifi_roamingConsortiumElement_t *infoElement)
{
        return RETURN_ERR;
}

void wifi_scanResults_callback_register(wifi_scanResults_callback callback_proc)
{
	qca_nl_drv_ctx.qca_driver_events.scanResults_cb = callback_proc;
}

int wifi_sendDataFrame(int apIndex, mac_address_t sta, UCHAR *data, unsigned int len, BOOL insert_llc, unsigned int eth_proto, wifi_data_priority_t prio)
{
        return RETURN_ERR;
}

/*
In WPA3-Personal_transition : Apply setting to be used for keypassphrase and sae passphrase sepertely for each vap since single
union key is used to store last updated key value.
*/

INT wifi_updateApSecurity(INT apIndex, wifi_vap_security_t *security)
{
	int i;
	char *mfpStr;
	char cmd[MAX_BUF_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	int ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d:%d\n", __func__, __LINE__, apIndex);

	for (i = 0; mfp_table[i].str_val != NULL; ++i) {
		if (mfp_table[i].enum_val == security->mfp)
			break;
	}

	if (mfp_table[i].str_val == NULL) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Wrong MFP failed\n",__func__, __LINE__);
	}
	mfpStr = (char *)mfp_table[i].str_val;
	if(wifi_setApSecurityMFPConfig(apIndex,mfpStr) != RETURN_OK)
	{
		return RETURN_ERR;
	}
	/* set security mode */
	for (i = 0; security_mode_table[i].str_val != NULL; ++i) {
		if (security_mode_table[i].enum_val == security->mode)
			break;
	}

	if(wifi_setApSecurityModeEnabled(apIndex,(char *)security_mode_table[i].str_val) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d Mode Enabled failed\n",__func__, __LINE__);
		return RETURN_ERR;
	}

	if(security->u.key.key != NULL)
	{
		if(security->mode == wifi_security_mode_wpa3_personal)
		{
			snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
			ret = qca_FileParamRead(conf_file, "wpa_passphrase", buf, sizeof(buf));
		}
		else
		{
			snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,
					apIndex);
			ret = qca_FileParamRead(conf_file, "sae_password", buf, sizeof(buf));
		}
		if(ret != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d reading of wpa passphrase and saepassword from hostapd failed\n",__func__, __LINE__);
			return RETURN_ERR;
		}
		if(!strcmp(security->u.key.key, buf))
		{
			ret = wifi_getApSecurityKeyPassphrase(apIndex,security->u.key.key);
		}
	}
	else if (security->u.key.key == NULL)
	{
		ret = wifi_getApSecurityKeyPassphrase(apIndex,security->u.key.key);
	}
	if(ret != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Key passphrase failed\n",__func__, __LINE__);
		return RETURN_ERR;
	}
	/* set wpa encryption */
	if (security->mode != wifi_security_mode_none) {
		for (i = 0; encryption_table[i].str_val != NULL; ++i) {
			if (encryption_table[i].enum_val == security->encr)
				break;
		}
		if(security->mode == wifi_security_mode_wpa3_transition)
		{
			if(wifi_setApWpaEncryptionMode(apIndex,"WPA3TKIPCCMP") != RETURN_OK) {
				return RETURN_ERR;
			}
			if (security->u.key.type == wifi_security_key_type_psk) {
				snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
				ret = qca_FileParamRead(conf_file, "sae_password", buf, sizeof(buf));
				if(ret != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d reading of saepassword from hostapd failed\n",__func__, __LINE__);
					return RETURN_ERR;
				}
				if(!strcmp(security->u.key.key, buf))
				{
					ret = wifi_getApSecurityKeyPassphrase(apIndex,security->u.key.key);
					if(ret != RETURN_OK)
					{
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Key passphrase failed\n",__func__, __LINE__);
						return RETURN_ERR;
					}
				}
				if(wifi_setApSecurityPreSharedKey(apIndex,security->u.key.key) != RETURN_OK) {
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecurityPreSharedKey failed \n", __func__, __LINE__);
				}
			}
			else {
				snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
				ret = qca_FileParamRead(conf_file, "wpa_passphrase", buf, sizeof(buf));
				if(ret != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d reading of wpa passphrase from hostapd failed\n",__func__, __LINE__);
					return RETURN_ERR;
				}
				if(!strcmp(security->u.key.key, buf))
				{
					ret = wifi_getApSecurityKeyPassphrase(apIndex,security->u.key.key);
					if(ret != RETURN_OK)
					{
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d get Key passphrase failed\n",__func__, __LINE__);
						return RETURN_ERR;
					}
				}
				if(wifi_setApSecurityKeyPassphrase(apIndex,security->u.key.key) != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecurityKeyPassphrase failed \n", __func__, __LINE__);
				}
			}
			security->u.key.type = wifi_security_key_type_psk_sae;
		}
		else {
			if(wifi_setApWpaEncryptionMode(apIndex,(char *)encryption_table[i].str_val) != RETURN_OK)
			{
				wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApWpaEncryptionMode failed\n", __func__, __LINE__);
				return RETURN_ERR;
			}
		}
		/* set wpa psk or passphrase */
		if (security->mode == wifi_security_mode_wpa_personal
				|| security->mode == wifi_security_mode_wpa2_personal
				|| security->mode == wifi_security_mode_wpa3_personal
				|| security->mode == wifi_security_mode_wpa_wpa2_personal) {
			if(security->u.key.type == wifi_security_key_type_pass)
			{
				return RETURN_OK;
			}

			if (security->u.key.type == wifi_security_key_type_psk) {
				if(wifi_setApSecurityPreSharedKey(apIndex,security->u.key.key) != RETURN_OK) {
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecurityPreSharedKey failed \n", __func__, __LINE__);
					return RETURN_ERR;
				}
			}
			else
			{
				if(wifi_setApSecurityKeyPassphrase(apIndex,security->u.key.key) != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecurityKeyPassphrase failed \n", __func__, __LINE__);
					return RETURN_ERR;
				}
			}

		}
		if (security->mode == wifi_security_mode_wpa_enterprise
				|| security->mode == wifi_security_mode_wpa2_enterprise
				|| security->mode == wifi_security_mode_wpa_wpa2_enterprise) {
			if(security->u.radius.ip != NULL && security->u.radius.port != NULL && security->u.radius.key != NULL) 
			{
				if(wifi_setApSecurityRadiusServer(apIndex,security->u.radius.ip, security->u.radius.port, security->u.radius.key) != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecurityRadiusServer failed \n", __func__, __LINE__);
				}
			} 
			else 
			{
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d Null Values are not allowed for RadiusServer IP, Port and Key\n", __func__, __LINE__);
				return RETURN_OK;
			}
			if(security->u.radius.s_ip != NULL && security->u.radius.s_port != NULL && security->u.radius.s_key != NULL) 
			{
				if(wifi_setApSecuritySecondaryRadiusServer(apIndex,security->u.radius.s_ip, security->u.radius.s_port, security->u.radius.s_key) != RETURN_OK)
				{
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApSecuritySecondaryRadiusServer failed \n", __func__, __LINE__);
				} 
			} 
			else 
			{
				wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d Null Values are not allowed for RadiusServer IP, Port and Key\n", __func__, __LINE__);
				return RETURN_OK;
			}
		}
	}
#if 0
	if(wifi_setApDASRadiusServer(apIndex,security->u.radius.s_ip, security->u.radius.s_port, security->u.radius.s_key)) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d wifi_setApDASRadiusServer failed \n", __func__, __LINE__);
		//return RETURN_ERR;
	}
	wifi_setApDASRadiusServer
#endif
		security->u.key.key == NULL;
	wifi_hal_dbg_print(WIFI_HAL_INFO,"%s:%d  Exiting Successfully \n",__func__,__LINE__);
	return RETURN_OK;
}

int wifi_setApSecurity(int ap_index, wifi_vap_security_t *security)
{
	if (wifi_updateApSecurity(ap_index, security)){
		return RETURN_ERR;
	}
	return RETURN_OK;
}

INT wifi_setApWpsConfiguration(INT ap_index, wifi_wps_t *wpsConfig)
{
       char *endptr;
       ULONG pin;
       if(wifi_setApWpsEnable(ap_index,wpsConfig->enable) != RETURN_OK)
       {
	       wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  Error in setWpsEnble \n",__func__,__LINE__);
               return RETURN_ERR;
       }
       /* Set WPS device PIN */
       if (wpsConfig->pin[0] != '\0') {
               pin = strtol(wpsConfig->pin,&endptr,10);
               if(wifi_setApWpsDevicePIN(ap_index,pin) != RETURN_OK)
               {
                       return RETURN_ERR;
               }
       }
       /* Set enabled WPS config methods */
       if (wpsConfig->methods) {
               char enabled_methods[512] = {'\0'}; //buffer is big enough to hold all methods
               int i, size, len;

               len = sizeof(enabled_methods);
               for (i = 0;  wps_config_method_table[i].str_val != NULL; ++i) {
                       if (wpsConfig->methods & wps_config_method_table[i].enum_val) {
                               if (enabled_methods[0] == '\0')
                                       size = snprintf(enabled_methods, len, "%s",
                                                       wps_config_method_table[i].str_val);
                               else
                                       size += snprintf(enabled_methods + size, len - size,
                                                       ",%s", wps_config_method_table[i].str_val);
                       }
               }
               if (wifi_setApWpsConfigMethodsEnabled(ap_index,enabled_methods) != RETURN_OK) {
                       return RETURN_ERR;
               }
       }
       return RETURN_OK;
}

int wifi_setBroadcastTWTSchedule(int ap_index, wifi_twt_params_t twtParams, BOOL create, int *sessionID)
{
        return RETURN_ERR;
}

int wifi_setBSSColor(int radio_index, UCHAR color)
{
        return RETURN_ERR;
}

int wifi_setBssLoad(int apIndex, BOOL enabled)
{
        return RETURN_ERR;
}

int wifi_setCountryIe(int apIndex, BOOL enabled)
{
        return RETURN_ERR;
}

int wifi_setDownlinkDataAckType(int radio_index, wifi_dl_data_ack_type_t ack_type)
{
        return RETURN_ERR;
}

int wifi_setDownlinkMuType(int radio_index, wifi_dl_mu_type_t mu_type)
{
        return RETURN_ERR;
}

int wifi_setDownStreamGroupAddress(int apIndex, BOOL disabled)
{
        return RETURN_ERR;
}

int wifi_setGuardInterval(int radio_index, wifi_guard_interval_t guard_interval)
{
        return RETURN_ERR;
}

int wifi_setLayer2TrafficInspectionFiltering(int apIndex, BOOL enabled)
{
        return RETURN_ERR;
}

int wifi_setP2PCrossConnect(int apIndex, BOOL disabled)
{
        return RETURN_ERR;
}

int wifi_setProxyArp(int apIndex, BOOL enabled)
{
        return RETURN_ERR;
}

size_t safe_strlen(const char *str) {
    return (str == NULL) ? 0 : strlen(str);
}

INT qca_setOperatingStandards(INT radioIndex, unsigned long operatingStandards)
{
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_CMD_SIZE] = {0};
    char supportedstandards[128] = {0};
    char operatingStandardsbuf[128] = {0};
    char temp_buff[128] = {0};
    char *token = NULL;
    bool supported = false;
    unsigned int i;
    int ret = 0;

    wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d\n",__func__, __LINE__);

    radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

    if(radioIndex == RETURN_ERR)
    {
        return RETURN_ERR;
    }

    if (operatingStandards & WIFI_80211_VARIANT_A )
    {
        strlcat(operatingStandardsbuf, "a", sizeof(operatingStandardsbuf));
    }
    if (operatingStandards & WIFI_80211_VARIANT_B )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",b", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "b", sizeof(operatingStandardsbuf));
        }
    }
    if (operatingStandards & WIFI_80211_VARIANT_G )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",g", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "g", sizeof(operatingStandardsbuf));
        }
    }
    if (operatingStandards & WIFI_80211_VARIANT_N )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",n", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "n", sizeof(operatingStandardsbuf));
        }
    }
    if (operatingStandards & WIFI_80211_VARIANT_AC )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",ac", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "ac", sizeof(operatingStandardsbuf));
        }
    }
    if (operatingStandards & WIFI_80211_VARIANT_AX )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",ax", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "ax", sizeof(operatingStandardsbuf));
        }
    }
    if (operatingStandards & WIFI_80211_VARIANT_BE )
    {
        if (safe_strlen(operatingStandardsbuf) != 0)
        {
            strlcat(operatingStandardsbuf, ",be", sizeof(operatingStandardsbuf));
        }
        else
        {
            strlcat(operatingStandardsbuf, "be", sizeof(operatingStandardsbuf));
        }
    }

    snprintf(cmd,sizeof(cmd),"syscfg set dml-%s%d-variant %s", RADIO_PREFIX, radioIndex, operatingStandardsbuf);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        wifi_hal_dbg_print(WIFI_HAL_ERR," %s:%d syscfg set operating standard failed : %s\n",__func__, __LINE__);
        return RETURN_ERR;
    }

    memset(buf,0,sizeof(buf));
    ret = _syscmd("syscfg commit", buf, sizeof(buf));
    if ((ret != 0) && (strlen(buf) == 0))
    {
        return RETURN_ERR;
    }

    wifi_hal_dbg_print(WIFI_HAL_INFO,"RETURN_OK, Exiting %s:%d",
            __func__, __LINE__);

    return 0;
}

int wifi_setRadioOperatingParameters(wifi_radio_index_t index, wifi_radio_operationParam_t * operationParam)
{
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d\n",__func__, __LINE__);
	BOOL enable;
	int radioIndex = 0;
	int apIndex = 0;
	char ChannelWidth[32]="";
        char Country_Code[3] = {0};
	int strLoc = 0;
	int strLoc1 = 0;
	int strCount = 0;
	int strCount1 = 0;
	int rc = 0;
	int rc1 = 0;
	int ret = 0;
	int len =0;
	int temp_apIndex = 0;
	int be_enabled = 0,i = 0;
	int *ptr = NULL;
	char BasicDataTransmitRates[MAX_BUF_SIZE] = {0};
	char OperationalDataTransmitRates[MAX_BUF_SIZE] = {0};
	char CountryCode[4] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	char radio_name[8] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	char buf_temp[MAX_BUF_SIZE] = {0};
	char temp[MAX_BUF_SIZE] = {0};
	char mac_addr[MAX_BUF_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	g_reload_oneshot = 1;
	unsigned long  RefreshPeriod;
	//char *TransmitPowerSupported = "-1,4,7,10,14,17,20,24,27,30,34,37,40,44,47,50,54,57,60,64,67,70,74,77,80,84,87,90,94,97,100";
	char *TransmitPowerSupported = "6,12,25,50,100";

	radioIndex = qca_getRadioIndexFromRDKIndex(index);

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:wifi%d operationParam->enable: %d\n",__func__, (int)index, operationParam->enable);
	enable = operationParam->enable;
	g_testset++;

	if( wifi_setRadioEnable(index,enable) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_INFO,"Error %s:%d\n",__func__, __LINE__);
		printf("wifi_setRadioEnable failed..index[%d]\n",index);
		g_reload_oneshot = 0;
		return RETURN_ERR;
	}
	printf("%s: radioIndex = %d, Enable=%d\n",
			__FUNCTION__, index, enable);

    if( qca_setOperatingStandards(index, operationParam->variant) != RETURN_OK)
    {
        wifi_hal_dbg_print(WIFI_HAL_INFO,"qca_setOperatingStandards failed for index:%d %s:%d\n",index, __func__, __LINE__);
        return RETURN_ERR;
    }

	wifi_getRadioIfName(index, radio_name);
	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg get wireless_section");
	ret = _syscmd(cmd, buf, sizeof(buf));

	len = strlen(buf);
	buf[len-1]= '\0';

	memset(buf_temp, '\0', sizeof(buf));
	strlcpy(buf_temp, buf, sizeof(buf_temp));
	if (!check_duplicate(buf_temp, radio_name)) {
		if (buf[0] == '\0') {
			memset(cmd, '\0', sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", radio_name);
			ret = _syscmd(cmd, buf, sizeof(buf));
		} else {
			memset(cmd, '\0', sizeof(cmd));
			memset(temp, '\0', sizeof(temp));
			snprintf(temp, sizeof(temp), "\"%s %s\"", buf, radio_name);
			snprintf(cmd, sizeof(cmd), "syscfg set wireless_section %s", temp);
			ret = _syscmd(cmd, buf, sizeof(buf));
		}
	}

	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s wifi-device", radio_name);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.TYPE wifi-device", radio_name);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.type qcawificfg80211", radio_name);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.disabled %d", radio_name, !enable);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	// HW_MODE
	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	memset(temp, '\0', sizeof(temp));
	temp_apIndex = qca_getDefaultApIndex(index);
	snprintf(cmd, sizeof(cmd), "iwconfig %s%d | awk 'NR==1 {print $3}' | cut -b 7-", AP_PREFIX, temp_apIndex);
	ret = _syscmd(cmd, temp, sizeof(temp));
	len = strlen(temp);
	temp[len-1] = '\0';

	if ((ret != 0) && (strlen(temp) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.hwmode %s", radio_name, temp);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	//TransmitPowerSupported
	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set TransmitPowerSupported %s", TransmitPowerSupported);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	// MAC ADDRESS
	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	memset(mac_addr, '\0', sizeof(mac_addr));
	snprintf(cmd, sizeof(cmd), "iw dev %s info | grep addr | cut -d ' ' -f 2", radio_name);
	ret = _syscmd(cmd, mac_addr, sizeof(mac_addr));
	len = strlen(mac_addr);
	mac_addr[len-1] = '\0';

	if ((ret != 0) && (strlen(mac_addr) == 0))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}

	memset(cmd, '\0', sizeof(cmd));
	memset(buf, '\0', sizeof(buf));
	snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.macaddr %s", radio_name, mac_addr);
	ret = _syscmd(cmd, buf, sizeof(buf));
	if ((ret != 0) && (strlen(buf) == 0)) {
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
		//return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:wifi%d operationParam->channelWidth: %d\n",__func__, (int)index, operationParam->channelWidth);
	if (operationParam->channelWidth == WIFI_CHANNELBANDWIDTH_20MHZ)
		strlcpy(ChannelWidth,"20MHz", strlen("20MHz")+1);
	else if (operationParam->channelWidth == WIFI_CHANNELBANDWIDTH_40MHZ)
		strlcpy(ChannelWidth,"40MHz", strlen("40MHz")+1);
	else if (operationParam->channelWidth == WIFI_CHANNELBANDWIDTH_80MHZ)
		strlcpy(ChannelWidth,"80MHz", strlen("80MHz")+1);
	else if (operationParam->channelWidth == WIFI_CHANNELBANDWIDTH_160MHZ)
		strlcpy(ChannelWidth,"160MHz", strlen("160MHz")+1);
	else if (operationParam->channelWidth == WIFI_CHANNELBANDWIDTH_80_80MHZ)
		strlcpy(ChannelWidth,"80+80MHz", strlen("80+80MHz")+1);

        wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:wifi%d ChannelWidth: %s\n",__func__, (int)index, ChannelWidth);
	if( wifi_setRadioOperatingChannelBandwidth(index,ChannelWidth) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_INFO,"wifi_setRadioOperatingChannelBandwidth failed %s:%d\n",__func__, __LINE__);
		printf("wifi_setRadioOperatingChannelBandwidth failed radio[%d]:%s \n",index,ChannelWidth);
		g_reload_oneshot = 0;
		return RETURN_ERR;
	}
	printf("%s: radioIndex = %d, operationParam channelWidth=%d \n",
			__FUNCTION__, index, operationParam->channelWidth);
	if (! operationParam->autoChannelEnabled) {	//call only if auto channel disabled
		if( wifi_setRadioChannel(index,operationParam->channel) != RETURN_OK)
		{
			wifi_hal_dbg_print(WIFI_HAL_INFO,"wifi_setRadioChannel failed %s:%d\n",__func__, __LINE__);
			printf("wifi_setRadioChannel failed radioIndex[%d] \n",index);
			g_reload_oneshot = 0;
			return RETURN_ERR;
		}

		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.channel %d", radio_name, operationParam->channel);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}
	} else {
		memset(cmd, '\0', sizeof(cmd));
		memset(buf, '\0', sizeof(buf));
		snprintf(cmd, sizeof(cmd), "syscfg set wireless.%s.channel 0", radio_name);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0)) {
			wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
			//return RETURN_ERR;
		}
	}

	wifi_setRadioTransmitPower(index, operationParam->transmitPower);
	char *guard_interval = NULL;
	switch(operationParam->guardInterval)
	{
		case wifi_guard_interval_400:
			guard_interval = "400nsec";
			break;
		case wifi_guard_interval_800:
			guard_interval = "800nsec";
			break;
		case wifi_guard_interval_1600:
			guard_interval = "1600nsec";
			break;
		case wifi_guard_interval_3200:
			guard_interval = "3200nsec";
			break;
	}

	if(guard_interval != NULL)
	{
		wifi_setRadioGuardInterval(index, guard_interval);
	}
	//per VAP level configurations
	if (qca_getRadioIndexFromRDKIndex(index) == RDK_2G_RADIO)
        {
                for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
                {
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
                                        , __FUNCTION__, AP_PREFIX, RADIO_VAPS_2G[apIndex]);
			wifi_setApBeaconInterval(RADIO_VAPS_2G[apIndex], operationParam->beaconInterval);
			wifi_setApDTIMInterval(RADIO_VAPS_2G[apIndex], operationParam->dtimPeriod);
			wifi_setRadioFragmentationThreshold(RADIO_VAPS_2G[apIndex], operationParam->fragmentationThreshold);
			wifi_setApRtsThreshold(RADIO_VAPS_2G[apIndex], operationParam->rtsThreshold);

                }
        }
	if (qca_getRadioIndexFromRDKIndex(index) == RDK_5G_RADIO)
        {
                for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
                {
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
                                        , __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
               		wifi_setApBeaconInterval(RADIO_VAPS_5G[apIndex], operationParam->beaconInterval);
	       		wifi_setApDTIMInterval(RADIO_VAPS_5G[apIndex], operationParam->dtimPeriod);
			wifi_setRadioFragmentationThreshold(RADIO_VAPS_5G[apIndex], operationParam->fragmentationThreshold);
			wifi_setApRtsThreshold(RADIO_VAPS_5G[apIndex], operationParam->rtsThreshold);
                }
        }
	if (qca_getRadioIndexFromRDKIndex(index) == RDK_6G_RADIO)
        {
                for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
                {
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
                                        , __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
		  	wifi_setApBeaconInterval(RADIO_VAPS_6G[apIndex], operationParam->beaconInterval);
                        wifi_setApDTIMInterval(RADIO_VAPS_6G[apIndex], operationParam->dtimPeriod);
			wifi_setApRtsThreshold(RADIO_VAPS_6G[apIndex], operationParam->rtsThreshold);

                }
        }

	for (int seqCounter = 0; wifi_bitrate_infoTable[seqCounter].str_val != NULL; seqCounter++)
	{
		if (operationParam->basicDataTransmitRates & wifi_bitrate_infoTable[seqCounter].enum_val)
		{
			rc = snprintf(&BasicDataTransmitRates[strLoc], sizeof(BasicDataTransmitRates) ,"%s,", wifi_bitrate_infoTable[seqCounter].str_val);
			strCount = rc;
			strLoc += strCount;
		}
		if (operationParam->operationalDataTransmitRates & wifi_bitrate_infoTable[seqCounter].enum_val)
		{
			rc1 = snprintf(&OperationalDataTransmitRates[strLoc1], sizeof(OperationalDataTransmitRates) ,"%s,", wifi_bitrate_infoTable[seqCounter].str_val);
                        strCount1 = rc1;
                        strLoc1 += strCount1;
		}
	}


	wifi_hal_dbg_print(WIFI_HAL_DBG,"\n%s:%d BasicDataTransmitRates: %s\n",__FUNCTION__, __LINE__, BasicDataTransmitRates);
	if( wifi_setRadioBasicDataTransmitRates(index, BasicDataTransmitRates) != RETURN_OK)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setRadioBasicDataTransmitRates failed %s:%d\n",__func__, __LINE__);
        g_reload_oneshot = 0;
		return RETURN_ERR;
	}

	if( wifi_setRadioOperationalDataTransmitRates(index, OperationalDataTransmitRates) != RETURN_OK)
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setOperationalDataTransmitRates failed %s:%d\n",__func__, __LINE__);
                g_reload_oneshot = 0;
                return RETURN_ERR;
        }

	strLoc   = 0;
	strCount = 0;
	rc = 0;

	for (int seqCount = 0; seqCount < ARRAY_SZ(wifiCountryMap); seqCount++)
	{
		if (operationParam->countryCode == wifiCountryMap[seqCount].countryCode)
		{
			strlcpy(CountryCode, wifiCountryMap[seqCount].countryStr, strlen(wifiCountryMap[seqCount].countryStr)+1);
			break;
		}
	}

    if(wifi_getRadioCountryCode(index, Country_Code) != RETURN_OK)
      {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_getRadioCountryCode failed %s:%d\n",__func__, __LINE__);
        return RETURN_ERR;
      }
    if(strncmp(Country_Code, CountryCode,strlen(CountryCode)) != 0 )
    {
	    wifi_hal_dbg_print(WIFI_HAL_INFO,"\n%s:%d Country Code: %s\n",__FUNCTION__, __LINE__, CountryCode);
        if( wifi_setRadioCountryCode(index, CountryCode) != RETURN_OK)
	    {
            wifi_hal_dbg_print(WIFI_HAL_ERR,"wifi_setRadioCountryCode failed %s:%d\n",__func__, __LINE__);
            g_reload_oneshot = 0;
            return RETURN_ERR;
	    }
    }

    //radioIndex = qca_getRadioIndexFromRDKIndex(index);

    if(radioIndex == RETURN_ERR)
    {
	    g_reload_oneshot = 0;
        return RETURN_ERR;
    }

    apIndex = qca_getDefaultApIndex(radioIndex);

    if(!isValidAPIndex(apIndex)) {

        wifi_hal_dbg_print(WIFI_HAL_ERR,"Default Interface %s%d is not Enabled\n", AP_PREFIX, apIndex);
        g_reload_oneshot = 0;
        return RETURN_ERR;
    }

    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, apIndex);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (ret != 0)
    {
            return RETURN_ERR;
    }

    // handled temporarily for VAP reload.
 	g_reload_oneshot = 0;
    qca_host_apd_sync(radioIndex,buf);
    g_reload_oneshot = 1;

	if (g_reload_oneshot) {
		ret = qca_dpp_reload(apIndex);
		if (ret == RETURN_ERR)
                {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"RETURN_ERR, Exiting %s:%d\n",__func__,__LINE__);
                }
	}
    g_reload_oneshot = 0;

#ifndef _PLATFORM_IPQ807x
	if (index == RDK_6G_RADIO)
        {
                for (int j = 0; j<MAX_6G_INTERFACES; j++)
                {
                        if(isValidAPIndex(VAP_RADIO_6G[j]))
			{
				if (qca_hostapdRaw_Rem_Add(VAP_RADIO_6G[j]) == RETURN_ERR) {
					wifi_hal_dbg_print(WIFI_HAL_ERR,"Exiting %s:%d\n",__func__, __LINE__);
					return RETURN_ERR;
				}
				//qca_EnableInterface(VAP_RADIO_6G[j]);
                        }
                }
        }
#endif
        memset(cmd, '\0', sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "syscfg commit");
        ret = _syscmd(cmd, buf, sizeof(buf));
        if ((ret != 0) && (strlen(buf) == 0)) {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Error in executing cmd %s and output buff is %s", cmd, buf);
                return RETURN_ERR;
        }

	 //Auto Channel Enable
	 enable = operationParam->autoChannelEnabled;
	 if(enable && !global_init)
	 {
		 wifi_setRadioAutoChannelEnable(index,enable);
		 if(index == RDK_6G_RADIO)
		 {
			 memset(cmd,0,sizeof(cmd));
			 memset(buf,0,sizeof(buf));
			 snprintf(cmd,sizeof(cmd),"iwconfig ath16 | grep \"Access Point:\" | cut -b 59-");
			 ret = _syscmd(cmd, buf, sizeof(buf));
			 if (ret != 0)
			 {
				 return RETURN_ERR;
			 }
			 if(strncmp(buf, "Not", 3) == 0)
			 {
				 for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
				 {
					 memset(cmd,0,sizeof(cmd));
					 memset(buf,0,sizeof(buf));
					 snprintf(conf_file, sizeof(conf_file), "%s%d.conf", HOSTAPD_AP_CONF, RADIO_VAPS_6G[apIndex]);
					 if( access(conf_file, F_OK) != -1 )
					 {
						 snprintf(cmd,sizeof(cmd),"ifconfig up %s%d",AP_PREFIX, RADIO_VAPS_6G[apIndex]);
						 ret = _syscmd(cmd, buf, sizeof(buf));
					 }
				 }
			 }
		 }
		 RefreshPeriod = operationParam->autoChannelRefreshPeriodEnable;
		 wifi_setRadioAutoChannelRefreshPeriod(index,RefreshPeriod);
		 wifi_hal_dbg_print(WIFI_HAL_INFO,"%s: radioIndex = %d, AutoChannelEnabled=%d\n",
				 __FUNCTION__, index, enable);
	 }
	else if((enable == 0)&&(!global_init))
	{
		wifi_setRadioAutoChannelEnable(index,enable);
		RefreshPeriod = 0;
		wifi_setRadioAutoChannelRefreshPeriod(index,RefreshPeriod);
	}
#ifndef _PLATFORM_IPQ807x
	if(index == RDK_6G_RADIO)
	{
		global_init = 0;
	}
#else
	if (index == RDK_5G_RADIO)
	{
		global_init = 0;
	}
#endif
	global_init = 0;
        if (index == RDK_6G_RADIO)
            qca_wifiAFCInit();
        //wifi_applySSIDSettings(apIndex);

	/*Handling for 11BE - While Radio params are changed for a radio, wpa_cli remove add is done,
	 * Which brings all other link vaps down. Hence handled it*/
        snprintf(cmd,sizeof(cmd),"syscfg get wifi%d-11BEenabled", radioIndex);
        _syscmd(cmd, buf, sizeof(buf));
        buf[strcspn(buf, "\n")] = '\0';
        be_enabled = atoi(buf);
        if(be_enabled)
        {
           if (radioIndex == wifi_radios.index_2g){
                   ptr = RADIO_VAPS_2G;
           }else if (radioIndex == wifi_radios.index_5g){
                   ptr = RADIO_VAPS_5G;
           }else if (radioIndex == wifi_radios.index_6g){
                   ptr = RADIO_VAPS_6G;
           }
           for(i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++)
           {
               if(isValidAPIndex(*(ptr+i))) {
                   qca_setMLOPartnerVAPEnable(*(ptr+i));
               }
           }
        }


        wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d\n",__func__, __LINE__);
        return RETURN_OK;
}

INT qca_setAdditionalVAP_RadioParam(int apIndex)
{
	struct hostapd_params params[5];
	char beaconInt[MAX_BUF_SIZE] = {0};
	char dtimPeriod[MAX_BUF_SIZE] = {0};
	char channel[MAX_BUF_SIZE] = {0};
	char htcap[HTCAP_SIZE] = {0};
	char vhtcap[VHTCAP_SIZE] = {0};
	char conf_file[MAX_CONF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int count = 0, defaultApIndex, ret = 0;

	wifi_hal_dbg_print(WIFI_HAL_INFO,"Inside %s:%d ath%d\n",__func__, __LINE__, apIndex);
	qca_getIndextoCopy(apIndex, &defaultApIndex);
	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,defaultApIndex);

	params[count].name = "beacon_int";
	ret = qca_FileParamRead(conf_file, params[count].name, beaconInt, sizeof(beaconInt));
	if (ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to read beacon_int \n", __func__, __LINE__);
		return RETURN_ERR;
	}
	params[count].value = beaconInt;
	count++;

	params[count].name = "channel";
	ret = qca_FileParamRead(conf_file, params[count].name, channel, sizeof(channel));
	if (ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to read channel \n", __func__, __LINE__);
		return RETURN_ERR;
	}
	params[count].value = channel;
	count++;

	params[count].name = "dtim_period";
	ret = qca_FileParamRead(conf_file, params[count].name, dtimPeriod, sizeof(dtimPeriod));
	if (ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to read dtim_period \n", __func__, __LINE__);
		return RETURN_ERR;
	}
	params[count].value = dtimPeriod;
	count++;

	params[count].name = "ht_capab";
	ret = qca_FileParamRead(conf_file, params[count].name, htcap, sizeof(htcap));
	if (ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to read ht_capab \n", __func__, __LINE__);
		return RETURN_ERR;
	}
	params[count].value = htcap;
	count++;

	params[count].name = "vht_capab";
	ret = qca_FileParamRead(conf_file, params[count].name, vhtcap, sizeof(vhtcap));
	if (ret != RETURN_OK) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Failed to Read vht_capab\n", __func__, __LINE__);
		return RETURN_ERR;
	}
	params[count].value = vhtcap;
	count++;

	memset(conf_file, 0, sizeof(conf_file));
	snprintf(conf_file,sizeof(conf_file),"%s%d.conf",HOSTAPD_AP_CONF,apIndex);
	ret = qca_FileParamWrite(conf_file, params, count);

	if(ret == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	
	wifi_hal_dbg_print(WIFI_HAL_INFO,"Exiting %s:%d\n",__func__, __LINE__);
	return RETURN_OK;
}

INT qca_wifi_setWDSExt(BOOL enable)
{
  char conf_file[] = "/ini/global.ini";
  int ret = 0;
  char cmd[MAX_BUF_SIZE] = {0};
  char buf[MAX_BUF_SIZE] = {0};

  //1. To update global ini fil
  if (enable) {
    struct hostapd_params params;
    params.name = "wds_ext";
    params.value = "1";

    ret = qca_FileParamRead(conf_file, params.name, buf, sizeof(buf));
    if (ret != RETURN_OK) {
      wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Failed to SET WDS \n", __func__, __LINE__);
      return RETURN_ERR;
    }
    if (strlen(buf) == 1) {
      wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Failed to SET WDS \n", __func__, __LINE__);
      return RETURN_ERR;
    }

    ret = qca_FileParamWrite(conf_file, &params, 1);
    wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Writing Conf file\n", __func__, __LINE__);

    if (ret != RETURN_OK) {
      wifi_hal_dbg_print(WIFI_HAL_DBG, "%s:%d Failed to write global ini file\n", __func__, __LINE__);
      return RETURN_ERR;
    }
    memset(cmd, 0, sizeof(cmd));
    memset(buf, 0, sizeof(buf));

    //2. To update hostapd config file
    snprintf(cmd, sizeof(cmd), "sed -i -e '$a wds_sta=1' /nvram/hostapd\*");
    system(cmd);

  } else {
    snprintf(cmd, sizeof(cmd), "sed -i '/wds_ext/d' %s", conf_file);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "sed -i '/wds_sta/d' /nvram/hostapd\*");
    system(cmd);

    // To Delete interface
    system("ls -d /sys/class/net/ath*.sta* | xargs basename | xargs -I{} iw dev {} del");
  }
  return RETURN_OK;
}

int wifi_setTeardownTWTSession(int ap_index, int sessionID)
{
        return RETURN_ERR;
}

int wifi_setUplinkMuType(int radio_index, wifi_ul_mu_type_t mu_type )
{
        return RETURN_ERR;
}

int wifi_setZeroDFSState(unsigned int radioIndex, BOOL enable, BOOL precac)
{
        return RETURN_ERR;
}

void wifi_staConnectionStatus_callback_register(wifi_staConnectionStatus_callback callback_proc)
{

}

int wifi_updateLibHostApdConfig(int apIndex)
{
        return RETURN_ERR;
}

int wifi_vapstatus_callback_register(wifi_vapstatus_callback callback)
{
	qca_nl_drv_ctx.qca_driver_events.vapstatus_cb = callback;
}
// Newly Added missed APIs
INT wifi_dppRemoveSTAPassphrase(unsigned int apIndex,
                                CHAR *sta)
{ return RETURN_ERR;}
INT wifi_dppInitiate(wifi_device_dpp_context_t *ctx)
{ return RETURN_ERR;}
INT wifi_dppCancel(wifi_device_dpp_context_t *ctx)
{ return RETURN_ERR;}
INT wifi_dpp_frame_received_callbacks_register(wifi_dppAuthResponse_callback_t dppAuthCallback,
                                    wifi_dppConfigRequest_callback_t dppConfigCallback,
                                    wifi_dppConfigResult_callback_t dppConfigResultCallback,
                                    wifi_dppReconfigAnnounce_callback_t dppReconfigAnnounceCallback,
                                    wifi_dppReconfigAuthResponse_callback_t dppReconfigAuthRspCallback)
{ return RETURN_ERR;}
INT wifi_dppSendAuthCnf(wifi_device_dpp_context_t *ctx)
{ return RETURN_ERR;}
INT wifi_dppSendConfigResponse(wifi_device_dpp_context_t *ctx)
{ return RETURN_ERR;}
INT wifi_anqp_request_callback_register(wifi_anqp_request_callback_t callback)
{ return RETURN_ERR;}
INT wifi_anqpSendResponse(unsigned int apIndex, mac_address_t sta, unsigned char token, wifi_anqp_node_t *list)
{ return RETURN_ERR;}
INT wifi_chan_eventRegister(wifi_chan_eventCB_t event_cb)
{
       qca_nl_drv_ctx.qca_driver_events.chan_ev = event_cb;
}
INT wifi_isZeroDFSSupported(unsigned int radioIndex, BOOL *supported)
{ return RETURN_ERR;}

INT wifi_dppSetSTAPassphrase(unsigned int apIndex,
                                CHAR *sta,
                                CHAR *key)
{ return RETURN_ERR;}
int wifi_getBSSColorEnabled(INT apIndex, BOOL *enabled)
{ return RETURN_ERR;}
int wifi_setBSSColorEnabled (INT apIndex, BOOL enabled)
{ return RETURN_ERR;}
int wifi_getTWTParams(CHAR *sta, wifi_twt_params_t *twt_params)
{ return RETURN_ERR;}
INT wifi_initRadio(INT radioIndex)
{ return RETURN_ERR;}

INT wifi_ifConfigUp(INT apIndex)
{ return RETURN_ERR;}
INT wifi_getApVlanID(INT apIndex, INT *output_int)
{ return RETURN_ERR;}
INT wifi_getApDevicesAssociated(INT apIndex, CHAR *macArray, unsigned int buf_size)
{ return RETURN_ERR;}
INT wifi_setApSecurityWpaRekeyInterval(INT apIndex, INT rekeyInterval)
{ return RETURN_ERR;}
INT wifi_getApSecurityWpaRekeyInterval(INT apIndex, INT *output_int)
{ return RETURN_ERR;}
INT wifi_getApMode(INT apIndex, char *output_mode)
{ return RETURN_ERR;}
INT wifi_createAp2(INT apIndex, INT radioIndex, char mode, CHAR *bssid)
{ return RETURN_ERR;}
INT wifi_getRadioObssCoexistenceEnable(INT apIndex, BOOL *output_enable)
{ return RETURN_ERR;}
INT wifi_getApMcastRate(INT apIndex, CHAR *output_McastRate)
{ return RETURN_ERR;}
INT wifi_setApMcastRate(INT apIndex, CHAR *McastRate)
{ return RETURN_ERR;}
INT wifi_getApBcastRate(INT apIndex, CHAR *output_BcastRate)
{ return RETURN_ERR;}
INT wifi_setApBcastRate(INT apIndex, CHAR *BcastRate)
{ return RETURN_ERR;}
INT wifi_getApMgmtRate(INT apIndex, CHAR *output_MgmtRate)
{ return RETURN_ERR;}
INT wifi_setApMgmtRate(INT apIndex, CHAR *MgmtRate)
{ return RETURN_ERR;}
INT wifi_getNumberOfAPsOnRadio(INT radioIndex, INT *output_count)
{ return RETURN_ERR;}
INT wifi_setRepeaterMode(INT radioIndex, BOOL enable)
{ return RETURN_ERR;}
INT wifi_getRepeaterMode(INT radioIndex, BOOL *output_enable)
{ return RETURN_ERR;}
INT wifi_getSTA11h(INT apIndex, BOOL *output_enable)
{ return RETURN_ERR;}
INT wifi_setSTA11h(INT apIndex, BOOL enable)
{ return RETURN_ERR;}
INT wifi_getSTAPowerSave(INT apIndex, BOOL *output_enable)
{ return RETURN_ERR;}
INT wifi_setSTAPowerSave(INT apIndex, BOOL enable)
{ return RETURN_ERR;}
INT wifi_changeSTAParent(INT apIndex, INT new_channel, CHAR *new_bssid)
{ return RETURN_ERR;}
INT wifi_getSTAStatus(INT apIndex, BOOL *output_isAssociated, CHAR *output_bssid)
{ return RETURN_ERR;}
INT wifi_delSTANetworks(INT apIndex)
{ return RETURN_ERR;}
INT wifi_getSTANetworks(INT apIndex, char *out_staNetworks_array, INT out_array_size, BOOL *out_scan_cur_freq)
{ return RETURN_ERR;}
INT wifi_setSTANetworks(INT apIndex, char *staNetworks_array, INT array_size, BOOL scan_cur_freq)
{ return RETURN_ERR;}
INT wifi_setRadioDfsRefreshPeriod(INT radioIndex, ULONG seconds) //Tr181
{ return RETURN_ERR;}
INT wifi_getChannelMode(INT radioIndex, CHAR *output_channelMode, BOOL *output_gOnlyFlag, BOOL *output_nOnlyFlag, BOOL *output_acOnlyFlag)
{ return RETURN_ERR;}
INT wifi_getApScanFilter(INT apIndex, INT *output_mode, CHAR *output_essid)
{ return RETURN_ERR;}
INT wifi_getApCsaDeauth(INT apIndex, INT *output_mode)
{ return RETURN_ERR;}
/*wifi_easy_connect.c*/
INT wifi_dppProcessReconfigAnnouncement(unsigned char *frame, unsigned int len, unsigned char *key_hash)
{ return RETURN_ERR;}
INT wifi_dppReconfigInitiate(wifi_device_dpp_context_t *ctx)
{
   return RETURN_ERR;
}
INT wifi_dppCreateReconfigContext(INT dppVapIndex, CHAR *PrivateReconfigAccessKey,void **reconf_ctx,char *reconf_pub_key)
{
    return RETURN_ERR;
}
INT wifi_dppCreateCSignIntance(INT dppVapIndex, CHAR *PrivateSigningKey, void **csign_inst, unsigned char *sign_key_hash)
{
    return RETURN_ERR;
}
INT wifi_dppSendReconfigAuthCnf(wifi_device_dpp_context_t *ctx)
{
    return RETURN_ERR;
}
INT wifi_dppStartReceivingTestFrame(unsigned char *sign_key_hash1, unsigned char *sign_key_hash2)
{
    return RETURN_ERR;
}
INT wifi_dppProcessAuthResponse(wifi_device_dpp_context_t *ctx)
{
    return RETURN_ERR;
}
INT wifi_dppProcessConfigRequest(wifi_device_dpp_context_t *ctx)
{
    return RETURN_ERR;
}
INT wifi_dppProcessConfigResult(wifi_device_dpp_context_t *ctx)
{
    return RETURN_ERR;
}
INT wifi_dppProcessReconfigAuthResponse(wifi_device_dpp_context_t *ctx)
{
    return RETURN_ERR;
}

INT wifi_restartHostApd()
{
	char buf[MAX_BUF_SIZE] = {0};
	int hostapd_count = 0;
	_syscmd("ps -eaf | grep hostapd | grep -v grep | wc -l",buf,sizeof(buf));
	hostapd_count = atoi(buf);
	if(hostapd_count > 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"hostapd service is already running \n");
	}
	else
		system("systemctl restart hostapd");
	wifi_hal_dbg_print(WIFI_HAL_DBG,"wifi_restartHostApd executed Successfully \n");
	return RETURN_OK;
}

BOOL wifi_api_is_device_associated(int ap_index, char *mac)
{
    return FALSE;
}
INT wifi_getRadioChannels(INT radioIndex, wifi_channelMap_t *output_map, INT output_map_size)
{
	return RETURN_ERR;
}
INT wifi_pushMultiPskKeys(INT apIndex, wifi_key_multi_psk_t *keys, INT keysNumber)
{
	return RETURN_ERR;
}
INT wifi_getMultiPskKeys(INT apIndex, wifi_key_multi_psk_t *keys, INT keysNumber)
{
	return RETURN_ERR;
}
INT wifi_getMultiPskClientKey(INT apIndex, mac_address_t mac, wifi_key_multi_psk_t *key)
{
	return RETURN_ERR;
}
INT wifi_getClientCapability(INT apIndex, CHAR *client_mac)
{
	return RETURN_ERR;
}
INT wifi_getApIndexForWifiBand()
{
	return RETURN_ERR;
}

//Mode AFC DEvice 
// 1. setRegdomain
// 2. /ini/global.ini enable_6ghz_sp_pwrmode_supp=1
// 3. AFC configuration update /etc/afc/afc-ipq.conf
// 4. AFC Location /etc/afc/location-ipq.conf
// Encrypt the file using
// 5. ./afc.service start
//
// MODE AFC cloud
// 1. ntp update
// 2. provision config
// 3. pairing config
// 4. AFC config update
// 5. AFC location configuration
// 6. afc service start
//
// AFC configuration update 
// enable AFC -> reload
// init (check for AFC from syscfg) 
//  - enabled (start AFC)
// disable AFC, stop afc bin and -> reload
//

//AFC
typedef enum qca_AFC_params {
        QCA_AFC_ENABLE=0,
        QCA_AFC_SERVER_TYPE,
        QCA_AFC_SERVER_CONFIG,
        QCA_AFC_LOCATION_CONFIG,
	QCA_AFC_DAEMON_SERVER_CONFIG,
	QCA_AFC_PROVISION_CONFIG,
	QCA_AFC_PAIRING_CONFIG,
        QCA_AFC_DCS_RANDOM_CHANNEL_SEL_CONFIG,
        QCA_AFC_DCS_RANDOM_CHANNEL_SEL_ENABLE,
	QCA_AFC_INVALID,
} QCA_AFC_MAX_PARAMS_LIST;

static const uint8_t *qca_AFC_PARAMS[] = {
	[QCA_AFC_ENABLE]         	= (uint8_t *)"afc_enable",
	[QCA_AFC_SERVER_TYPE]           = (uint8_t *)"afc_connectivity_type",
	[QCA_AFC_SERVER_CONFIG]         = (uint8_t *)"afc_server_conf",
	[QCA_AFC_LOCATION_CONFIG]       = (uint8_t *)"afc_location_conf" ,
	[QCA_AFC_DAEMON_SERVER_CONFIG]  = (uint8_t *)"afc_daemon_conf" ,
	[QCA_AFC_PROVISION_CONFIG]	= (uint8_t *)"afc_provision_conf" ,
	[QCA_AFC_PAIRING_CONFIG]	= (uint8_t *)"afc_pairing_conf" ,
	[QCA_AFC_DCS_RANDOM_CHANNEL_SEL_ENABLE]       = (uint8_t *)"afc_dcs_random_chan_en" ,
	[QCA_AFC_DCS_RANDOM_CHANNEL_SEL_CONFIG]       = (uint8_t *)"afc_dcs_chan_sel_config" ,
	[QCA_AFC_INVALID]               = NULL,
};

typedef enum qca_AFC_server_configuration_params_t {
        QCA_AFC_TIMEOUT = 0,
        QCA_AFC_SERVER_URL,
        QCA_SERIAL_NUMBER,
        QCA_CERTIFICATE_NRA,
        QCA_CERTIFICATE_ID,
        QCA_RULESETID,
        QCA_FORCED_TIME_TO_LIVE,
        QCA_LOG_LEVEL,
        QCA_USE_TOKEN,
        QCA_USE_QTI_PAIRING,
        QCA_USE_CA,
        QCA_CA_PATH,
        QCA_LOCATION_OBJECT_ELLIPSE,
        QCA_LOCATION_OBJECT_LINEAR_POLYGON,
        QCA_LOCATION_OBJECT_RADIAL_POLYGON,
        QCA_LOCATION_HEIGHT,
        QCA_LOCATION_HEIGHT_TYPE,
        QCA_LOCATION_VERTICAL_UNCERTAINITY,
        QCA_LOCATION_INDOORDEP,
        QCA_ELLIPSE_MINOR_AXIS,
        QCA_ELLIPSE_MAJOR_AXIS,
        QCA_ELLIPSE_ORIENTATION,
        QCA_ELLIPSE_LONGITUDE,
        QCA_ELLIPSE_LATITUDE,
        QCA_LINEAR_POLYGON_LONGITUDE,
        QCA_LINEAR_POLYGON_LATITUDE,
        QCA_RADIAL_POLYGON_LONGITUDE,
        QCA_RADIAL_POLYGON_LATITUDE,
        QCA_RADIAL_POLYGON_LENGTH,
        QCA_RADIAL_POLYGON_ANGLE,
        QCA_GPS_CONFIG,
        QCA_VALID_FLAG,
        QCA_AFC_REGDOMAIN,
	QCA_URL,
	QCA_RETRY_CNT,
	QCA_TOKEN,
	QCA_TOKEN_POS,
	QCA_TYPE,
	QCA_PATH,
        /* keep it last */
        QCA_AFC_CONFIG_END  /**< Invalid AFC configuration */,
} QCA_AFC_SERVER_LOCATION_CONFIG_LIST;

typedef struct qca_AFC_Server_Configuration {
        QCA_AFC_SERVER_LOCATION_CONFIG_LIST afc_config;
        char *afc_server_param;
        char *default_value;
} QCA_AFC_SERVER_CONFIGURATION;

static QCA_AFC_SERVER_CONFIGURATION qca_AFC_Server_Configuration_Params_t [] = {
        {QCA_AFC_TIMEOUT, "afc_timeout", "5.0"},
        {QCA_AFC_SERVER_URL, "afc_server_url", "https://afc_server_url/"},
        {QCA_SERIAL_NUMBER, "serial_number", "0xABCD1234"},
        {QCA_CERTIFICATE_NRA, "certificate_nra" , "FCC"},
        {QCA_CERTIFICATE_ID, "certificate_id" , "FCC_CERT_ID"},
        {QCA_RULESETID, "rulesetid" , "47_CFR_PART_15_SUBPART_E"},
        {QCA_FORCED_TIME_TO_LIVE, "forced_time_to_live", "0"},
        {QCA_LOG_LEVEL, "log_level", "3"},
        {QCA_USE_TOKEN, "use_token", "1"},
        {QCA_USE_QTI_PAIRING, "use_qti_pairing", "1"},
        {QCA_USE_CA, "use_ca", "0"},
        {QCA_CA_PATH, "ca_path", "/etc/afc/cert.pem"},
};

typedef struct qca_AFC_DAEMON_Server_Configuration {
    QCA_AFC_SERVER_LOCATION_CONFIG_LIST afc_config;
    char *afc_daemon_server_param;
    char *default_value;
} QCA_AFC_DAEMON_SERVER_CONFIGURATION;

static QCA_AFC_DAEMON_SERVER_CONFIGURATION qca_AFC_DAEMON_Server_Configuration_Params_t [] = {
    {QCA_SERIAL_NUMBER, "serial_number", "0xABCD1234"},
    {QCA_CERTIFICATE_ID, "certificate_id" , "FCC_CERT_ID"},
    {QCA_RULESETID, "rulesetid" , "47_CFR_PART_15_SUBPART_E"},
    {QCA_FORCED_TIME_TO_LIVE, "forced_time_to_live", "0"},
    {QCA_LOG_LEVEL, "log_level", "3"},
};

typedef struct qca_AFC_Provision_Configuration {
    QCA_AFC_SERVER_LOCATION_CONFIG_LIST afc_config;
    char *afc_provision_param;
    char *default_value;
} QCA_AFC_PROVISION_CONFIGURATION;

static QCA_AFC_PROVISION_CONFIGURATION qca_AFC_Provision_Configuration_Params_t  [] = {
    {QCA_URL, "url", "https://afc_server_url/"},
    {QCA_RETRY_CNT, "retry_cnt" , "1"},
    {QCA_TOKEN, "token" , "afc_token"}, //test value
    {QCA_TOKEN_POS, "token_pos", "body"},
};

typedef struct qca_AFC_Pairing_Configuration {
    QCA_AFC_SERVER_LOCATION_CONFIG_LIST afc_config;
    char *afc_pairing_param;
    char *default_value;
} QCA_AFC_PAIRING_CONFIGURATION;

static QCA_AFC_PAIRING_CONFIGURATION qca_AFC_Pairing_Configuration_Params_t  [] = {
    {QCA_URL, "url", "https://afc_server_url/"},
    {QCA_TYPE, "type" , "ALL"},
    {QCA_RETRY_CNT, "retry_cnt" , "3"},
    {QCA_PATH, "path", "/etc/pairing/"},
};

typedef struct qca_AFC_Location_Configuration {
    QCA_AFC_SERVER_LOCATION_CONFIG_LIST afc_config;
    char *afc_location_param;
    char *default_value;
} QCA_AFC_LOCATION_CONFIGURATION;

static QCA_AFC_LOCATION_CONFIGURATION qca_AFC_Location_Configuration_Params_t [] = {
        {QCA_LOCATION_OBJECT_ELLIPSE, "location_object_ellipse" , "1"},
        {QCA_LOCATION_OBJECT_LINEAR_POLYGON, "location_object_linear_polygon", "0"},
        {QCA_LOCATION_OBJECT_RADIAL_POLYGON, "location_object_radial_polygon", "0"},
        {QCA_LOCATION_HEIGHT, "location_height", "7"},
        {QCA_LOCATION_HEIGHT_TYPE, "location_height_type", "AMSL"},
        {QCA_LOCATION_VERTICAL_UNCERTAINITY, "location_vertical_uncertainity", "2"},
        {QCA_LOCATION_INDOORDEP, "location_indoordep", "2"},
        {QCA_ELLIPSE_MINOR_AXIS, "ellipse_minor_axis", "18"},
        {QCA_ELLIPSE_MAJOR_AXIS, "ellipse_major_axis", "15"},
        {QCA_ELLIPSE_ORIENTATION, "ellipse_orientation", "27"},
        {QCA_ELLIPSE_LONGITUDE, "ellipse_longitude", "-121.9149914479106"},
        {QCA_ELLIPSE_LATITUDE, "ellipse_latitude", "37.364992615471664"},
        {QCA_LINEAR_POLYGON_LONGITUDE, "linear_polygon_longitude", "-102.23787512897941,-102.23787512897941,-102.23787512897941"},
        {QCA_LINEAR_POLYGON_LATITUDE, "linear_polygon_latitude", "30.570949418926617,30.570949418926617,30.570949418926617"},
        {QCA_RADIAL_POLYGON_LONGITUDE, "radial_polygon_longitude", "-102.2303611111111"},
        {QCA_RADIAL_POLYGON_LATITUDE, "radial_polygon_lattitude", "30.571694444444447"},
        {QCA_RADIAL_POLYGON_LENGTH, "radial_polygon_length", "50,50,50,50"},
        {QCA_RADIAL_POLYGON_ANGLE, "radial_polygon_angle", "0,90,180,270"},
        {QCA_GPS_CONFIG, "gps" , "0"},
        {QCA_VALID_FLAG, "valid", "0"},
};

typedef enum qca_AFC_Server_connection_type {
        QCA_AFC_STANDALONE_DEVICE_TYPE_SERVER,
        QCA_AFC_CLOUD_TYPE_SERVER,
} QCA_AFC_SERVER_CONNECTION_TYPE_e;

typedef  struct QCA_AFC_CONFIG {
        unsigned int afc_enable;
        unsigned int afc_config_changed;
        char afc_connection_type[16];
} QCA_AFC_CONFIG;

QCA_AFC_CONFIG g_afc_config = {0};

#define VALUE_INT "%s"
#define VALUE_STR "\"%s\""
qca_wifisetAFCLocationConfiguration(char *params)
{
    wifi_hal_dbg_print(WIFI_HAL_INFO,"inside QCA_AFC_LOCATION_CONFIG: params %s\n\t", params);
    char *context = NULL, *key_value = NULL, cmd[256] = {0};
    char *key = NULL, *value = NULL;
    char conf_file[] = "/etc/afc/location-ipq.conf";
    char buf[MAX_BUF_SIZE] = {0};
    int i = 0, ret = 0;

    snprintf(cmd,sizeof(cmd),"/usr/sbin/encrypt_client_app decrypt location");
    system(cmd);

    while (strlen(params)!= 0) {
	    key_value=strtok_r(params,",",&context);
	    key=strtok_r(key_value,"=",&value);
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"key : %s value:%s\n\t", key, value);
	    for ( i = 0; i < sizeof(qca_AFC_Location_Configuration_Params_t)/sizeof(qca_AFC_Location_Configuration_Params_t[0]); i++)
	    {
		    if (strcmp(key, qca_AFC_Location_Configuration_Params_t[i].afc_location_param) == 0) {
			    snprintf(cmd, sizeof(cmd), "sed -i '/%s = /d' %s", key, conf_file);
			    system(cmd);
			    snprintf(cmd, sizeof(cmd), "echo \"%s = %s\" >> %s", key, value, conf_file);
			    system(cmd);

			    //syscfg write
			    memset(cmd, 0, sizeof(cmd));
			    snprintf(cmd, sizeof(cmd), "syscfg set afc-location-%s %s", key, value);
			    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
			    ret = _syscmd(cmd, buf, sizeof(buf));

			    if ((ret != 0) && (strlen(buf) == 0))
			    {
				    return RETURN_ERR;
			    }
			    ret = _syscmd("syscfg commit", buf, sizeof(buf));

			    if ((ret != 0) && (strlen(buf) == 0))
			    {
				    return RETURN_ERR;
			    }
			    g_afc_config.afc_config_changed = 1;
		    }
	    }
	    params=context;
    }
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"/usr/sbin/encrypt_client_app encrypt location");
    system(cmd);
}

void qca_wifisetAFCModuledown()
{
    char ini_conf[] = "/ini/global.ini";
    char cmd[MAX_CMD_SIZE] = {0};

    snprintf(cmd, sizeof(cmd), "sed -i '/enable_6ghz_sp_pwrmode_supp=/d' %s", ini_conf);
    printf("cmd %s\n\t", cmd);
    system(cmd);
}

void qca_wifisetAFCModuleup()
{
    char ini_conf[] = "/ini/global.ini";
    char cmd[MAX_CMD_SIZE] = {0};

    snprintf(cmd, sizeof(cmd), "sed -i '/enable_6ghz_sp_pwrmode_supp=/d' %s", ini_conf);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "echo \"enable_6ghz_sp_pwrmode_supp=1\" >> %s", ini_conf);
    system(cmd);
}

void qca_wifigetAFCModuleisUp(int *afc_module_loaded)
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
    char ini_conf[] = "/ini/global.ini";
    int ret = 0;
    int i = 0;

    snprintf(cmd, sizeof(cmd), "grep -w enable_6ghz_sp_pwrmode_supp=1 %s", ini_conf);
    ret = _syscmd(cmd, buf, sizeof(buf));
    if (strlen(buf) == 0) /* AFC module is not loaded */
    {
	    *afc_module_loaded = 0;
    }
    else /* AFC module is loaded */
    {
	    *afc_module_loaded = 1;
    }
}

void qca_wifiStartAFC()
{
    char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};

    system("systemctl restart qca-afc");
    system("systemctl restart qca-afc-daemon");

    sleep(2);

    //dcs afc sel config
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg get afc-dcs_afc_chan_sel_config");
    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "cfg80211tool wifi1 dcs_afc_chan_sel_config %s", buf);
    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
    system(cmd);

    //dcs afc random en
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "syscfg get afc-dcs_afc_random_chan_en");
    wifi_hal_dbg_print(WIFI_HAL_INFO,"## %s cmd %s \n", __func__, cmd);
    _syscmd(cmd, buf, sizeof(buf));
    snprintf(cmd, sizeof(cmd), "cfg80211tool wifi1 dcs_afc_random_chan_en %s", buf);
    wifi_hal_dbg_print(WIFI_HAL_INFO,"## %s cmd %s \n", __func__, cmd);
    system(cmd);

    sleep(2);
    snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d setRegdomain 0x90000", RADIO_PREFIX, QCA_6G_RADIO);
    system(cmd);

    return;
}

void qca_wifiAFCInit()
{
    int afc_module_loaded = 0;
    char cmd[MAX_CMD_SIZE]={'\0'};
    char conf_file[MAX_CONF_SIZE] = {'\0'};
    char key[256] = {0}, value[256] = {0};
    int i = 0, ret = 0;
    char val[256] = {0};

    qca_wifigetAFCModuleisUp(&afc_module_loaded);

    wifi_hal_dbg_print(WIFI_HAL_INFO,"## %s called &afc_module_loaded:%d \n", __func__, afc_module_loaded);
    if (afc_module_loaded == 1) {
        //update regdomain
        wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s called executing setRegdomain \n", __func__);
        //update en_6g_sec_comp
        int RADIO_VAPS_6G[MAX_BUF_SIZE] = {16,17,18,19,20,21,22,23,40,41,42,43,44,45,46,47,50};
        int *ptr = NULL;
        ptr = RADIO_VAPS_6G;
        for (int i = 0; i < MAX_VAP_PER_RADIO_INTERFACES; i++) {
            if(isValidAPIndex(*(ptr+i))) {
                snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d en_6g_sec_comp 1", AP_PREFIX, RADIO_VAPS_6G[i]);
                system(cmd);
            }
        }

        //syscfg read server
        snprintf(conf_file,sizeof(conf_file), "/etc/afc/afc-ipq.conf");
        for ( i = 0; i < sizeof(qca_AFC_Server_Configuration_Params_t)/sizeof(qca_AFC_Server_Configuration_Params_t[0]); i++)
        {
            memset(cmd, 0, sizeof(cmd));
            strlcpy(key, qca_AFC_Server_Configuration_Params_t[i].afc_server_param, sizeof(key));
            snprintf(cmd, sizeof(cmd), "syscfg get afc-server-%s", key);
            wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
            ret = _syscmd(cmd, value, sizeof(value));
            if ((ret == 0) && (strlen(value) > 1) && value[0] != '\n')
            {
		snprintf(cmd, sizeof(cmd), "sed -i -e 's,^%s.*=.*,%s = %s,' -e t -e '$a\\\n%s = %s' %s", key, key, value, key, value, conf_file);
		system(cmd);
	    }
	}
        memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"/usr/sbin/encrypt_client_app decrypt location");
	system(cmd);

        //syscfg read location
        snprintf(conf_file,sizeof(conf_file), "/etc/afc/location-ipq.conf");
        for ( i = 0; i < sizeof(qca_AFC_Location_Configuration_Params_t)/sizeof(qca_AFC_Location_Configuration_Params_t[0]); i++)
        {
            memset(cmd, 0, sizeof(cmd));
            strlcpy(key, qca_AFC_Location_Configuration_Params_t[i].afc_location_param, sizeof(key));
            snprintf(cmd, sizeof(cmd), "syscfg get afc-location-%s", key);
            wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
            ret = _syscmd(cmd, value, sizeof(value));
            if ((ret == 0) && (strlen(value) == 1) && value[0] != '\n')
            {
		snprintf(cmd, sizeof(cmd), "sed -i '/%s = /d' %s", key, conf_file);
		system(cmd);
		snprintf(cmd, sizeof(cmd), "echo \"%s = %s\" >> %s", key, value, conf_file);
		system(cmd);
	    }
	}

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"/usr/sbin/encrypt_client_app encrypt location");
	system(cmd);

	//syscfg read server qca-afc-daemon
	snprintf(conf_file,sizeof(conf_file), "/etc/qca-afc-daemon/qca-afc-daemon-ipq.conf");
	for ( i = 0; i < sizeof(qca_AFC_DAEMON_Server_Configuration_Params_t)/sizeof(qca_AFC_DAEMON_Server_Configuration_Params_t[0]); i++)
	{
	    memset(cmd, 0, sizeof(cmd));
	    strlcpy(key, qca_AFC_DAEMON_Server_Configuration_Params_t[i].afc_daemon_server_param, sizeof(key));
	    snprintf(cmd, sizeof(cmd), "syscfg get afc-daemon-server-%s", key);
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
	    ret = _syscmd(cmd, value, sizeof(value));
	    if ((ret == 0) && (strlen(value) == 1) && value[0] != '\n')
	    {
		snprintf(cmd, sizeof(cmd), "sed -i -e 's,^%s.*=.*,%s = %s,' -e t -e '$a\\\n%s = %s' %s", key, key, value, key, value, conf_file);
		system(cmd);
	    }
	}

	memset(cmd, 0, sizeof(cmd));

	//syscfg read provision
	snprintf(conf_file,sizeof(conf_file), "/etc/pairing/provision_config.json");
	for ( i = 0; i < sizeof(qca_AFC_Provision_Configuration_Params_t)/sizeof(qca_AFC_Provision_Configuration_Params_t[0]); i++)
	{
	    memset(cmd, 0, sizeof(cmd));
	    strlcpy(key, qca_AFC_Provision_Configuration_Params_t[i].afc_provision_param, sizeof(key));
	    snprintf(cmd, sizeof(cmd), "syscfg get afc-provision-%s", key);
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
	    ret = _syscmd(cmd, value, sizeof(value));
	    if ((ret == 0) && (strlen(value) == 0)) 
	    {
		return RETURN_ERR;
	    }

	    snprintf(cmd, sizeof(cmd), "echo %s | sed -n '/^[0-9]\\+$/p'", value);
	    ret = _syscmd(cmd, val, sizeof(val));
	    if ((ret == 0) && (strlen(val) == 0)) {
		snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_STR "\\,,g' %s", key, key, value, conf_file);
	    } 
	    else {
		snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_INT "\\,,g' %s", key, key, val, conf_file);
	    }

	    system(cmd);
	}
	snprintf(cmd, sizeof(cmd), "sed -i ':a;N;$!ba;s/,\\n}/\\n}/g' %s", conf_file);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"/etc/pairing/provision.init start");
	system(cmd);

	//syscfg read pairing
	snprintf(conf_file,sizeof(conf_file), "/etc/pairing/pairing_config.json");
	for ( i = 0; i < sizeof(qca_AFC_Provision_Configuration_Params_t)/sizeof(qca_AFC_Provision_Configuration_Params_t[0]); i++)
	{
	    memset(cmd, 0, sizeof(cmd));
	    strlcpy(key, qca_AFC_Pairing_Configuration_Params_t[i].afc_pairing_param, sizeof(key));
	    snprintf(cmd, sizeof(cmd), "syscfg get afc-pairing-%s", key);
	    wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
	    ret = _syscmd(cmd, value, sizeof(value));
	    if ((ret == 0) && (strlen(value) == 0))
	    {
		return RETURN_ERR;
	    }

	    snprintf(cmd, sizeof(cmd), "echo %s | sed -n '/^[0-9]\\+$/p'", value);
	    ret = _syscmd(cmd, val, sizeof(val));
	    if ((ret == 0) && (strlen(val) == 0)) {
	        snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_STR "\\,,g' %s", key, key, value, conf_file);
	    } else {
	    	snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_INT "\\,,g' %s", key, key, val, conf_file);
	    }

	    system(cmd);
	}

	snprintf(cmd, sizeof(cmd), "sed -i ':a;N;$!ba;s/,\\n}/\\n}/g' %s", conf_file);
	system(cmd);

	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd,sizeof(cmd),"/etc/pairing/pairing.init start");
	system(cmd);

	qca_wifiStartAFC();
    } else if (afc_module_loaded == 0) {
        return;
    }
    return;
}

int qca_wifisetAFCEnable(int enable)
{
        char cmd[MAX_CMD_SIZE]={'\0'};
        char buf[MAX_BUF_SIZE]={'\0'};
        int ret = 0, afc_module_loaded = 0;
        int i = 0;

	//check if already AFC module is loaded and up.
	//init 
	//if AFC module loaded
	// - update regdomain
	// - start afc bin
	//if AFC module not loaded
	// - simply return
	//at runtime
	// - AFC module not loaded and enable = 1
	//   - update ini conf and reload through pandm
	// - AFC module not loaded and enable = 0
	//   - update ini conf and reload through pandm
	// - AFC module loaded already and enable = 1
	//   - restart afc bin
	// - AFC module loaded already and enable = 0
	//   - update ini conf and reload through pandm

        qca_wifigetAFCModuleisUp(&afc_module_loaded);

        if (afc_module_loaded == 1) { //already loaded
	    wifi_hal_dbg_print(WIFI_HAL_INFO,"## module is up !! \n");
	    if ((enable == 1 && g_afc_config.afc_config_changed == 1)) {
		    wifi_hal_dbg_print(WIFI_HAL_INFO,"case 1: start bin only \n");
		    qca_wifiStartAFC(); //to restart bin only
		    g_afc_config.afc_config_changed = 0;
		    return 1;
	    } else if (enable == 0) {
		    wifi_hal_dbg_print(WIFI_HAL_INFO,"case 2: make module down \n");
		    qca_wifisetAFCModuledown();//disable AFC module
		    return 2;	//ipc reload
	    }
        }
        else if (afc_module_loaded == 0 ) { //not loaded
	    wifi_hal_dbg_print(WIFI_HAL_INFO,"## module is not up !! \n");
	    if ((enable == 1)) {
		    wifi_hal_dbg_print(WIFI_HAL_INFO,"case 3: make module up \n");
		    qca_wifisetAFCModuleup();
		    return 2;	//ipc reload
	    } else if (enable == 0) {
		    wifi_hal_dbg_print(WIFI_HAL_INFO,"case 4: nothin \n");
		    return 1;
	    }
        }
}

void qca_wifisetAFCServerConfiguration(char *params)
{
    wifi_hal_dbg_print(WIFI_HAL_INFO,"inside QCA_AFC_SERVER_CONFIG: params %s\n\t", params);
    char *context = NULL, *key_value = NULL, cmd[256] = {0};
    char *key = NULL, *value = NULL;
    char conf_file[] = "/etc/afc/afc-ipq.conf";
    char buf[MAX_BUF_SIZE] = {0};
    int i = 0, ret = 0 ;

    while (strlen(params)!= 0) {
        key_value=strtok_r(params,",",&context);
        key=strtok_r(key_value,"=",&value);
        wifi_hal_dbg_print(WIFI_HAL_DBG,"key : %s value:%s\n\t", key, value);
        for ( i = 0; i < sizeof(qca_AFC_Server_Configuration_Params_t)/sizeof(qca_AFC_Server_Configuration_Params_t[0]); i++)
        {
            if (strcmp(key, qca_AFC_Server_Configuration_Params_t[i].afc_server_param) == 0) {
                snprintf(cmd, sizeof(cmd), "sed -i -e 's,^%s.*=.*,%s = %s,' -e t -e '$a\\\n%s = %s' %s", key, key, value, key, value, conf_file);
                system(cmd);

                //syscfg write
                memset(cmd, 0, sizeof(cmd));
                snprintf(cmd, sizeof(cmd), "syscfg set afc-server-%s %s", key, value);
                wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
                ret = _syscmd(cmd, buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                    return RETURN_ERR;
                }
                ret = _syscmd("syscfg commit", buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                    return RETURN_ERR;
                }
                g_afc_config.afc_config_changed = 1;
            }
        }
        params=context;
    }
    return RETURN_OK;
}

INT qca_wifisetAFCDAEMONServerConfiguration(char *params)
{
    wifi_hal_dbg_print(WIFI_HAL_INFO,"inside QCA_AFC_DAEMON_SERVER_CONFIG: params %s\n\t", params);
    char *context = NULL, *key_value = NULL, cmd[256] = {0};
    char *key = NULL, *value = NULL;
    char conf_file[] = "/etc/qca-afc-daemon/qca-afc-daemon-ipq.conf";
    char buf[MAX_BUF_SIZE] = {0};
    int i = 0, ret = 0 ;

    while (strlen(params)!= 0) 
    {
        key_value=strtok_r(params,",",&context);
        key=strtok_r(key_value,"=",&value);
        wifi_hal_dbg_print(WIFI_HAL_DBG,"key : %s value:%s\n\t", key, value);
        for ( i = 0; i < sizeof(qca_AFC_DAEMON_Server_Configuration_Params_t)/sizeof(qca_AFC_DAEMON_Server_Configuration_Params_t[0]); i++)
        {
            if (strcmp(key, qca_AFC_DAEMON_Server_Configuration_Params_t[i].afc_daemon_server_param) == 0) {
            	snprintf(cmd, sizeof(cmd), "sed -i -e 's,^%s.*=.*,%s = %s,' -e t -e '$a\\\n%s = %s' %s", key, key, value, key, value, conf_file);
                system(cmd);

		//syscfg write
                memset(cmd, 0, sizeof(cmd));
                snprintf(cmd, sizeof(cmd), "syscfg set afc-daemon-server-%s %s", key, value);
                wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
                ret = _syscmd(cmd, buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                    return RETURN_ERR;
                }
                ret = _syscmd("syscfg commit", buf, sizeof(buf));
                if ((ret != 0) && (strlen(buf) == 0))
                {
                    return RETURN_ERR;
                }
                g_afc_config.afc_config_changed = 1;
            }
        }
        params=context;
    }
    return RETURN_OK;
}

INT qca_wifisetAFCProvisionConfiguration(char *params)
{
    wifi_hal_dbg_print(WIFI_HAL_INFO,"inside QCA_AFC_PROVISION_CONFIG: params %s\n\t", params);
    char *context = NULL, *key_value = NULL, cmd[256] = {0};
    char *key = NULL, *value = NULL;
    char conf_file[] = "/etc/pairing/provision_config.json";
    char buf[MAX_BUF_SIZE] = {0};
    int i = 0, ret = 0;
    char val[256] = {0};

    while (strlen(params)!= 0) 
    {
	key_value=strtok_r(params,",",&context);
	key=strtok_r(key_value,"=",&value);
	wifi_hal_dbg_print(WIFI_HAL_DBG,"key : %s value:%s\n\t", key, value);
	for ( i = 0; i < sizeof(qca_AFC_Provision_Configuration_Params_t)/sizeof(qca_AFC_Provision_Configuration_Params_t[0]); i++)
	{
	    if (strcmp(key, qca_AFC_Provision_Configuration_Params_t[i].afc_provision_param) == 0) {
		snprintf(cmd, sizeof(cmd), "echo %s | sed -n '/^[0-9]\\+$/p'", value);
		ret = _syscmd(cmd, val, sizeof(val));
		if ((ret == 0) && (strlen(val) == 0))
		{
		    snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_STR "\\,,g' %s", key, key, value, conf_file);
		} 
		else 
		{
		    snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_INT "\\,,g' %s", key, key, val, conf_file);
		}
		system(cmd);

		//syscfg write
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "syscfg set afc-provision-%s %s", key, value);
		wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
		ret = _syscmd(cmd, buf, sizeof(buf));
		
		if ((ret != 0) && (strlen(buf) == 0))
		{
		    return RETURN_ERR;
		}
		ret = _syscmd("syscfg commit", buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
		    return RETURN_ERR;
		}
		g_afc_config.afc_config_changed = 1;
	    }
	}
	params=context;
    }
    snprintf(cmd, sizeof(cmd), "sed -i ':a;N;$!ba;s/,\\n}/\\n}/g' %s", conf_file);
    system(cmd);

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"/etc/pairing/provision.init start");
    system(cmd);

    return RETURN_OK;
}

INT qca_wifisetAFCPairingConfiguration(char *params)
{
    wifi_hal_dbg_print(WIFI_HAL_INFO,"inside QCA_AFC_PAIRING_CONFIG: params %s\n\t", params);
    char *context = NULL, *key_value = NULL, cmd[256] = {0};
    char *key = NULL, *value = NULL;
    char conf_file[] = "/etc/pairing/pairing_config.json";
    char buf[MAX_BUF_SIZE] = {0};
    int i = 0, ret = 0;
    char val[256] = {0};

    while (strlen(params)!= 0)
    {
	key_value=strtok_r(params,",",&context);
	key=strtok_r(key_value,"=",&value);
	wifi_hal_dbg_print(WIFI_HAL_DBG,"key : %s value:%s\n\t", key, value);

	for ( i = 0; i < sizeof(qca_AFC_Pairing_Configuration_Params_t)/sizeof(qca_AFC_Pairing_Configuration_Params_t[0]); i++)
	{
	    if (strcmp(key, qca_AFC_Pairing_Configuration_Params_t[i].afc_pairing_param) == 0)
	    {
		snprintf(cmd, sizeof(cmd), "echo %s | sed -n '/^[0-9]\\+$/p'", value);
		ret = _syscmd(cmd, val, sizeof(val));

		if ((ret == 0) && (strlen(val) == 0))
		{
		    snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_STR "\\,,g' %s", key, key, value, conf_file);
		} 
		else 
		{
		    snprintf(cmd, sizeof(cmd), "sed -i 's,\"%s\".*\:.*,\"%s\" \: " VALUE_INT "\\,,g' %s", key, key, val, conf_file);
		}
		system(cmd);

		//syscfg write
		memset(cmd, 0, sizeof(cmd));
		snprintf(cmd, sizeof(cmd), "syscfg set afc-pairing-%s %s", key, value);
		wifi_hal_dbg_print(WIFI_HAL_DBG,"## %s cmd %s \n", __func__, cmd);
		ret = _syscmd(cmd, buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
		    return RETURN_ERR;
		}

		ret = _syscmd("syscfg commit", buf, sizeof(buf));
		if ((ret != 0) && (strlen(buf) == 0))
		{
		    return RETURN_ERR;
		}

		g_afc_config.afc_config_changed = 1;
	    }
	}
	params=context;
    }

    snprintf(cmd, sizeof(cmd), "sed -i ':a;N;$!ba;s/,\\n}/\\n}/g' %s", conf_file);
    system(cmd);

    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd,sizeof(cmd),"/etc/pairing/pairing.init start");
    system(cmd);

    return RETURN_OK;
}

int qca_wifiSetAFCConfig(char *buff)
{
    int vap_id[3] = {'\0'};
    char temp[256] = {0};
    char mlo_ssid[256] = {0};
    int i = 0;
    unsigned char flag = 0;
    unsigned int id = 0;
    unsigned int afc_enable = 0;
    wifi_hal_dbg_print(WIFI_HAL_DBG,"buff %s \n", buff);
    char *out_context = NULL;
    char *int_context = NULL;
    char *out_token = strtok_r(buff," ",&out_context);
    char *int_token = NULL;
    int AFC_PARAM = -1, configure_afc_enable = -1;
    char buf[MAX_CMD_SIZE] = {0};
    char cmd[MAX_BUF_SIZE] = {0};
    int value = 0;

    QCA_AFC_CONFIG afc_config = {0};
    while (out_token != NULL) {
        //		printf("before \n#int_context %s int_toekn %s \n #out_context %s out_token %s\n\t", int_context, int_token, out_context, out_token);
        int_token=strtok_r(out_token,":",&int_context);
        out_token=strtok_r(NULL," ",&out_context);
        //		printf("after \n#int_context %s int_toekn %s \n #out_context %s out_token %s\n\t", int_context, int_token, out_context, out_token);

        for (int i = 0; i < QCA_AFC_INVALID; i++) {
            if (strncmp(qca_AFC_PARAMS[i], int_token,
                        strlen(int_token) + 1) == 0) {
                AFC_PARAM = i;
                wifi_hal_dbg_print(WIFI_HAL_INFO,"[QC](%s) AFC_map[%d] = %s\n",__func__, AFC_PARAM, qca_AFC_PARAMS[AFC_PARAM]);
                switch (AFC_PARAM) {
                    case QCA_AFC_SERVER_TYPE:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_SERVER_TYPE: \n\t");
                        int_token=strtok_r(NULL,":",&int_context);
                        strlcpy(afc_config.afc_connection_type,int_token,sizeof(afc_config.afc_connection_type));
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"\tconnection type=%s\n",afc_config.afc_connection_type);
                        break;
                    case QCA_AFC_SERVER_CONFIG:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_SERVER_CONFIG: int token %s intcontext: %s\n\t", int_token, int_context);
                        qca_wifisetAFCServerConfiguration(int_context);
                        break;
                    case QCA_AFC_LOCATION_CONFIG:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_LOCATION_CONFIG: int token %s intcontext: %s\n\t",  int_token, int_context);
                        qca_wifisetAFCLocationConfiguration(int_context);
                        break;
		    case QCA_AFC_DAEMON_SERVER_CONFIG:
			wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_DAEMON_SERVER_CONFIG: int token %s intcontext: %s\n\t",  int_token, int_context);
			qca_wifisetAFCDAEMONServerConfiguration(int_context);
			break;
		    case QCA_AFC_PROVISION_CONFIG:
			wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_PROVISION_CONFIG: int token %s intcontext: %s\n\t",  int_token, int_context);
			qca_wifisetAFCProvisionConfiguration(int_context);
			break;
		    case QCA_AFC_PAIRING_CONFIG:
			wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_PAIRING_CONFIG: int token %s intcontext: %s\n\t",  int_token, int_context);
			qca_wifisetAFCPairingConfiguration(int_context);
			break;
                    case QCA_AFC_ENABLE:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_ENABLE: \n\t");
                        int_token=strtok_r(NULL,":",&int_context);
                        sscanf(int_token,"%d",&afc_config.afc_enable);
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"\tafc_enable=%d\n",afc_config.afc_enable);
                        configure_afc_enable=1;
                        break;
                    case QCA_AFC_DCS_RANDOM_CHANNEL_SEL_CONFIG:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_DCS_RANDOM_CHANNEL_SEL_CONFIG: \n\t");
                        int_token=strtok_r(NULL,":",&int_context);
                        sscanf(int_token,"%d",&value);
                        memset(cmd, 0, sizeof(cmd));
                        snprintf(cmd, sizeof(cmd), "syscfg set afc-dcs_afc_chan_sel_config %d", value);
                        wifi_hal_dbg_print(WIFI_HAL_INFO,"## %s cmd %s \n", __func__, cmd);
                        _syscmd(cmd, buf, sizeof(buf));
                        _syscmd("syscfg commit", buf, sizeof(buf));

                        wifi_hal_dbg_print(WIFI_HAL_INFO,"\tafc_dcs_config=%d\n",value);
                        configure_afc_enable=1;
                        break;
                    case QCA_AFC_DCS_RANDOM_CHANNEL_SEL_ENABLE:
                        wifi_hal_dbg_print(WIFI_HAL_DBG,"inside QCA_AFC_DCS_RANDOM_CHANNEL_SEL_ENABLE: \n\t");
                        int_token=strtok_r(NULL,":",&int_context);
                        sscanf(int_token,"%d",&value);
                        memset(cmd, 0, sizeof(cmd));
                        snprintf(cmd, sizeof(cmd), "syscfg set afc-dcs_afc_random_chan_en %d", value);
                        wifi_hal_dbg_print(WIFI_HAL_INFO,"## %s cmd %s \n", __func__, cmd);
                        _syscmd(cmd, buf, sizeof(buf));
                        _syscmd("syscfg commit", buf, sizeof(buf));

                        wifi_hal_dbg_print(WIFI_HAL_INFO,"\tafc_dcs_random_chan_en=%d\n",value);
                        configure_afc_enable=1;
                        break;

                    case QCA_AFC_INVALID:
                        break;
                    default:
                        break;
                }
                break;
            }
        }
    }
    if (configure_afc_enable == 1)
    {
        int ret = -1;
        wifi_hal_dbg_print(WIFI_HAL_DBG,"[QC] calling qca_wifisetAFCEnable \n");
        return qca_wifisetAFCEnable(afc_config.afc_enable);

    }

    return 1;
}

#ifndef _PLATFORM_IPQ807x
void set_mlogrp_name(int radioIndex, char* grpname) {

      char buf[MAX_CMD_SIZE] = {0};
      char cmd[MAX_BUF_SIZE] = {0};
      snprintf(cmd,sizeof(cmd),"syscfg get mlo_%d_grp_names",radioIndex);
      _syscmd(cmd, buf, sizeof(buf));
      buf[strcspn(buf, "\n")] = '\0';
      if (strlen(buf) != 0) {
          if (strstr(buf, grpname) != NULL) {
              return ;
          }
          strlcat(buf," ",sizeof(buf));
          strlcat(buf,grpname,sizeof(buf));

          snprintf(cmd,sizeof(cmd),"syscfg set mlo_%d_grp_names \"%s\" ",radioIndex, buf);
          _syscmd(cmd, buf, sizeof(buf));
      }
      else{
          snprintf(cmd,sizeof(cmd),"syscfg set mlo_%d_grp_names %s ",radioIndex, grpname);
          _syscmd(cmd, buf, sizeof(buf));
      }
 }

void set_mlo_vap_id (int count, int *vap_arr, char *grp_name) {

      char temp [256] = {0};
      char buf [MAX_CMD_SIZE] = {0};
      char cmd [MAX_BUF_SIZE] = {0};
      int i = 0;

      for (i = 0; i < count; i++) {

          snprintf(temp, sizeof(temp), "%d", *(vap_arr+i));
          strlcat(buf,temp,sizeof(buf));

          if (i != count-1){
              strlcat(buf," ",sizeof(buf));
          }
      }
      snprintf(cmd,sizeof(cmd),"syscfg set mlo-%s-vap_ids \"%s\" ",grp_name,buf);
      _syscmd(cmd, buf, sizeof(buf));

}

 void del_mlo_grp (char *mlo_grp) {
       char temp[256] = {0};
       char buf[MAX_CMD_SIZE] = {0};
       char cmd[MAX_BUF_SIZE] = {0};
       char mlo_buf[MAX_CMD_SIZE] = {0};

       snprintf(cmd,sizeof(cmd),"syscfg get mlo_grp_names");
       _syscmd(cmd, mlo_buf, sizeof(buf));
       mlo_buf[strcspn(mlo_buf, "\n")] = '\0';
       char *out_context = NULL;
       char *out_token = strtok_r(mlo_buf," ",&out_context);
       char vap_ids[10] = {0}; char mlo_ssid[128] = {0};
       while (out_token != NULL) {
       if(strncmp(out_token, mlo_grp, strlen(mlo_grp)+1) == 0 ) {
           out_token=strtok_r(NULL," ",&out_context);
           continue;
       }
       else if (strncmp(out_token, mlo_grp, strlen(mlo_grp)+1) != 0) {
          strlcat(temp,out_token,sizeof(temp));
          strlcat(temp," ",sizeof(temp));
              out_token=strtok_r(NULL," ",&out_context);
       }
       }

       if (strlen(temp) != 0) {
               snprintf(cmd,sizeof(cmd),"syscfg set mlo_grp_names \"%s\" ",temp);
               _syscmd(cmd, buf, sizeof(buf));
       }
       else {
           snprintf(cmd,sizeof(cmd),"syscfg unset mlo_grp_names");
           _syscmd(cmd, buf, sizeof(buf));

       }
       snprintf(cmd,sizeof(cmd),"syscfg unset mlo-%s-mac",mlo_grp);
       _syscmd(cmd, buf, sizeof(buf));
       snprintf(cmd,sizeof(cmd),"syscfg unset mlo-%s-ssid",mlo_grp);
       _syscmd(cmd, buf, sizeof(buf));
       snprintf(cmd,sizeof(cmd),"syscfg unset mlo-%s-vap_ids",mlo_grp);
       _syscmd(cmd, buf, sizeof(buf));
 }

INT qca_wifi_setAdvanceMLOConfiguration(char* option, char *vap_index, char *ssid) 
{
	char cmd[MAX_CMD_SIZE]={'\0'};
    char buf[MAX_BUF_SIZE]={'\0'};
	char mlostr[256] = {'\0'};
	char mld_link_macs [256] = {'\0'}; char mld_link_ids [10] = {'\0'};
	unsigned int param_count = 0;
	wifi_mlo_info_t mlo_info;
	
	unsigned char del_ML = 0;
    unsigned int id = 0;
	char mlogrp_name[256] = {0};
	char mlo_macaddr[256] = {0};
	int vap_id[3] = {0};
	char mlo_ssid[256] = {0};
	unsigned int mlo_disable = 0;
	unsigned int mlo_enable = 0;
	char *out_context = NULL;
	char *int_context = NULL;
    char *out_token = strtok_r(option," ",&out_context);
	char *int_token = NULL;
	int count = 0, ret = 0;
	int MLO_PARAM = -1;
	while (out_token != NULL) {
		int_token=strtok_r(out_token,":",&int_context);
		out_token=strtok_r(NULL," ",&out_context);

        for (int i = 0; i < QCA_MLO_INVALID; i++) {
              if (strncmp(MLO_map[i], int_token, strlen(int_token) + 1) == 0) {
                        MLO_PARAM = i;
			      switch (MLO_PARAM) {
			
				  case QCA_MLOGRP_NAME:
					  int_token=strtok_r(NULL,":",&int_context);
					  strlcpy(mlogrp_name,int_token,sizeof(mlogrp_name));
					  break;
				  case QCA_MLOVAP_ID:
					  int_token=strtok_r(NULL,":",&int_context);
					  strlcpy(mlostr,int_token,sizeof(mlostr));
					  break;
				  case QCA_MLO_SSID:
                      			  int_token=strtok_r(NULL,":",&int_context);
					  strlcpy(mlo_ssid,int_token,sizeof(mlo_ssid));
					  break;
				  case QCA_MLO_MACADDR:
					  int_token=strtok_r(NULL," ",&int_context);
					  strlcpy(mlo_macaddr,int_token,sizeof(mlo_macaddr));
					  break;
				  case QCA_MLO_ENABLE:
                      			  int_token=strtok_r(NULL,":",&int_context);
					  sscanf(int_token,"%d",&mlo_enable);
					  break;
				  case QCA_MLO_DISABLE:
                      			  int_token=strtok_r(NULL,":",&int_context);
					  sscanf(int_token,"%d",&mlo_disable);
					  break;
				  default:
					  wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Invalid  MLO parameter \n", __func__,  __LINE__);
					  return RETURN_ERR;
					  break;
			      }
               break;
            }
        }
	}
	if (strlen(mlogrp_name) == 0 ) {
		wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d NO MLO grp given \n", __func__,  __LINE__);
		return RETURN_ERR;
	}

       if (strlen(mlo_macaddr) == 0 || strlen(mlo_macaddr) > 17) {
	    wifi_hal_dbg_print(WIFI_HAL_ERR, "%s:%d Invalid MLO MAC address given \n", __func__,  __LINE__);
	    return RETURN_ERR;
	}
  
/* 
 * Disable ALL MLO VAPS and recreate them if no VAP id's were provided. 
 * If not disable only the specific VAPS and their hostapd files
 */

	if (mlo_disable == 1) {
	      wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d Disable MLO \n", __func__,  __LINE__);
	      if(count == 0) {
	           wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d Disable ALL MLO VAPS \n", __func__,  __LINE__);
	           snprintf(cmd,sizeof(cmd),"cat /sys/class/net/%s/bonding/slaves",mlogrp_name);
	           _syscmd(cmd, buf, sizeof(buf));
	           out_token = strtok_r(buf," ",&out_context);

               while(out_token != NULL) {
	       	       if (sscanf(out_token,"ath%d",&id)) {
	       		      vap_id[count]=id;
	       		      count++;
	       	  	   }
	       	  	   out_token = strtok_r(NULL," ",&out_context);
               }
	           del_ML = 1;
	      }
	      for (int i = 0; i<count; i++) {
	      	     snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw REMOVE %s%d",AP_PREFIX,vap_id[i]);
	       	     _syscmd(cmd, buf, sizeof(buf));
	       	     snprintf(cmd,sizeof(cmd),"ifconfig %s%d down",AP_PREFIX,vap_id[i]);
	       	     _syscmd(cmd, buf, sizeof(buf));
	       	     snprintf(cmd,sizeof(cmd),"iw %s%d del",AP_PREFIX,vap_id[i]);
	       	     _syscmd(cmd, buf, sizeof(buf));
	       	     snprintf(cmd,sizeof(cmd),"wlanconfig %s%d create wlandev %s%d  wlanmode ap ppe_vp ds -cfg80211",RADIO_PREFIX,findradio(vap_id[i]),AP_PREFIX,vap_id[i]);
	       	     _syscmd(cmd, buf, sizeof(buf));
	       	     snprintf(cmd,sizeof(cmd),"iw dev %s%d interface add %s%d type %s",RADIO_PREFIX,findradio(vap_id[i]),AP_PREFIX,vap_id[i],AP_MODE);
	       	     _syscmd(cmd, buf, sizeof(buf));
                     snprintf(cmd, sizeof(cmd), "sed -i '/mld_link_macs/d' /nvram/hostapd%d.conf",vap_id[i]);
                     system(cmd);
                     snprintf(cmd, sizeof(cmd), "sed -i '/mld_link_ids/d' /nvram/hostapd%d.conf",vap_id[i]);
                     system(cmd);
                     snprintf(cmd, sizeof(cmd), "sed -i '/mld_mac_addr/d' /nvram/hostapd%d.conf",vap_id[i]);
                     system(cmd);
	       	     snprintf(cmd,sizeof(cmd),"wpa_cli -g /var/run/hostapd/global raw ADD bss_config=%s%d:/nvram/hostapd%d.conf",AP_PREFIX,vap_id[i],vap_id[i]);
	       	     _syscmd(cmd, buf, sizeof(buf));
#ifndef _PLATFORM_IPQ807x
	             if ((findradio(vap_id[i]) == wifi_radios.index_6g)) {
	                     qca_reload6G();
 	             }
#endif
	      }
	      if (del_ML) {
		      wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d deleting MLO interface:%s  \n", __func__,  __LINE__,mlogrp_name);
	          snprintf(cmd,sizeof(cmd), "iw dev %s del",mlogrp_name);
	          _syscmd(cmd, buf, sizeof(buf));

		      del_mlo_grp(mlogrp_name);
		      wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d Exiting  \n", __func__,  __LINE__);
	          return RETURN_OK; 
	       }
	       else {
	           wifi_hal_dbg_print(WIFI_HAL_INFO, "%s:%d Updating new config to hostapd\n", __func__,  __LINE__);
	       	   count = 0;
	       	   snprintf(cmd,sizeof(cmd),"cat /sys/class/net/%s/bonding/slaves",mlogrp_name);
	       	   _syscmd(cmd, buf, sizeof(buf));
	       	   out_token = strtok_r(buf," ",&out_context);
	       	   while(out_token != NULL) {
	       		   if (sscanf(out_token,"ath%d",&id)) {
	       			   vap_id[count]=id;
	       			   count++;
	       		   }
	       		   out_token = strtok_r(NULL," ",&out_context);
	       	   }

		       set_mlo_vap_id(count,vap_id,mlogrp_name);
	       	   for (int i = 0; i<count; i++) {
	               	   snprintf(cmd,sizeof(cmd),"ifconfig %s%d | grep HWaddr | awk '{print $NF}'",AP_PREFIX,vap_id[i]);
               		   _syscmd(cmd, buf, sizeof(buf));
	 	               buf[strcspn(buf, "\n")] = '\0';
			   if ((wifi_radios.index_2g == findradio(vap_id[i]))){
				   strlcat(mld_link_macs,buf,sizeof(mld_link_macs));
               			   strlcat(mld_link_ids,"0 ",sizeof(mld_link_ids));
			           } else if ((wifi_radios.index_5g == findradio(vap_id[i]))) {
               			   strlcat(mld_link_macs,buf,sizeof(mld_link_macs));
               			   strlcat(mld_link_ids,"2 ",sizeof(mld_link_ids));
			   } else if ((wifi_radios.index_6g == findradio(vap_id[i]))) {
				   strlcat(mld_link_macs,buf,sizeof(mld_link_macs));
				            strlcat(mld_link_ids,"1 ",sizeof(mld_link_ids));
               		   }
               		   strlcat(mld_link_macs," ",sizeof(mld_link_macs));
	       	   }
	           mld_link_ids[strlen(mld_link_ids) - 1] = '\0';
	           mld_link_macs[strlen(mld_link_macs) - 1] = '\0';
   
	       	   snprintf(cmd,sizeof(cmd),"cat /sys/class/net/%s/address",mlogrp_name);
	       	   _syscmd(cmd, buf, sizeof(buf));
	       	   buf[strcspn(buf, "\n")] = '\0';
	       	   strlcpy(mlo_macaddr,buf,sizeof(mlo_macaddr));
	       }
	}

/* Create MLO interface with the given VAP ID's */
	else {
		if (strlen(mlo_ssid) != 0 ) {
			snprintf(cmd, sizeof(cmd),"syscfg set mlo-%s-ssid %s",mlogrp_name,mlo_ssid);
			_syscmd(cmd, buf, sizeof(buf));
		}
		else {
			return RETURN_ERR;
		}
		strlcpy(mlo_info.mld_name,mlogrp_name,sizeof(mlogrp_name));
		strlcpy(mlo_info.vap_id,mlostr,sizeof(mlostr));
		strlcpy(vap_index, mlostr, sizeof(mlostr));
		strlcpy(mlo_info.mlo_ssid,mlo_ssid,sizeof(mlo_ssid));
		strlcpy(ssid, mlo_ssid, sizeof(mlo_ssid));
		strlcpy(mlo_info.mld_mac,mlo_macaddr,sizeof(mlo_macaddr));
		ret = qca_ProcessMLO(MULTI_LINK_MLO, &mlo_info, MLO_ENABLE, NULL);
		if(ret == RETURN_ERR)
		{
		    wifi_hal_dbg_print(WIFI_HAL_DBG,"%s:%d Error in qca_ProcessMLO",__func__, __LINE__);
		    return RETURN_ERR;
		}
	}

	return RETURN_OK;
}
#endif	

INT qca_wifi_setAdvanceDFSConfiguration(int radioIndex, char *buff)
{

	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int get_value;
	char feature_name[20];
	char *token;
	char *context = NULL;
	int set_Value,set_Value1;
	sscanf(buff,"rolling_cac:%d,rolling_cac_freq:%d",&set_Value,&set_Value1);
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,radioIndex);
	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	token = strtok_r(buff,":",&context);
	snprintf(buf, sizeof(buf),"%s%d", RADIO_PREFIX, radioIndex);
	for(int i = 0; i < sizeof(adv_dfs_options)/sizeof(adv_dfs_options[0]); i++)
	{
		memset(feature_name,0,sizeof(feature_name));
		sscanf(token,"%s",feature_name);
		token = strtok_r(NULL,",",&context);
		token = strtok_r(NULL,":",&context);
		if(strcmp(feature_name, adv_dfs_options[i].param_name) == 0)
		{
			switch(adv_dfs_options[i].type)
			{
				case QCA_DFS_RCAC_ENABLE:
					if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_ROLLING_CAC_ENABLE ,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION,QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&set_Value, sizeof(set_Value))) < 0) {
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  set_dfsenable:value : %d failed \n", __func__, __LINE__,  set_Value);
						return RETURN_ERR;
					}
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  set_dfsenable:value : %d Success \n", __func__, __LINE__, set_Value);
					break;
				case QCA_DFS_RCAC_FREQUENCY:
					if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf, OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_CONFIGURE_RCAC_FREQ ,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION,QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&set_Value1, sizeof(set_Value1))) < 0) {
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  get_dfsenable:value : %d failed \n", __func__, __LINE__, set_Value1);
						return RETURN_ERR;
					}
					break;
				default :
					wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d : default switch case ",__func__, __LINE__);
					break;

			}
		}

	}
	return RETURN_OK;
}

INT qca_wifi_setApWmmParams(INT apIndex, char *buff)
{
#if 0
	char cmd[MAX_CMD_SIZE] = {0};
	char buf[MAX_BUF_SIZE] = {0};
	int ret = 0;
	int rts,ac,aggrsize_scaling,min_kbps;
	sscanf(buff,"ac:%d,RTS:%d,aggr_scaling:%d,min_mbps:%d",&ac,&rts,&aggrsize_scaling,&min_kbps);
	if((ac < 0 || ac > 3 ) || (aggrsize_scaling < 0 || aggrsize_scaling > 4 ) || ( rts < 0 || rts > 1) || ( min_kbps < 0 || min_kbps > 250 ))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Value \n");
		return RETURN_ERR;
	}
	unsigned int value[4] = {rts,ac,aggrsize_scaling,min_kbps};
	if(!isValidAPIndex(apIndex))
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
		return RETURN_ERR;
	}
	snprintf(cmd,sizeof(cmd), "%s%d", AP_PREFIX, apIndex);

	if(ret = (send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, cmd,0,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION,QCA_NL80211_VENDORSUBCMD_AC_PARAMS,&value[0],value[2])) < 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_ERR,"Failed to set acparam value \n");
		return RETURN_ERR;
	}
	wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK Exiting %s\n", __FUNCTION__);
	return RETURN_OK;
#endif
        char cmd[MAX_CMD_SIZE] = {0};
        char buf[MAX_BUF_SIZE] = {0};
        int ret = 0;
        int ac;
        sscanf(buff,"ac:%d",&ac);

        if(ac < 0 || ac > 3 )
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Value \n");
                return RETURN_ERR;
        }

        if(!isValidAPIndex(apIndex))
        {
                wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid AP Index value \n");
                return RETURN_ERR;
        }
        snprintf(cmd, sizeof(cmd),"cfg80211tool %s%d set_dscp_ovride 1", AP_PREFIX, apIndex);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret != 0)
        {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }

        memset(cmd, 0, sizeof(cmd));
        memset(buf, 0, sizeof(buf));

        snprintf(cmd, sizeof(cmd), "cfg80211tool %s%d vappriority %d",AP_PREFIX, apIndex, ac);
        ret = _syscmd(cmd, buf, sizeof(buf));
        if (ret != 0)
        {
            wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
            return RETURN_ERR;
        }


        wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_OK Exiting %s\n", __FUNCTION__);
        return RETURN_OK;


}

#ifndef _PLATFORM_IPQ807x
INT qca_wifi_11be_Preamble_puncturing(INT radioIndex, char *buff)
{
	char buf[MAX_BUF_SIZE] = {0};
	char cmd[MAX_CMD_SIZE] = {0};
	int ret = 0;
	char buf1[MAX_BUF_SIZE] = {0};
	int ath;
	char feature_name[20];
	char *token;
	char *context = NULL;
	int set_Value,value,apIndex,set_Value2,i,flag = 0;
	char set_Value1[10]={0};
	struct hostapd_params params;
	char conf_file[MAX_CONF_SIZE] = {0};
	/*
	 *  bitmaps mentioned below are supported by the driver but only few of them are available in this feature:
	 * 80MHz : {0x1, 0x2, 0x4, 0x8, 0x0}
	 * 160 Mhz: {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x03, 0x0C, 0x30, 0xC0, 0x0};
	 * 320 Mhz: {0x0003, 0x000C, 0x0030, 0x00C0, 0x0300, 0x0C00, 0x3000, 0xC000, 0x000F, 0x00F0,0x0F00, 0xF000, 0xF003, 0xF00C, 0xF030, 0xF0C0, 0xF300, 0xFC00, 0x003F, 0x00CF,0x030F, 0x0C0F, 0x300F, 0xC00F, 0x0};
	 */
	unsigned int puncture_pattern_80[]={0x2, 0x4, 0x8};
	unsigned int puncture_pattern_160[] = {0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x0C, 0x30, 0xC0};
	unsigned int puncture_pattern_320[] = {0x0003, 0x000C, 0x0030, 0x00C0, 0x0C00, 0x3000, 0xC000, 0x000F, 0x00F0,0xF000, 0xF003, 0xF00C, 0xF030, 0xF0C0, 0xFC00, 0x003F, 0x00CF,0x0C0F, 0x300F, 0xC00F};
	sscanf(buff,"puncture_strict:%d,get_bitmap:0,punct_bitmap:%s",&set_Value,&set_Value1);
	set_Value2 = (int)strtol(set_Value1, NULL, 16);
	wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d:%d\n",__func__, __LINE__,radioIndex);
	params.name = "punct_bitmap";
	params.value = set_Value1;
	radioIndex = qca_getRadioIndexFromRDKIndex(radioIndex);

	if(radioIndex == RETURN_ERR)
	{
		return RETURN_ERR;
	}
	if(radioIndex == QCA_5G_RADIO)
		ath = PRI_5G;
	else if(radioIndex == QCA_6G_RADIO)
		ath = PRI_6G;
	snprintf(cmd,sizeof(cmd),"cfg80211tool %s%d get_mode | cut -d \":\" -f2", AP_PREFIX, ath);
	ret = _syscmd(cmd, buf1, sizeof(buf));
	if (ret != 0)
	{
		wifi_hal_dbg_print(WIFI_HAL_DBG,"RETURN_ERR, Exiting %s:%d\n",__func__, __LINE__);
		return RETURN_ERR;
	}
	token = strtok_r(buff,":",&context);
	snprintf(buf, sizeof(buf),"%s%d", RADIO_PREFIX, radioIndex);
	for(int j = 0; j < sizeof(preamble_puncturing_options)/sizeof(preamble_puncturing_options[0]); j++)
	{
		memset(feature_name,0,sizeof(feature_name));
		sscanf(token,"%s",feature_name);
		token = strtok_r(NULL,",",&context);
		token = strtok_r(NULL,":",&context);
		if(strcmp(feature_name, preamble_puncturing_options[j].param_name) == 0)
		{
			switch(preamble_puncturing_options[j].type)
			{
				case QCA_PREAMBLE_PUNCTURE_STRICT_ENABLE:
					if((ret = send_command_set_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf,OL_ATH_PARAM_SHIFT | OL_ATH_PARAM_STRICT_PUNCTURING ,QCA_NL80211_VENDOR_SUBCMD_SET_WIFI_CONFIGURATION,QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&set_Value, sizeof(set_Value))) < 0) {
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  Puncture_strict : value : %d failed \n", __func__, __LINE__,  set_Value);
						return RETURN_ERR;
					}
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  Puncture_strict :value : %d Success \n", __func__, __LINE__, set_Value);
					break;
				case  QCA_PREAMBLE_PUNCTURE_SET_BITMAP:
					if (strstr(buf1, "11AEHT80") != NULL)
					{
						for(i=0;i<sizeof(puncture_pattern_80)/sizeof(puncture_pattern_80[0]);i++)
						{
							if(set_Value2 == puncture_pattern_80[i])
								flag = 1;
						}
					}
					else if(strstr(buf1, "11AEHT160") != NULL)
					{
						for(i=0;i<sizeof(puncture_pattern_160)/sizeof(puncture_pattern_160[0]);i++)
						{
							if(set_Value2 == puncture_pattern_160[i])
								flag = 1;
						}
					}
					else if(strstr(buf1, "11AEHT320")!=NULL)
					{
						for(i=0;i<sizeof(puncture_pattern_320)/sizeof(puncture_pattern_320[0]);i++)
						{
							if(set_Value2 == puncture_pattern_320[i])
								flag = 1;
						}
					}
					if(flag != 1)
					{
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%sInvalide Bitmap" , __FUNCTION__, AP_PREFIX);
						return RETURN_ERR;
					}
					if (radioIndex == wifi_radios.index_5g)
					{

						for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
						{
							wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d ", __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
							snprintf(conf_file, sizeof(conf_file), "%s%d.conf",HOSTAPD_AP_CONF, RADIO_VAPS_5G[apIndex]);
							if (access(conf_file, F_OK) != -1 )
							{
								wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file exits!!\n", __func__,
										conf_file);
								wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d before Write"
										, __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
								ret = qca_FileParamWrite(conf_file, &params, 1);
								if(ret == RETURN_ERR)
								{
									wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Interface %s%d Write Failed"
											, __FUNCTION__, AP_PREFIX, RADIO_VAPS_5G[apIndex]);
									return RETURN_ERR;
								}
								ret=qca_hostapdRaw_Rem_Add(RADIO_VAPS_5G[apIndex]);
								if(ret == RETURN_ERR)
								{
									return RETURN_ERR;
								}
								ret = qca_setMLOPartnerVAPEnable(RADIO_VAPS_5G[apIndex]);
								if(ret == RETURN_ERR)
									return RETURN_ERR;

							}
						}



					}
					else if (radioIndex == wifi_radios.index_6g)
					{

						for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
						{
							wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d "
									, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
							snprintf(conf_file, sizeof(conf_file), "%s%d.conf",
									HOSTAPD_AP_CONF, RADIO_VAPS_6G[apIndex]);
							if( access(conf_file, F_OK) != -1 )
							{
								wifi_hal_dbg_print(WIFI_HAL_DBG,"\n[%s]: %s file exits!!\n", __func__,
										conf_file);
								wifi_hal_dbg_print(WIFI_HAL_DBG,"%s Interface %s%d before write"
										, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
								ret = qca_FileParamWrite(conf_file, &params, 1);
								if(ret == RETURN_ERR)
								{
									wifi_hal_dbg_print(WIFI_HAL_ERR,"%s Interface %s%d Write failed"
											, __FUNCTION__, AP_PREFIX, RADIO_VAPS_6G[apIndex]);
									return RETURN_ERR;
								}
								ret=qca_hostapdRaw_Rem_Add(RADIO_VAPS_6G[apIndex]);
								if(ret == RETURN_ERR)
								{

									return RETURN_ERR;
								}
								ret = qca_setMLOPartnerVAPEnable(RADIO_VAPS_6G[apIndex]);
								if(ret == RETURN_ERR)
									return RETURN_ERR;
							}
						}
						for (apIndex = 0; apIndex < MAX_NUM_VAP_PER_RADIO; apIndex++)
						{
						    if(isValidAPIndex(RADIO_VAPS_6G[apIndex])) {
							    ret = qca_setMLOPartnerVAPEnable(RADIO_VAPS_6G[apIndex]);
						    	    if(ret == RETURN_ERR)
								    return RETURN_ERR;
						    }
						}
					}
					break;

				case QCA_PREAMBLE_PUNCTURE_GET_BITMAP:
					memset(buf,0,sizeof(buf));
					if(radioIndex == wifi_radios.index_6g)
						snprintf(buf, sizeof(buf),"%s%d", AP_PREFIX, 16);
					else if(radioIndex == wifi_radios.index_5g)
						snprintf(buf, sizeof(buf),"%s%d", AP_PREFIX, 1);

					if((ret = send_command_get_cfg80211(qca_nl_drv_ctx.g_cfg80211_ctx, buf,IEEE80211_PARAM_PUNCTURE_BITMAP ,QCA_NL80211_VENDOR_SUBCMD_GET_WIFI_CONFIGURATION,QCA_NL80211_VENDOR_SUBCMD_WIFI_PARAMS ,&value, sizeof(value))) < 0) {
						wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  Get_Bitmap:value : %x failed \n", __func__, __LINE__,  value);
						return RETURN_ERR;
					}
					wifi_hal_dbg_print(WIFI_HAL_ERR,"%s:%d  Get_Bitmap:value : %x Success \n", __func__, __LINE__, value);
					break;
				default :
					wifi_hal_dbg_print(WIFI_HAL_DBG,"Inside %s:%d : default switch case ",__func__, __LINE__);
					break;

			}
		}
	}
	return RETURN_OK;
}

#endif

INT qca_wifi_handle_adv_configs(char *buff, char *vap_id, char *ssid)
{
    int i = 0;
    int ret = 0;
    char feature_name[10] = {0};
    char interface_name[10] = {0};
    char option[256] = {0};
    char *context = NULL;
    int flag = 0;
    int index;
    bool wds_input = 0;
    char params [2048] = {0};
    strlcpy(params,buff,sizeof(params));

    char *token  = strtok_r(buff, "_", &context);
    char afc[2048] = {0};

    if(strstr(params,"afc") != NULL) {
        memcpy(afc,params,sizeof(params));
        //        wifi_hal_dbg_print(WIFI_HAL_DBG,"[QC] expect here feature_name = %s line=%d params: %s\n",feature_name,__LINE__, params);
    }

    while(token != NULL) {
        if(flag == 1 && context != NULL) {
            token=strtok_r(NULL, " ", &context);
            if (token != NULL)
                sscanf(token, "%s", option);
            break;
        }
        sscanf(token, "%s", feature_name);
        if((strstr(feature_name,"mlo") != NULL) ||(strstr(feature_name,"mld") != NULL)) {
            memset(feature_name, 0, sizeof(feature_name));
            strlcpy(feature_name,"mlo",strlen("mlo")+1);
            break;

        }else {
        token=strtok_r(NULL, ",", &context);
        sscanf(token, "%s", interface_name);
        flag = 1;
        }
    }


    if(strncmp(interface_name , "ap", strlen("ap")) == 0) {
        sscanf(interface_name, "ap%d", &index);
    }
    else if(strncmp(interface_name , "radio", strlen("radio")) == 0) {
        sscanf(interface_name, "radio%d", &index);
    }
    else if(strstr(feature_name,"mlo") != NULL) {
        wifi_hal_dbg_print(WIFI_HAL_DBG,"MLO ENABLED \n");
    }
    else if(strncmp(interface_name ,"wifi", strlen("wifi")) == 0) {
        //wds_wifi,ext:1
        //do nothing for now, in some cases like wds_ext
        //we have config only for complete wifi and not for
        //interface or radio specific, so no need to handle index
        sscanf(option,"ext:%d",&wds_input);
    } else if(strstr(feature_name,"afc") != NULL) {
        // wifi_hal_dbg_print(WIFI_HAL_DBG,"[QC] feature_name = %s line=%d \n",feature_name,__LINE__);
        memset(feature_name, 0, sizeof(feature_name));
        strlcpy(feature_name,"afc",strlen("afc")+1);
        //wifi_hal_dbg_print(WIFI_HAL_DBG,"[QC] expect here feature_name = %s line=%d params: %s\n",feature_name,__LINE__, params);
        wifi_hal_dbg_print(WIFI_HAL_DBG,"AFC ENABLED \n");
    } 
    else {
        wifi_hal_dbg_print(WIFI_HAL_ERR,"Invalid Interface \n");
        return RETURN_ERR;
    }

    for(i =0; i< sizeof(qca_syscfg_adv_configs)/ sizeof(qca_syscfg_adv_configs[0]); i++)
    {
        if(strcmp(feature_name, qca_syscfg_adv_configs[i].param_name) == 0)
        {
            switch(qca_syscfg_adv_configs[i].type)
            {
                case QCA_SYSCFG_WMMPARAMS:
                    if(qca_wifi_setApWmmParams(index, option) != RETURN_OK)
                    {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_wifi_setApWmmParams function failed \n");
                        return RETURN_ERR;
                    }
                    break;
                case QCA_SYSCFG_DFSPARAMS:
                    if(qca_wifi_setAdvanceDFSConfiguration(index,option) != RETURN_OK)
                    {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_wifi_setAdvanceDFSConfiguration function failed \n");
                        return RETURN_ERR;
                    }
                    break;
                case QCA_SYSCFG_WDS_EXTPARAMS:
                    if (qca_wifi_setWDSExt(wds_input) != RETURN_OK) {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_wifi_setWDSExt function failed \n");
                        return RETURN_ERR;
                    }
                    break;
                case QCA_SYSCFG_AFCPARAMS:
                    //          wifi_hal_dbg_print(WIFI_HAL_DBG,"params : %s buff %s afc %s\n\t", params, buff, afc);

                    ret=qca_wifiSetAFCConfig(afc);
                    //        wifi_hal_dbg_print(WIFI_HAL_DBG,"-----return value %d------- #######\n\t", ret);
                    return ret;
		    break;
#ifndef _PLATFORM_IPQ807x
                case QCA_SYSCFG_11BE_PREAMBLE_PUNCTURE:
                    if(qca_wifi_11be_Preamble_puncturing(index,option) != RETURN_OK)
                    {
                        wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_wifi_11be_Preamble_puncturing function failed \n");
                        return RETURN_ERR;
                    }
                    break;
                case QCA_SYSCFG_MLOPARAMS:
                    if(qca_wifi_setAdvanceMLOConfiguration(params, vap_id, ssid) != RETURN_OK)
                    {
                          wifi_hal_dbg_print(WIFI_HAL_ERR,"qca_wifi_setAdvanceMLOConfiguration function failed \n");
                          return RETURN_ERR;
                    }
                    break;
#endif

                default:
                    return RETURN_OK;
                    break;
            }
        }
    }
    wifi_hal_dbg_print(WIFI_HAL_DBG, "RETURN_OK Exiting %s\n", __FUNCTION__);
    return RETURN_OK;
}
