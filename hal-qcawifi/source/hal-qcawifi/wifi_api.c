/*
 * Copyright (c) 2022, 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * Licensed under the Apache License, Version 2.0
 */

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
#include <wifi_hal.h>

typedef enum {
    t_UCHAR_PTR = 0,
    t_UINT_PTR,
    t_UINT,
    t_UCHAR,
    t_INT_PTR,
    t_INT,
    t_BOOL_PTR,
    t_BOOL,
    t_CHAR_PTR,
    t_U_LONG,
    t_U_LONG_PTR,
    t_setradio,
    t_channelmode,
    t_getchannelmode,
    t_wifi_radioTrafficStatsMeasure,
    t_wifi_radioTrafficStats2_t,
    t_wifi_neighbor_ap2_t,
} output_type_t;

typedef enum
{
   WIFI_HAL_VERBOSE = 0,
   WIFI_HAL_DBG = 1,
   WIFI_HAL_INFO = 2,
   WIFI_HAL_ERR = 3,
}WIFI_HAL_LOG_LEVEL;

typedef struct {
    char *name;
    void (*func)();
    char *usage;
    int args;
    output_type_t data_type;
    char *func_type;
} api_table_t ;

INT qca_getChannelMode(INT apIndex, BOOL *gOnly, BOOL *nOnly, BOOL *acOnly, BOOL *axOnly);
int qca_hostapdRaw_Rem_Add(int apIndex);
int wifi_wireless_section_update(int apIndex);
int qca_wireless_section_sync();
void qca_mapAgentRestart();

api_table_t g_table [] = {
    {"qca_wireless_section_sync", qca_wireless_section_sync,"no input", 0, t_UCHAR_PTR, "sync"},
    {"qca_mapAgentRestart", qca_mapAgentRestart,"no input", 0, t_UCHAR_PTR, "sync"},
    {"wifi_getRadioCountryCode", wifi_getRadioCountryCode, "<rIndex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getApAclDevices", wifi_getApAclDevices, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioIEEE80211hSupported", wifi_getRadioIEEE80211hSupported, "<rIndex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioBeaconPeriod", wifi_setRadioBeaconPeriod, "<rindex> <outbuffer>", 1, t_UINT, "set"},
    {"wifi_setRadioIEEE80211hEnabled",wifi_setRadioIEEE80211hEnabled, "<rindex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_getRadioIEEE80211hEnabled", wifi_getRadioIEEE80211hEnabled, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get" },
    {"wifi_getRadioBeaconPeriod", wifi_getRadioBeaconPeriod, "<rindex> <outbuffer>", 1, t_UINT_PTR, "get"},
    {"wifi_setApBeaconInterval", wifi_setApBeaconInterval, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_setRadioSTBCEnable", wifi_setRadioSTBCEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_getRadioBandUtilization",  wifi_getRadioBandUtilization, "<rindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_getRadioMCS",  wifi_getRadioMCS, "<rindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_setRadioMCS", wifi_setRadioMCS, "<rindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_setRadioObssCoexistenceEnable",wifi_setRadioObssCoexistenceEnable, "<apIndex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_setClientDetailedStatisticsEnable",wifi_setClientDetailedStatisticsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_getRadioAMSDUEnable", wifi_getRadioAMSDUEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioStatsEnable", wifi_setRadioStatsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioDfsSupport", wifi_getRadioDfsSupport, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get" },
    {"wifi_setRadioIGMPSnoopingEnable", wifi_setRadioIGMPSnoopingEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setApDTIMInterval", wifi_setApDTIMInterval, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_setSSIDEnable", wifi_setSSIDEnable, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setSSIDName", wifi_setSSIDName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApSecurityModeEnabled", wifi_setApSecurityModeEnabled, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApSecurityKeyPassphrase", wifi_setApSecurityKeyPassphrase, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApWpaEncryptionMode", wifi_setApWpaEncryptionMode, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApWpsButtonPush", wifi_setApWpsButtonPush, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_setRadioTrafficStatsRadioStatisticsEnable",wifi_setRadioTrafficStatsRadioStatisticsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setApSsidAdvertisementEnable",wifi_setApSsidAdvertisementEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setApIsolationEnable",wifi_setApIsolationEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioIGMPSnoopingEnable", wifi_getRadioIGMPSnoopingEnable, "<rindex> <outbuffer>", 1,t_BOOL_PTR, "get"}, 
    {"wifi_getDownStreamGroupAddress",wifi_getDownStreamGroupAddress, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getApRtsThresholdSupported", wifi_getApRtsThresholdSupported, "<apindex> <outbuffer>", 1,t_BOOL_PTR, "get"},
    {"wifi_setApVlanID", wifi_setApVlanID, "<apindex> <outbuffer>", 1,t_INT, "set"},
    {"wifi_setRadioCtsProtectionEnable", wifi_setRadioCtsProtectionEnable, "<apindex> <outbuffer>", 1,t_BOOL, "set"},
    {"wifi_setRadioAutoBlockAckEnable", wifi_setRadioAutoBlockAckEnable, "<rindex> <outbuffer>", 1,t_BOOL, "set"},
    {"wifi_setApRtsThreshold", wifi_setApRtsThreshold, "<apindex> <outbuffer>", 1, t_UINT, "set"},
    {"wifi_getApManagementFramePowerControl", wifi_getApManagementFramePowerControl, "<apindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_setApManagementFramePowerControl", wifi_setApManagementFramePowerControl, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_getRadioGuardInterval", wifi_getRadioGuardInterval, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getBaseBSSID", wifi_getBaseBSSID, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setRadioAMSDUEnable", wifi_setRadioAMSDUEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioReverseDirectionGrantSupported", wifi_getRadioReverseDirectionGrantSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getApWpsEnable", wifi_getApWpsEnable, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getApEnable", wifi_getApEnable, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getApAclDeviceNum", wifi_getApAclDeviceNum, "<apindex> <outbuffer>", 1, t_UINT_PTR, "get"},
    {"wifi_delApAclDevice", wifi_delApAclDevice, "<apindex> <MacAddr>", 1, t_CHAR_PTR, "set"},
    {"wifi_delApAclDevices", wifi_delApAclDevices, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_setRadioMode", wifi_setRadioMode, "<rindex> <outbuffer1>", 2, t_setradio, "set"},
    {"qca_hostapdRaw_Rem_Add", qca_hostapdRaw_Rem_Add, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_wireless_section_update", wifi_wireless_section_update, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_setRadioChannelMode", wifi_setRadioChannelMode, "<rindex> <outbuffer>", 4, t_channelmode, "set"},
    {"wifi_setRadioTrafficStatsMeasure", wifi_setRadioTrafficStatsMeasure, "<rindex> <outbuffer>", 1, t_wifi_radioTrafficStatsMeasure, "set"},
    {"wifi_getRadioTrafficStats2", wifi_getRadioTrafficStats2, "<rindex> <outbuffer>", 1, t_wifi_radioTrafficStats2_t, "get"},
    {"wifi_getNeighboringWiFiDiagnosticResult2", wifi_getNeighboringWiFiDiagnosticResult2, "<rindex> <outbuffer>", 1, t_wifi_neighbor_ap2_t, "get"},
    {"wifi_kickApAclAssociatedDevices", wifi_kickApAclAssociatedDevices, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getApBeaconRate", wifi_getApBeaconRate, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApBeaconRate", wifi_setApBeaconRate, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_getRadioTransmitPower", wifi_getRadioTransmitPower, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_getRadioOperatingChannelBandwidth", wifi_getRadioOperatingChannelBandwidth, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioStatsEnable", wifi_getRadioStatsEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioDCSEnable", wifi_getRadioDCSEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioExtChannel", wifi_getRadioExtChannel, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setRadioCountryCode", wifi_setRadioCountryCode, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_getRadioDfsEnable", wifi_getRadioDfsEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioDCSSupported", wifi_getRadioDCSSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioAutoBlockAckEnable", wifi_getRadioAutoBlockAckEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioAutoChannelRefreshPeriod", wifi_getRadioAutoChannelRefreshPeriod, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_getRadioAutoChannelRefreshPeriodSupported", wifi_getRadioAutoChannelRefreshPeriodSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioDfsEnable", wifi_setRadioDfsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "get"},
    {"wifi_setRadioTransmitPower", wifi_setRadioTransmitPower, "<rindex> <outbuffer>", 1, t_U_LONG, "set"},
    {"wifi_setRadioChannel", wifi_setRadioChannel, "<rindex> <outbuffer>", 1, t_UINT, "set"},
    {"wifi_setRadioGuardInterval", wifi_setRadioGuardInterval, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApWpsEnable", wifi_setApWpsEnable, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_kickApAssociatedDevice", wifi_kickApAssociatedDevice, "<apindex> <MacAddr>", 1, t_CHAR_PTR, "set"},
    {"qca_getChannelMode",qca_getChannelMode, "<apindex> <outbuffer>", 4, t_getchannelmode,"get"},
    {"wifi_setRadioFragmentationThreshold",wifi_setRadioFragmentationThreshold, "<apindex> <outbuffer>", 1, t_UINT,"set"},
};

void usage()
{
    printf("usage : wifi_api <func> <args> \n");
    int i = 0;
    for (i =0; i <  sizeof(g_table)/sizeof(g_table[0]); i++)
        printf("\t%s\t%s\t%d\ttype:%s\n", g_table[i].name, g_table[i].usage, g_table[i].args, g_table[i].func_type);
}

extern g_reload_oneshot;
int main(int argc, char *argv[])
{
	char arr[50] = {0};

	if (argc <2) {
		usage();
		return -1;
	}

	printf("argv[0]:%s argv[1]:%s argv[2]:%s argv[3]:%s\n", argv[0], argv[1], argv[2], argv[3]);

	int i =0;
	for (i = 0; i < sizeof(g_table)/sizeof(g_table[0]); i++)
	{
		if (strcmp(argv[1], g_table[i].name) == 0)
		{
			char char_buff[128] = {0};
			unsigned char uchar_buff[128] = {0};
			unsigned int uint_buff = -1;
			unsigned long ulong_buff = -1;
			BOOL bool_buff = -1;
			BOOL bool_buff0 = -1;
			BOOL bool_buff1 = -1;
			BOOL bool_buff2 = -1;
			BOOL bool_buff3 = -1;
			int int_buff = -1;
			int rindex = 0;

			api_table_t *ptr = &g_table[i];
			//printf("func name : %s \n", ptr->name);
            if (strcmp(ptr->name, "wifi_setSSIDName") == 0 || strcmp(ptr->name, "wifi_setSSIDEnable") == 0
                    || strcmp(ptr->name, "wifi_setApSecurityKeyPassphrase") == 0 || strcmp(ptr->name, "wifi_setApSecurityModeEnabled") == 0 || strcmp(ptr->name, "wifi_setApWpaEncryptionMode") == 0 || strcmp(ptr->name, "wifi_setApSecurityModeEnabled") == 0 || strcmp(ptr->name, "wifi_setApSsidAdvertisementEnable") ==0 || strcmp(ptr->name, "wifi_setApIsolationEnable") == 0 || strcmp(ptr->name, "qca_hostapdRaw_Rem_Add") == 0 ) {
                printf("####set oneshot = 1 \n");
                g_reload_oneshot = 1;
            }
			qca_getRadiosIndex();
			if (qca_nl_cfg80211_init() == 0) {
				printf("%s:%d qca_nl_init_success \n", __func__,  __LINE__);
			} else {
				printf("%s:%d Error: qca_nl80211_init failure \n", __func__,  __LINE__);
				return -1;
			}
			if (strcmp(ptr->func_type, "get") == 0) {
				switch (ptr->args) {
					case 1:
						switch (ptr->data_type) {
							case t_UCHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_UINT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UINT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UCHAR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_INT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_INT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_BOOL_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &bool_buff);
								printf("output : %d \n", bool_buff);
								break;
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &char_buff);
								printf("output : %s \n", char_buff);
								break;
							case t_U_LONG_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &ulong_buff);
								printf("output : %ld \n", ulong_buff);
								break;
							case t_wifi_radioTrafficStats2_t:
								rindex = atoi(argv[2]);
								wifi_radioTrafficStats2_t output;
								ptr->func(rindex, &output);
								break;
							case t_wifi_neighbor_ap2_t:
								rindex = atoi(argv[2]);
								wifi_neighbor_ap2_t *neighbor_ap2;
								unsigned int count = 0;
								ptr->func(rindex, &neighbor_ap2, &count);
                                                                break;
							default :
								break;
						}
						break;
					case 2:
						switch (ptr->data_type) {
							case t_UCHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_UINT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UINT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UCHAR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_INT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_INT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_BOOL_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &bool_buff);
								printf("output : %d \n", bool_buff);
								break;
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &char_buff);
								printf("output : %s \n", char_buff);
								break;
							case t_U_LONG_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], &ulong_buff);
								printf("output : %ld \n", ulong_buff);
								break;
							default :
								break;
						}
						break;
					case 3:
						switch (ptr->data_type) {
							case t_UCHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_UINT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], &uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UINT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], uint_buff);
								printf("output : %d \n", uint_buff);
								break;
							case t_UCHAR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], uchar_buff);
								printf("output : %s \n", uchar_buff);
								break;
							case t_INT_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex , argv[3], argv[4], &int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_INT:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_BOOL_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], &bool_buff);
								printf("output : %d \n", bool_buff);
								break;
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], &char_buff);
								printf("output : %s \n", char_buff);
								break;
							case t_U_LONG_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3], argv[4], &ulong_buff);
								printf("output : %ld \n", ulong_buff);
								break;
							default :
								break;
						}
						break;
					case 4:
						switch (ptr->data_type) {
							case t_getchannelmode:
								rindex = atoi(argv[2]);
								bool_buff0 = atoi(argv[3]);
								bool_buff1 = atoi(argv[4]);
								bool_buff2 = atoi(argv[5]);
								bool_buff3 = atoi(argv[6]);
								ptr->func(rindex,&bool_buff0,&bool_buff1,&bool_buff2,&bool_buff3);
                                                                printf("pureg : %d, puren : %d, pureac : %d, pureax : %d",
                                                                bool_buff0, bool_buff1, bool_buff2, bool_buff3);
								break;
							default:
								break;
						}
					default:
						break;
				}

				break;
			}
			else if (strcmp(ptr->func_type, "set") == 0) {

				for(i = 0; i <= ptr->args+2; i++)
				{
					if(argv[i] == NULL) {
						printf("Invalid input parameters\n");
						return -1;
					}
				}

				switch (ptr->args) {
					case 0:
						switch (ptr->data_type) {
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex);
								break;
						}
						break;
					case 1:
						switch (ptr->data_type) {
							case t_UCHAR_PTR:
								memset(uchar_buff, 0 , sizeof(uchar_buff));
								strlcpy(uchar_buff, argv[3], strlen(argv[3]));
								printf("argv[3]: %s ucharbuff : %s\n", argv[3], uchar_buff);
								rindex = atoi(argv[2]);
								ptr->func(rindex, &uchar_buff);
								break;
							case t_UINT_PTR:
								uint_buff = atoi(argv[3]);
								rindex = atoi(argv[2]);
								ptr->func(rindex, &uint_buff);
								break;
							case t_UINT:
								uint_buff =  atoi(argv[3]);
								rindex = atoi(argv[2]);
								ptr->func(rindex, uint_buff);
								break;
							case t_UCHAR:
								memset(uchar_buff, 0 , sizeof(uchar_buff));
								strlcpy(uchar_buff, argv[3], strlen(argv[3]));
								printf("argv[3]: %s ucharbuff : %s\n", argv[3], uchar_buff);
								rindex = atoi(argv[2]);
								ptr->func(rindex, uchar_buff);
								break;
							case t_INT_PTR:
								int_buff = atoi(argv[3]);
								rindex = atoi(argv[2]);
								ptr->func(rindex, &int_buff);
								printf("output : %d \n", int_buff);
								break;
							case t_INT:
								int_buff = atoi(argv[3]);
								rindex = atoi(argv[2]);
								ptr->func(rindex, int_buff);
								break;
							case t_BOOL_PTR:
								bool_buff = atoi(argv[3]);
								rindex = atoi(argv[2]);
								ptr->func(rindex, &bool_buff);
								printf("output : %d \n", bool_buff);
								break;
							case t_BOOL:
								bool_buff = atoi(argv[3]);
								rindex = atoi(argv[2]);
								printf("input : %d \n", bool_buff);
								ptr->func(rindex, bool_buff);
								break;
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3]);
								break;
							 case t_U_LONG:
                                                                rindex = atoi(argv[2]);
                                                                ulong_buff = atoi(argv[3]);
                                                                ptr->func(rindex, ulong_buff);
                                                                break;

							case t_U_LONG_PTR:
								rindex = atoi(argv[2]);
								ulong_buff = atoi(argv[3]);
								ptr->func(rindex, &ulong_buff);
								break;
							case t_wifi_radioTrafficStatsMeasure:
								rindex = atoi(argv[2]);
								wifi_radioTrafficStatsMeasure_t output_t;
								output_t.radio_RadioStatisticsMeasuringRate = 40;
								output_t.radio_RadioStatisticsMeasuringInterval = 40;
								ptr->func(rindex, &output_t);
								break;
							default:
								break;
						}
						break;
                                        case 2:
                                               switch (ptr->data_type) {
                                                       case t_setradio:
                                                                rindex = atoi(argv[2]);
                                                                uint_buff = atoi(argv[4]);
                                                                printf("argv[4]: %d uintbuff : %d\n", argv[4], uint_buff);
                                                                ptr->func(rindex,argv[3],uint_buff);
                                                                break;
                                                       case t_BOOL:
                                                                bool_buff = atoi(argv[3]);
                                                                rindex = atoi(argv[2]);
                                                                printf("input : %d \n", bool_buff);
                                                                ptr->func(rindex, bool_buff);
                                                                break;
                                                       default:
							        break;
                                               }
					case 3:
						switch (ptr->data_type) {
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3]);
								break;
						}
						break;
					case 4:
						switch (ptr->data_type) {
							case t_channelmode:
								rindex = atoi(argv[2]);
								bool_buff0 = atoi(argv[4]);
								bool_buff1 = atoi(argv[5]);
								bool_buff2 = atoi(argv[6]);
								ptr->func(rindex,argv[3],bool_buff0,bool_buff1,bool_buff2);
								break;


						}
						break;
					default:
						break;
				}
				break;
			}
			else if (strcmp(ptr->func_type, "sync") == 0) {
				switch (ptr->args) {
					case 0:
						ptr->func();
						break;
					default:
						break;
				}	
			}
		}
	}
	qca_nl_wifi_deinit();
	return 0;
}
