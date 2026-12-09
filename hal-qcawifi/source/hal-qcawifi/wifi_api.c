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
#include <qca_wifi_hal.h>

typedef enum {
     t_UCHAR_PTR = 0,
     t_UINT_PTR,
     t_UINT,
     t_UCHAR,
     t_INT_PTR,
     t_INT,
     t_BOOL_PTR,
     t_BOOL_PTR2,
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
     t_wifi_radius_setting_t_PTR,
     t_wifi_VAPTelemetry_t_PTR,
     t_interface_name_t,
     t_wifi_getApAssociatedDevice_t,
     t_getuniquemac,
     t_getAssociatedSta_t,
#ifdef OFW_RDKB
     t_radius_acct_server,
#endif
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
    int (*func)();
    char *usage;
    int args;
    output_type_t data_type;
    char *func_type;
} api_table_t ;

INT wifi_restartHostApd();
INT wifi_getApBasicAuthenticationMode(int apIndex, char *authmode);
INT qca_getChannelMode(INT apIndex, BOOL *gOnly, BOOL *nOnly, BOOL *acOnly, BOOL *axOnly);
int qca_hostapdRaw_Rem_Add(int apIndex);
int wifi_wireless_section_update(int apIndex);
int qca_ezmesh_wireless_section_sync();
int qca_syscfg_wirelss_update();
int qca_wifiGetRadioBandFromVAP (uint32_t vap_idx, INT *output_int);
void qca_mapAgentRestart();
INT qca_GetHostapdConfName(int apIndex, char *hostapd_file);
INT qca_GetWpaCliInterfaceName(int apIndex, char *buffer);
INT qca_GetCfg80211InterfaceName(int apIndex, char *buffer);
INT qca_GetInterfaceName(int apIndex, char *buffer);
int get_unique_mac(char *basemac, char *gen_mac);
int qca_set_no_vlan(int radioIndex, int val);
int wifi_getApIndexFromName(char *inputSsidString, int *output_int);

api_table_t g_table [] = {
    // QCA APIs
    {"wifi_getApAssociatedDevice", wifi_getApAssociatedDevice,"<apindex> <outbuffer>", 2, t_wifi_getApAssociatedDevice_t, "get"},
    {"qca_wifiGetRadioBandFromVAP", qca_wifiGetRadioBandFromVAP,"<apindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"qca_ezmesh_wireless_section_sync", qca_ezmesh_wireless_section_sync,"no input", 0, t_UCHAR_PTR, "sync"},
    {"qca_syscfg_wirelss_update", qca_syscfg_wirelss_update,"no input", 0, t_UCHAR_PTR, "sync"},
    {"qca_getChannelMode", qca_getChannelMode, "<apindex> <outbuffer>", 4, t_getchannelmode, "get"},
    {"qca_hostapdRaw_Rem_Add", qca_hostapdRaw_Rem_Add, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"qca_mapAgentRestart", qca_mapAgentRestart, "no input", 0, t_UCHAR_PTR, "sync"},
    {"qca_no_vlan", qca_set_no_vlan, "<rindex>", 1, t_INT, "set"},

    {"qca_GetHostapdConfName", qca_GetHostapdConfName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"qca_GetCfg80211InterfaceName", qca_GetCfg80211InterfaceName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"qca_GetWpaCliInterfaceName", qca_GetWpaCliInterfaceName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"qca_GetInterfaceName", qca_GetInterfaceName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"get_unique_mac", get_unique_mac, "<basemac>", 1, t_getuniquemac, "get"},

    // Radio-related APIs (get followed by set)

    {"wifi_getRadioAMSDUEnable", wifi_getRadioAMSDUEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioAMSDUEnable", wifi_setRadioAMSDUEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioAutoBlockAckEnable", wifi_getRadioAutoBlockAckEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioAutoBlockAckEnable", wifi_setRadioAutoBlockAckEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioBandUtilization", wifi_getRadioBandUtilization, "<rindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_getRadioBeaconPeriod", wifi_getRadioBeaconPeriod, "<rindex> <outbuffer>", 1, t_UINT_PTR, "get"},
    {"wifi_setRadioBeaconPeriod", wifi_setRadioBeaconPeriod, "<rindex> <outbuffer>", 1, t_UINT, "set"},
    {"wifi_getRadioCountryCode", wifi_getRadioCountryCode, "<rIndex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setRadioCountryCode", wifi_setRadioCountryCode, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
#ifdef OFW_RDKB
    {"wifi_getRadioRegionCode", wifi_getRadioRegionCode, "<rIndex> <outbuffer>", 1, t_CHAR_PTR, "get"},
#endif
    {"wifi_getRadioDfsEnable", wifi_getRadioDfsEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioDfsEnable", wifi_setRadioDfsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioDfsSupport", wifi_getRadioDfsSupport, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioExtChannel", wifi_getRadioExtChannel, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioChannel", wifi_getRadioChannel, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_getRadioGuardInterval", wifi_getRadioGuardInterval, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setRadioGuardInterval", wifi_setRadioGuardInterval, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_getRadioIEEE80211hEnabled", wifi_getRadioIEEE80211hEnabled, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioIEEE80211hEnabled", wifi_setRadioIEEE80211hEnabled, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioIEEE80211hSupported", wifi_getRadioIEEE80211hSupported, "<rIndex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioIGMPSnoopingEnable", wifi_getRadioIGMPSnoopingEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioIGMPSnoopingEnable", wifi_setRadioIGMPSnoopingEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioMCS", wifi_getRadioMCS, "<rindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_setRadioMCS", wifi_setRadioMCS, "<rindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_getRadioReverseDirectionGrantSupported", wifi_getRadioReverseDirectionGrantSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioStatsEnable", wifi_getRadioStatsEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_isZeroDFSSupported", wifi_isZeroDFSSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getZeroDFSState", wifi_getZeroDFSState, "<rindex> <outbuffer1> <outbuffer2>", 1, t_BOOL_PTR2, "get"},
    {"wifi_setZeroDFSState", wifi_setZeroDFSState, "<rindex> <zeroDFSenable> <preCACEnable>", 2, t_BOOL_PTR, "set"},
    {"wifi_setRadioStatsEnable", wifi_setRadioStatsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getRadioTrafficStats2", wifi_getRadioTrafficStats2, "<rindex> <outbuffer>", 1, t_wifi_radioTrafficStats2_t, "get"},
    {"wifi_setRadioTrafficStatsMeasure", wifi_setRadioTrafficStatsMeasure, "<rindex> <outbuffer>", 1, t_wifi_radioTrafficStatsMeasure, "set"},
    {"wifi_getRadioTransmitPower", wifi_getRadioTransmitPower, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_setRadioTransmitPower", wifi_setRadioTransmitPower, "<rindex> <outbuffer>", 1, t_U_LONG, "set"},
    {"wifi_setRadioEnable", wifi_setRadioEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},

    // AP-related APIs (get followed by set)
    {"wifi_getApBeaconRate", wifi_getApBeaconRate, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApBeaconRate", wifi_setApBeaconRate, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApEnable", wifi_getApEnable, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getApManagementFramePowerControl", wifi_getApManagementFramePowerControl, "<apindex> <outbuffer>", 1, t_INT_PTR, "get"},
    {"wifi_setApManagementFramePowerControl", wifi_setApManagementFramePowerControl, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_getApRtsThresholdSupported", wifi_getApRtsThresholdSupported, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setApRtsThreshold", wifi_setApRtsThreshold, "<apindex> <outbuffer>", 1, t_UINT, "set"},
    {"wifi_getApWpsEnable", wifi_getApWpsEnable, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setApWpsEnable", wifi_setApWpsEnable, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
#ifdef OFW_RDKB
    {"wifi_getWpsStatus", wifi_getWpsStatus, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_kickAllAssociatedDevice", wifi_kickAllAssociatedDevice, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_getApSecurityAcctInterimInterval", wifi_getApSecurityAcctInterimInterval, "<apindex>", 1, t_UINT_PTR, "get"},
    {"wifi_setApSecurityAcctInterimInterval", wifi_setApSecurityAcctInterimInterval, "<apindex>", 1, t_UINT, "set"},
    {"wifi_getRADIUSAcctEnable", wifi_getRADIUSAcctEnable, "<apindex>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRADIUSAcctEnable", wifi_setRADIUSAcctEnable, "<apindex>", 1, t_BOOL, "set"},
    {"wifi_getApSecurityAcctServer", wifi_getApSecurityAcctServer, "<apindex>", 1, t_radius_acct_server, "get"},
    {"wifi_setApSecurityAcctServer", wifi_setApSecurityAcctServer, "<apindex> <IP> <Port> <Secret>", 3, t_radius_acct_server, "set"},
#endif

    {"wifi_kickApAclAssociatedDevices", wifi_kickApAclAssociatedDevices, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_kickApAssociatedDevice", wifi_kickApAssociatedDevice, "<apindex> <MacAddr>", 1, t_CHAR_PTR, "set"},

    {"wifi_getRadioSupportedDataTransmitRates", wifi_getRadioSupportedDataTransmitRates, "<radioIndex> <output_rates>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioOperationalDataTransmitRates", wifi_getRadioOperationalDataTransmitRates, "<radioIndex> <output_rates>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioBasicDataTransmitRates", wifi_getRadioBasicDataTransmitRates, "<radioIndex> <output>", 1, t_CHAR_PTR, "get"},
    {"wifi_setRadioBasicDataTransmitRates", wifi_setRadioBasicDataTransmitRates, "<radioIndex> <TransmitRates>", 1, t_CHAR_PTR, "set"},
    {"wifi_setRadioSTBCEnable", wifi_setRadioSTBCEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_setRadioObssCoexistenceEnable",wifi_setRadioObssCoexistenceEnable, "<apIndex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_setRadioTrafficStatsRadioStatisticsEnable",wifi_setRadioTrafficStatsRadioStatisticsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setRadioCtsProtectionEnable", wifi_setRadioCtsProtectionEnable, "<apindex> <outbuffer>", 1,t_BOOL, "set"},
    {"wifi_setRadioMode", wifi_setRadioMode, "<rindex> <outbuffer1>", 2, t_setradio, "set"},
    {"wifi_setRadioChannelMode", wifi_setRadioChannelMode, "<rindex> <outbuffer>", 4, t_channelmode, "set"},
    {"wifi_getRadioOperatingChannelBandwidth", wifi_getRadioOperatingChannelBandwidth, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getRadioDCSEnable", wifi_getRadioDCSEnable, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioDCSSupported", wifi_getRadioDCSSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioAutoChannelRefreshPeriod", wifi_getRadioAutoChannelRefreshPeriod, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_getRadioAutoChannelRefreshPeriodSupported", wifi_getRadioAutoChannelRefreshPeriodSupported, "<rindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_setRadioChannel", wifi_setRadioChannel, "<rindex> <outbuffer>", 1, t_UINT, "set"},
#ifdef OFW_RDKB
    {"wifi_getRadioConfiguredChannel", wifi_getRadioConfiguredChannel, "<rIndex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_api_is_device_associated", wifi_api_is_device_associated, "<apIndex> <mac>", 1, t_getAssociatedSta_t, "get"},
#endif
    {"wifi_setRadioFragmentationThreshold",wifi_setRadioFragmentationThreshold, "<apindex> <outbuffer>", 1, t_UINT,"set"},
    {"wifi_setClientDetailedStatisticsEnable",wifi_setClientDetailedStatisticsEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set" },
    {"wifi_setApBeaconInterval", wifi_setApBeaconInterval, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_setApDTIMInterval", wifi_setApDTIMInterval, "<apindex> <outbuffer>", 1, t_INT, "set"},
    {"wifi_setSSIDEnable", wifi_setSSIDEnable, "<apindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_setSSIDName", wifi_setSSIDName, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApSecurityKeyPassphrase", wifi_setApSecurityKeyPassphrase, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "set"},
    {"wifi_setApWpsButtonPush", wifi_setApWpsButtonPush, "<apindex>", 0, t_CHAR_PTR, "set"},
    {"wifi_setApIsolationEnable",wifi_setApIsolationEnable, "<rindex> <outbuffer>", 1, t_BOOL, "set"},
    {"wifi_getDownStreamGroupAddress",wifi_getDownStreamGroupAddress, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getBaseBSSID", wifi_getBaseBSSID, "<apindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApVlanID", wifi_setApVlanID, "<apindex> <outbuffer>", 1,t_INT, "set"},
    {"wifi_getApSecurityModeEnabled", wifi_getApSecurityModeEnabled, "<apIndex> <output>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApSecurityModeEnabled", wifi_setApSecurityModeEnabled, "<apIndex> <encMode>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApWpsConfigurationState", wifi_getApWpsConfigurationState, "<apIndex> <output_string>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApWpsConfigMethodsEnabled", wifi_setApWpsConfigMethodsEnabled, "<apIndex> <methodString>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApMacAddressControlMode", wifi_getApMacAddressControlMode, "<apIndex> <output_filterMode>", 1, t_INT_PTR, "get"},
    {"wifi_getApMaxAssociatedDevices", wifi_getApMaxAssociatedDevices, "<apIndex> <output>", 1, t_UINT_PTR, "get"},
    {"wifi_setApMaxAssociatedDevices", wifi_setApMaxAssociatedDevices, "<apIndex> <number>", 1, t_UINT, "set"},
    {"wifi_getApSecurityMFPConfig", wifi_getApSecurityMFPConfig, "<apIndex> <output_string>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApSecurityMFPConfig", wifi_setApSecurityMFPConfig, "<apIndex> <MfpConfig>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApSecurityKeyPassphrase", wifi_getApSecurityKeyPassphrase, "<apIndex> <output_string>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApSecurityPreSharedKey", wifi_setApSecurityPreSharedKey, "<apIndex> <preSharedKey>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApSecurityRadiusSettings", wifi_getApSecurityRadiusSettings, "<apIndex> <output>", 1, t_wifi_radius_setting_t_PTR, "get"},
    {"wifi_setApSecurityRadiusSettings", wifi_setApSecurityRadiusSettings, "<apIndex> <input>", 1, t_wifi_radius_setting_t_PTR, "set"},
    {"wifi_getApSecurityRadiusServer", wifi_getApSecurityRadiusServer, "<apIndex> <IP_output> <Port_output> <RadiusSecret_output>", 3, t_CHAR_PTR, "get"},
    {"wifi_setApSecurityRadiusServer", wifi_setApSecurityRadiusServer, "<apIndex> <IPAddress> <port> <RadiusSecret>", 3, t_CHAR_PTR, "set"},
    {"wifi_getApSecuritySecondaryRadiusServer", wifi_getApSecuritySecondaryRadiusServer, "<apIndex> <IP_output> <Port_output> <RadiusSecret_output>", 3, t_CHAR_PTR, "get"},
    {"wifi_setApSecuritySecondaryRadiusServer", wifi_setApSecuritySecondaryRadiusServer, "<apIndex> <IPAddress> <port> <RadiusSecret>", 3, t_CHAR_PTR, "set"},
    {"wifi_getApBeaconType", wifi_getApBeaconType, "<apIndex> <output_string>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApBeaconType", wifi_setApBeaconType, "<apIndex> <beaconTypeString>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApWpsDevicePIN", wifi_getApWpsDevicePIN, "<apIndex> <output_ulong>", 1, t_U_LONG_PTR, "get"},
    {"wifi_setApWpsDevicePIN", wifi_setApWpsDevicePIN, "<apIndex> <pin>", 1, t_U_LONG, "set"},
    {"wifi_getApBasicAuthenticationMode", wifi_getApBasicAuthenticationMode, "<apIndex> <authMode>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApBasicAuthenticationMode", wifi_setApBasicAuthenticationMode, "<apIndex> <authMode>", 1, t_CHAR_PTR, "set"},
    {"wifi_getBSSTransitionActivated", wifi_getBSSTransitionActivated, "<apIndex> <activate>", 1, t_BOOL_PTR, "get"},
    {"wifi_setBSSTransitionActivation", wifi_setBSSTransitionActivation, "<apIndex> <activate>", 1, t_BOOL, "set"},
    {"wifi_getApWpaEncryptionMode", wifi_getApWpaEncryptionMode, "<apIndex> <output_string>", 1, t_CHAR_PTR, "get"},
    {"wifi_setApWpaEncryptionMode", wifi_setApWpaEncryptionMode, "<apIndex> <output_string>", 1, t_CHAR_PTR, "set"},
    {"wifi_getApSsidAdvertisementEnable", wifi_getApSsidAdvertisementEnable, "<apIndex> <output_bool>", 1, t_UCHAR_PTR, "get"},
    {"wifi_setApSsidAdvertisementEnable", wifi_setApSsidAdvertisementEnable, "<apIndex> <output_bool>", 1, t_BOOL, "set"},
    {"wifi_getApIsolationEnable", wifi_getApIsolationEnable, "<apIndex> <output>", 1, t_UCHAR_PTR, "get"},
    {"wifi_getApBridgeInfo", wifi_getApBridgeInfo, "<apIndex> <bridgeName> <IP> <subnet>", 3, t_CHAR_PTR, "get"},
    {"wifi_getBSSTransitionActivation", wifi_getBSSTransitionActivation, "<apIndex> <activate>", 1, t_UCHAR_PTR, "get"},
    {"wifi_getApDASRadiusServer", wifi_getApDASRadiusServer, "<apIndex> <IP_output> <Port_output> <RadiusdasSecret_output>", 3, t_CHAR_PTR, "get"},
    {"wifi_getApRetryLimit", wifi_getApRetryLimit, "<apIndex> <output>", 1, t_UINT_PTR, "get"},
    {"wifi_getApWmmUapsdEnable", wifi_getApWmmUapsdEnable, "<apIndex> <output>", 1, t_UCHAR_PTR, "get"},
    {"wifi_cancelApWPS", wifi_cancelApWPS, "<apIndex>", 0, t_INT, "set"},
    {"wifi_disableApEncryption", wifi_disableApEncryption, "<apIndex>", 0, t_INT, "set"},
    {"wifi_restartHostApd", wifi_restartHostApd, "void", 0, t_INT, "set"},
    {"wifi_getApNumDevicesAssociated", wifi_getApNumDevicesAssociated, "<apindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
    {"wifi_getVAPTelemetry", wifi_getVAPTelemetry, "<apindex> <outbuffer>", 1, t_wifi_VAPTelemetry_t_PTR, "get"},
    {"wifi_getNeighboringWiFiDiagnosticResult2", wifi_getNeighboringWiFiDiagnosticResult2, "<rindex> <outbuffer>", 1, t_wifi_neighbor_ap2_t, "get"},
    {"wifi_getRadioMaxBitRate", wifi_getRadioMaxBitRate, "<rindex> <outbuffer>", 1, t_CHAR_PTR, "get"},
    {"wifi_getApIndexFromName", wifi_getApIndexFromName, "<ssid_string> <outbuffer>", 1, t_interface_name_t, "get"},
#ifdef OFW_RDKB
    {"wifi_getApWmmOgAckPolicy", wifi_getApWmmOgAckPolicy, "<apindex> <outbuffer>", 1, t_BOOL_PTR, "get"},
    {"wifi_getRadioRunningChannel", wifi_getRadioRunningChannel, "<rindex> <outbuffer>", 1, t_U_LONG_PTR, "get"},
#endif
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

	int i =0, ret = 0;
	for (i = 0; i < sizeof(g_table)/sizeof(g_table[0]); i++)
	{
		if (strcmp(argv[1], g_table[i].name) == 0)
		{
			char char_buff[128] = {0};
			char char_buff2[128] = {0};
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

			if(g_singleWiPhyEndata_t.initializeHandle_EN() != 0)
			{
				printf("%s:%d Error: initializeHandle_EN failure \n", __func__, __LINE__);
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
							case t_BOOL_PTR2:
								rindex = atoi(argv[2]);
								ptr->func(rindex, &bool_buff, &bool_buff2);
								printf("output : %d , %d\n", bool_buff, bool_buff2);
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
							case t_wifi_VAPTelemetry_t_PTR:
                                                                rindex = atoi(argv[2]);
                                                                wifi_VAPTelemetry_t telemetry;
                                                                ptr->func(rindex, &telemetry);
                                                                printf("telemetry tx failures : %d ",telemetry.txOverflow);
                                                                break;
							case t_interface_name_t:
                                                                int indexfromname = 0;
                                                                ptr->func(argv[2], &indexfromname);
                                                                printf("output : %d \n", indexfromname);
                                                                break;
                            case t_getuniquemac:
                                ptr->func(argv[2], char_buff);
                                printf("output : %s \n", char_buff);
                                break;
                            case t_getAssociatedSta_t:
                                rindex = atoi(argv[2]);
                                ret = ptr->func(rindex, argv[3]);
                                printf("output : %s \n", (ret == TRUE? "Client Associated": "Client not associated"));
                                break;
#ifdef OFW_RDKB
                            case t_radius_acct_server:
                                rindex = atoi(argv[2]);
                                ret = ptr->func(rindex, char_buff, &uint_buff, char_buff2);
                                printf("address:%s\nport:%d\nsecret:%s\n", char_buff, uint_buff, char_buff2);
                                break;
#endif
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
							case t_wifi_getApAssociatedDevice_t:
								rindex = atoi(argv[2]);
								char output_buf[1000];
								ptr->func(rindex, output_buf, sizeof(output_buf));
								int size = strlen(output_buf);
								printf("output : %s size =%d  \n", output_buf, size);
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
                                                       case t_BOOL_PTR:
                                                                rindex = atoi(argv[2]);
                                                                bool_buff1 = atoi(argv[3]);
                                                                bool_buff2 = atoi(argv[4]);
                                                                ptr->func(rindex, bool_buff1, bool_buff2);
                                                                break;
                                                       default:
                                                                break;
                                               }
                                        break;
					case 3:
						switch (ptr->data_type) {
							case t_CHAR_PTR:
								rindex = atoi(argv[2]);
								ptr->func(rindex, argv[3]);
								break;
#ifdef OFW_RDKB
                            case t_radius_acct_server:
                                rindex = atoi(argv[2]);
                                uint_buff = (unsigned int)(atoi(argv[4]));
                                ptr->func(rindex, argv[3], uint_buff, argv[5]);
                                break;
#endif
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
