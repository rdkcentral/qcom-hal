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

/**********************************************************************
   Copyright [2014] [Cisco Systems, Inc.]

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
**********************************************************************/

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

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "utctx/utctx.h"
#include "utctx/utctx_api.h"
#include "platform_hal.h"
#define MAX_BUFFER_SIZE     1024
#define TMP_BUFFER_SIZE     128
#define ONE_KILOBYTE        1024
#define FACTORY_RESET_COUNT_FILE "/overlay/reset_count.txt"
#define RETURN_FAILURE 1
#define LED_2G_BRIGHTNESS "/sys/devices/platform/soc/soc:leds/leds/led0_2g/brightness"

#define DHCP_VENDOR_OPTION_FILE         "/etc/udhcpc.vendor_specific"
#define DHCPV6_OPT_VAL_16               "0x0000118b000a65526f75746572312e30"
#define DHCPV6_OPT_VAL_17               "0x0000118b000100020026"
#define V6_PREFIX_CONFIG                "\n{ prefix ::/64 }"
#define CONSOLE_LOG_FILE "/rdklogs/logs/WANMANAGERLog.txt.0"

#define DHCP_DBG_PRINT(fmt ...)     {\
    FILE     *fp        = NULL;\
    fp = fopen ( CONSOLE_LOG_FILE, "a+");\
    if (fp)\
    {\
        fprintf(fp,fmt);\
        fclose(fp);\
    }\
}\

static int execute(char *command, char *result)
{
    FILE *fp = NULL;
    char output[MAX_BUFFER_SIZE] = {0};
    char *str = NULL,*pos=NULL;
    fp = popen(command, "r");
    if(NULL == fp)
    {
        printf("Failed to run command\n" );
        return RETURN_ERR;
    }
    /* only the first line of the output is of interest */
    fgets(output, sizeof(output)-1, fp);
    if (NULL != (pos=strchr(output, '\n')) ) {
        *pos = '\0';
    }
    str = strstr(output, ":");
    if(NULL != str)
    {
        snprintf(result, sizeof(output), "%s", (str + 1));
    }
    else
    {
        snprintf(result, sizeof(output), "%s", output);
    }
    printf("\nresult = %s\n", result);
    pclose(fp);
    return RETURN_OK;
}

static int execute_cmd(char *command, char *result)
{
    FILE *fp = NULL;
    char buf[MAX_BUFFER_SIZE] = {0}, copy_buf[MAX_BUFFER_SIZE] ={0};
    int count = 0;
    fp = popen(command,"r");
    if(fp == NULL)
    {
        return RETURN_ERR;
    }
   if(fgets(buf,sizeof(buf) -1,fp) != NULL)
   {
       for(count=0;buf[count]!='\n';count++)
       copy_buf[count]=buf[count];
       copy_buf[count]='\0';
   }
   snprintf(result, sizeof(copy_buf), "%s", copy_buf);
   pclose(fp);
   return RETURN_OK;
}

INT platform_hal_SetPppUserName(CHAR* pUserName, ULONG maxSize) { return RETURN_OK; }
INT platform_hal_SetPppPassword(CHAR* pPassword, ULONG maxSize) { return RETURN_OK; }
INT platform_hal_GetPppUserName(CHAR* pUserName, ULONG maxSize)
{
    char buf[TMP_BUFFER_SIZE] = {0};
    int ret = RETURN_ERR;
    ret = execute("syscfg get wan_proto_username", buf);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pUserName, buf, strlen(buf)+1);
    }
    return ret;
}

INT platform_hal_GetPppPassword(CHAR* pPassword, ULONG maxSize)
{
    char buf[TMP_BUFFER_SIZE] = {0};
    int ret = RETURN_ERR;
    ret = execute("syscfg get wan_proto_password", buf);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
       strlcpy(pPassword, buf, strlen(buf)+1);
    }
    return ret;
}

INT platform_hal_GetInterfaceStats(const char *ifname,PINTF_STATS pIntfStats) { return RETURN_OK; }
INT platform_hal_GetFirmwareBankInfo(FW_BANK bankIndex,PFW_BANK_INFO pFW_Bankinfo) { return RETURN_OK; }

INT platform_hal_GetBootloaderVersion(CHAR* pValue, ULONG maxSize)
{
    char blVersion[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("grep -w 'VERSION' /version.txt", blVersion);
    if(RETURN_OK != ret)
    {
       printf("\nError %s\n", __func__);
    }
    else
    {
       strlcpy(pValue, blVersion, strlen(blVersion) + 1);
    }
    return ret;
}

INT platform_hal_getFactoryPartnerId (char *pValue)
{
   return RETURN_OK;
}

INT platform_hal_GetFreeMemorySize(ULONG *pulSize)
{
    char freeMem[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pulSize)
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/meminfo | grep 'MemFree'", freeMem);
    if(RETURN_OK != ret)
    {
        printf("Error:%s", __func__);
    }
    else
    {
        *pulSize = atoi(freeMem);
    }
    return ret;
}

INT platform_hal_GetHardware(CHAR *pValue)
{
    int ret = RETURN_ERR,ret1;
    char hwSize[TMP_BUFFER_SIZE] = {'\0'};
    if(NULL == pValue)
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/mtd | grep -w rootfs |awk '{print$2}' ",hwSize);//0x03c00000
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, hwSize, strlen(hwSize) + 1);
    }
   return ret;
}

INT platform_hal_GetHardware_MemFree(CHAR *pValue)
{
   char freeMem[TMP_BUFFER_SIZE] = {'\0'};
   int ret = RETURN_ERR;
   long tmp;
   if(NULL == pValue)
   {
       return RETURN_ERR;
   }
   ret = execute("df -k / | grep overlayfs |awk '{print$4}' ", freeMem);
   if(RETURN_OK != ret)
   {
       printf("Error:%s", __func__);
   }
   else
   {
      tmp = atoi(freeMem);
      snprintf(pValue,sizeof(tmp), "%ld", tmp);
   }
   return ret;
}

INT platform_hal_GetHardware_MemUsed(CHAR *pValue)
{
    char usedMem[TMP_BUFFER_SIZE]={'\0'};
    int ret = RETURN_ERR;
    long tmp;
    if(NULL == pValue)
    {
        return RETURN_ERR;
    }
    ret = execute("df -k / | grep overlayfs |awk '{print$3}'", usedMem);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
   else
   {
      tmp = atoi(usedMem);
      snprintf(pValue,sizeof(tmp), "%ld", tmp);
   }
    return ret;
}

INT platform_hal_GetHardwareVersion(CHAR* pValue)
{
    int ret = RETURN_ERR;
    int ret1 = RETURN_ERR,ret2 = RETURN_ERR;
    char majorVal[TMP_BUFFER_SIZE],minorVal[TMP_BUFFER_SIZE];
    char hwVer[TMP_BUFFER_SIZE] = {'\0'};
    char major[] = {"hexdump -n 1 -e '\"%1d\"' /sys/firmware/devicetree/base/soc_version_major"};//1
    char minor[] = {"hexdump -n 1 -e '\"%1d\"' /sys/firmware/devicetree/base/soc_version_minor"};//1 o/p : 1.1
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret1 = execute(major,majorVal);
    ret2 = execute(minor,minorVal);
    snprintf(hwVer,sizeof(hwVer),"%s.%s",majorVal,minorVal);
    if(RETURN_OK != ret1 || RETURN_OK != ret2 )
    {
        printf("\nError %s\n", __func__);
        return RETURN_ERR;
    }
    strlcpy(pValue, hwVer, strlen(hwVer) + 1);
    return RETURN_OK;
}

INT platform_hal_GetModelName(CHAR* pValue)
{
    char model[TMP_BUFFER_SIZE]= {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue)
    {
        return RETURN_ERR;
    }
    ret = execute_cmd("awk '{print $4}' /proc/device-tree/model | sed 's:.*/::'", model); //AP-AL02-C1
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, model, strlen(model) + 1);
    }
    return ret;
}

INT platform_hal_getRotorLock (unsigned int fanIndex)
{
    return RETURN_ERR;
}

INT platform_hal_GetSoftwareVersion(CHAR* pValue, ULONG maxSize)
{
    char sv[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("grep 'imagename' /version.txt", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv));
    }
    return ret;
}

INT platform_hal_GetTotalMemorySize(ULONG *pulSize)
{
    char totMem[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pulSize)
    {
        return RETURN_ERR;
    }
    ret = execute("grep 'MemTotal' /proc/meminfo", totMem);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(totMem, "%d", pulSize);
    }
    return ret;
}

INT platform_hal_GetUsedMemorySize(ULONG *pulSize)
{
    int ret = RETURN_ERR;
    char usedMem[TMP_BUFFER_SIZE] = {'\0'};
    if(NULL == pulSize)
    {
        return RETURN_ERR;
    }
    ret = execute("free -k | grep Mem |awk '{print$3}'", usedMem);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(usedMem, "%d", pulSize );
    }
    return ret;
}

INT platform_hal_GetFirmwareName (CHAR* pValue, ULONG maxSize)
{
    char firmwareName[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("grep 'imagename' /version.txt", firmwareName);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, firmwareName, strlen(firmwareName));
    }
    return ret;
}

INT platform_hal_SetDeviceCodeImageValid(BOOLEAN flag)
{
    return RETURN_OK;
}

INT platform_hal_SetLowPowerModeState (PPSM_STATE pState)
{
    return RETURN_ERR;
}

INT platform_hal_getFactoryCmVariant (char *pValue)
{
    return RETURN_ERR;
}

UINT platform_hal_getFanSpeed (unsigned int fanIndex)
{
    return RETURN_FAILURE;
}
UCHAR platform_hal_getFanStatus (unsigned int fanIndex)
{
    return RETURN_ERR;
}

INT platform_hal_GetBaseMacAddress(CHAR *pValue)
{
    execute_cmd("ifconfig erouter0 | grep HWaddr | cut -d ' ' -f7",pValue);
    return RETURN_OK;
}

INT platform_hal_GetSerialNumber(CHAR* pValue)
{
    char sn[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue)
    {
        return RETURN_ERR;
    }
    ret = execute("cat /sys/devices/soc0/serial_number", sn);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sn, strlen(sn) + 1);
    }
    return ret;
}

INT platform_hal_GetTelnetEnable(BOOLEAN *pFlag)
{
    return RETURN_OK;
}

INT platform_hal_SetTelnetEnable(BOOLEAN Flag)
{
    return RETURN_OK;
}

INT platform_hal_GetSSHEnable(BOOLEAN *pFlag)
{
   return RETURN_OK;
}

INT platform_hal_SetSSHEnable(BOOLEAN Flag)
{
    return RETURN_OK;
}

UINT platform_hal_getRPM (unsigned int fanIndex)
{
    if (fanIndex > 0)
     return RETURN_OK;
    else
     return RETURN_ERR;
}

INT platform_hal_GetWebAccessLevel (int userIndex, int ifIndex, unsigned long *pValue)
{
   if (pValue > 0)
    return RETURN_OK;
   else
    return RETURN_ERR;
}

INT platform_hal_GetWebUITimeout (unsigned long *pValue)
{
   if (pValue > 0)
    return RETURN_OK;
   else
    return RETURN_ERR;
}

INT platform_hal_setFactoryCmVariant (char *pValue)
{
    return RETURN_ERR;
}

INT platform_hal_setFanMaxOverride (unsigned char bOverrideFlag, unsigned int fanIndex)
{
    return RETURN_OK;
}

INT platform_hal_GetDeviceConfigStatus(CHAR *pValue)
{
    strlcpy(pValue, "Complete",10);
    return RETURN_OK;
}

INT platform_hal_GetMemoryPaths (RDK_CPUS index, PPLAT_PROC_MEM_INFO *ppinfo)
{
    return RETURN_ERR;
}

INT platform_hal_getTimeOffSet(CHAR *pValue)
{
    char timeOffSet[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    ret = execute(" date '+%z' ",timeOffSet);
    if(RETURN_OK != ret)
    {
       printf("\nError %s\n", __func__);
    }
    else
    {
       strlcpy(pValue, timeOffSet, strlen(timeOffSet));
    }
    return ret;
}

INT platform_hal_SetDeviceCodeImageTimeout(INT seconds)
{
    char devImgTimeout[TMP_BUFFER_SIZE] = {'\0'};
    char timeoutVal[10] = {'\0'};
    int ret = RETURN_ERR,ret1 = RETURN_ERR;
    ret = execute(" sed -i '1i watchdog-timeout  = 30' /etc/watchdog.conf ",devImgTimeout);
    ret1 = execute("cat /etc/watchdog.conf | sed -n '1p' | awk -F'[ ]' '{ print $4}'",timeoutVal);
     if(RETURN_OK != ret)
    {
       printf("\nError %s\n", __func__);
    }
    else
    {
       strlcpy(seconds, timeoutVal, strlen(timeoutVal) + 1);
    }
    return ret;
}

INT platform_hal_setLed (PLEDMGMT_PARAMS pValue)
{
   char cmdbuf[1024] = {'\0'};
   int ret;
   pValue->LedColor = LED_GREEN;
   if(pValue->State <= 0 )
   {
       snprintf(cmdbuf,sizeof(cmdbuf),"echo 255 > %s",LED_2G_BRIGHTNESS);
       pValue->State = 1;
       system(cmdbuf);
       fprintf(stderr,"%s %d\n","****LED ON**** \n",pValue->State);
    }
   else
   {
       snprintf(cmdbuf,sizeof(cmdbuf),"echo 0  > %s",LED_2G_BRIGHTNESS);
       pValue->State = 0;
       system(cmdbuf);
       fprintf(stderr,"%s %d\n","****LED OFF**** \n",pValue->State);
   }
   pValue->Interval = 5;
   return RETURN_OK;
}

INT platform_hal_SetWebAccessLevel (int userIndex, int ifIndex, unsigned long value)
{
    return RETURN_OK;
}

INT platform_hal_SetWebUITimeout (unsigned long value)
{
    return RETURN_OK;
}

INT platform_hal_GetRouterRegion(CHAR* pValue)
{
    char getRouterReg[TMP_BUFFER_SIZE] = {0};
    int ret = 0;
    if (pValue == NULL)
    {
        return RETURN_ERR;
    }
    ret  = execute("cfg80211tool wifi0 getCountry",getRouterReg);
    if(RETURN_OK != ret)
    {
        return RETURN_ERR;
    }
    else
    {
        strlcpy(pValue,getRouterReg,sizeof(getRouterReg));
    }

   return ret;
}

/* Utility apis to return common parameters from firewall_lib.c */
char *get_current_wan_ifname()
{
    return "0";
}

INT platform_hal_GetDhcpv4_Options ( dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
    if ((req_opt_list == NULL) || (send_opt_list == NULL))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

INT platform_hal_GetSNMPEnable(CHAR* pValue)
{
    char freeMem[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    ret = execute("systemctl status snmpd.service | awk '/Active:/{print $2}'", freeMem);
    if(RETURN_OK != ret)
    {
        printf("Error:%s", __func__);
        return RETURN_ERR;
    }
    if( 0 == strcmp( freeMem, "active" ) )
    {
        strlcpy(pValue, "started",10);
    }
    else
    {
        strlcpy(pValue, "stopped",10);
    }
    return ret;
}

INT platform_hal_SetSNMPEnable(CHAR* pValue)
{
    char freeMem[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    ret = execute("systemctl status snmpd.service | awk '/Active:/{print $2}'", freeMem);
    if( 0 == strcmp( freeMem, "active" ) )
    {
        ret = system("systemctl stop snmpd.service");
        strlcpy(pValue, "stopped",10);
    }
    else
    {
        ret = execute("systemctl start snmpd.service", freeMem);
        strlcpy(pValue, "started",10);
    }
    return ret;
}

INT platform_hal_SetSNMPOnboardRebootEnable(CHAR* pValue)
{
    char freeMem[TMP_BUFFER_SIZE] = {'\0'};
    char buf[TMP_BUFFER_SIZE] = {'\0'};
    char str1[TMP_BUFFER_SIZE] = {'\0'};
    int ret = RETURN_ERR;
    int ret1 = RETURN_ERR;
    if(NULL == pValue)
    {
      return RETURN_ERR;
    }
    if(strstr(pValue,"enable"))
    {
       snprintf(buf,sizeof(buf),"syscfg set snmp-onboard-reboot enable");
       system(buf);
       snprintf(buf,sizeof(buf),"syscfg get snmp-onboard-reboot");
       ret=execute(buf, freeMem);
       if(RETURN_OK != ret)
       {
          return RETURN_ERR;
       }
       if(strstr(freeMem,"enable"))
       {
           system("dmcli eRT setv Device.DeviceInfo.X_RDKCENTRAL-COM_LastRebootReason string SNMPOnboardEnable");
           snprintf(str1,sizeof(str1),"reboot");
           ret1 = execute(str1,freeMem);
           if(RETURN_OK != ret1)
           {
              return RETURN_ERR;
           }
      }
    }
    else
    {
       snprintf(str1,sizeof(str1),"syscfg set snmp-onboard-reboot disable");
       ret = execute(str1, freeMem);
       if(RETURN_OK != ret)
       {
          return RETURN_ERR;
       }
    }
   return RETURN_OK;
}

INT platform_hal_StartMACsec(INT ethPort, INT timeoutSec)
{
    return RETURN_ERR;
}

INT platform_hal_StopMACsec(INT ethPort)
{
    return RETURN_ERR;
}

INT platform_hal_GetMACsecEnable(INT ethPort, BOOLEAN *pFlag)
{
    return RETURN_ERR;
}

INT platform_hal_SetMACsecEnable(INT ethPort, BOOLEAN Flag)
{
    return RETURN_ERR;
}

/*
 * add_dhcp_opt_to_list ()
 * @description: This function add DHCP SEND/REQUEST option and option value
                 to the to a list that is passed to this function as argument.
 * @params     : opt_list - input list to add a node
               : opt - DHCP option tag eg: 43, 60
               : opt_val - DHCP option value
 * @return     : RETURN_OK or RETURN_ERR
 *
 */
static int add_dhcp_opt_to_list (dhcp_opt_list ** opt_list, int opt, char * opt_val)
{
    if ((opt_list == NULL) || (opt <= 0) ||(opt >= DHCPV4_OPT_END) )
    {
        return RETURN_ERR;
    }

    dhcp_opt_list * new_dhcp_opt = malloc (sizeof(dhcp_opt_list));
    if (new_dhcp_opt == NULL)
    {
        return RETURN_ERR;
    }
    memset (new_dhcp_opt, 0, sizeof(dhcp_opt_list));

    new_dhcp_opt->dhcp_opt = opt;
    new_dhcp_opt->dhcp_opt_val = opt_val;

    if (*opt_list != NULL)
    {
        new_dhcp_opt->next = *opt_list;
    }
    *opt_list = new_dhcp_opt;

    DHCP_DBG_PRINT("%s %d: Added %d to list\n", __FUNCTION__, __LINE__, opt);
    dhcp_opt_list * t = *opt_list;
    while(t)
    {
        DHCP_DBG_PRINT("%d ", t->dhcp_opt);
        t = t->next;
    }
    DHCP_DBG_PRINT("\n");

    return RETURN_OK;
}
/*
 * free_dhcp_opt_list ()
 * @description: This function is to free all nodes in linked list created to hold dhcp options.
 * @params     : opt_list - list to free
 * @return     : no return
 *
 */
void free_dhcp_opt_list (dhcp_opt_list * opt_list)
{
    dhcp_opt_list * tmp_node = NULL;

    if (opt_list == NULL)
        return;

    while (opt_list)
    {
        tmp_node = opt_list;
        opt_list = opt_list->next;
        if (tmp_node->dhcp_opt_val)
        {
            // DHCP opt will have opt_val
            free(tmp_node->dhcp_opt_val);
        }
        free(tmp_node);
    }

}

int ascii_to_hex (char *in, char *out, int size)
{
    int i = 0;

    if (size < (strlen(in) * 2) + 2)
        return 0;

    memset (out, 0, size);
    for (i = 0; *in; i++, in++)
    {
        snprintf((out+i*2), size-i*2, "%02X", *in);
    }

    return i*2;
}

/*
 * add_dhcpv6_option_17 ()
 * @description: This function add DHCP SEND option 17
                 to the to a list that is passed to this function as argument.
 * @params     : v4_send_opt_list - list to update option 17
 * @return     : RETURN_OK or RETURN_ERR
 *
 */
static int add_dhcpv6_option_17 (dhcp_opt_list **send_opt_list)
{
    char buff[512], line[128], mode[16], subop[32], value[64], *opt_val;
    char tmp[256], hex[128];
    int len;
    FILE *fp;

    if(!(fp = fopen(DHCP_VENDOR_OPTION_FILE, "r")))
    {
        DHCP_DBG_PRINT("returning since vendor option file is not present %s.\n", __FUNCTION__);
        return RETURN_OK;
    }

    //Using default Option17 value
    strlcpy(buff, DHCPV6_OPT_VAL_17, sizeof(DHCPV6_OPT_VAL_17));

    while (fgets(line, sizeof(line), fp))
    {
        sscanf(line, "%s  %s %s", mode, subop, value);

        memset (tmp, 0, sizeof(tmp));
        if (!strncmp(subop, "SUBOPTION2", 10))
        {
            len = ascii_to_hex(value, hex, sizeof(hex));
            snprintf(tmp, sizeof(tmp), "0002%04X%s", len, hex);
            strlcat(buff, tmp, sizeof(buff));
        }
        else if (!strncmp(subop, "SUBOPTION3", 10))
        {
            if (!strcmp(mode, "ETHWAN"))
            {
                len = ascii_to_hex(value, hex, sizeof(hex));
                snprintf(tmp, sizeof(tmp), "0002%04X%s", len, hex);
                strlcat(buff, tmp, sizeof(buff));
            }
        }
    }

    fclose(fp);

    if(!(opt_val = malloc(strlen(buff) + 1)))
        return RETURN_ERR;

    memset (opt_val, 0, strlen(buff) + 1);
    strlcpy(opt_val, buff, strlen(buff));

    if (add_dhcp_opt_to_list(send_opt_list, DHCPV6_OPT_17, opt_val) != RETURN_OK)
        return RETURN_ERR;

    return RETURN_OK;
}

INT platform_hal_GetDhcpv6_Options ( dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
    int ret;

    if (!req_opt_list || !send_opt_list)
        return RETURN_ERR;

    do
    {
        // Request options
        if ((ret=add_dhcp_opt_to_list(req_opt_list, DHCPV6_OPT_5, NULL)) != RETURN_OK)     // IA Address Option
            break;
        if ((ret=add_dhcp_opt_to_list(req_opt_list, DHCPV6_OPT_23, NULL)) != RETURN_OK)    // DNS
            break;
        if ((ret=add_dhcp_opt_to_list(req_opt_list, DHCPV6_OPT_24, NULL)) != RETURN_OK)    // Optional Domain Name List
            break;

        // SEND OPTION addition
        if ((ret=add_dhcp_opt_to_list(send_opt_list, DHCPV6_OPT_25, strdup(V6_PREFIX_CONFIG))) != RETURN_OK)    // Prefix Delegation Option
            break;
        if ((ret=add_dhcp_opt_to_list(send_opt_list, DHCPV6_OPT_16, strdup(DHCPV6_OPT_VAL_16))) != RETURN_OK)    // Vendor Class Option
            break;
        if ((ret=add_dhcpv6_option_17(send_opt_list)) != RETURN_OK)  // OPTION_VENDOR_OPTS
            break;
    }while(0);

    if(ret!=RETURN_OK)
    {
        free_dhcp_opt_list (*req_opt_list);
        *req_opt_list = NULL;
        free_dhcp_opt_list (*send_opt_list);
        *send_opt_list = NULL;
         return RETURN_ERR;
    }

     return RETURN_OK;
}


INT platform_hal_GetMACsecOperationalStatus(INT ethPort, BOOLEAN *pFlag)
{
    return RETURN_ERR;
}

INT platform_hal_getCMTSMac(char *pValue)
{
   return RETURN_OK;
}

INT platform_hal_getLed (PLEDMGMT_PARAMS F515pValue)
{
   PLEDMGMT_PARAMS ledMgmt = { 0 };
   char cmdbuf[TMP_BUFFER_SIZE] = {'\0'};
   int ret = RETURN_ERR;
   ret = execute("cat /sys/devices/platform/soc/soc:leds/leds/led0_2g/brightness", cmdbuf);
   if (RETURN_OK != ret)
   {
       printf("Error:%s", __func__);
        return RETURN_ERR;
   }
   else
    {
       strlcpy(F515pValue->State, cmdbuf, strlen(cmdbuf));
    }
    return ret;
}

INT platform_hal_ClearResetCount (unsigned char bFlag)
{
  if(0 != bFlag)
    {
        return RETURN_ERR;
    }
    int ret;
    int written_value;
    FILE *pdbFile = 0;
    char buf[5]={0};
    char cmdbuf[5]={0};
    snprintf(cmdbuf,sizeof(cmdbuf),"echo 0 > %s",FACTORY_RESET_COUNT_FILE);
    FILE *pipefd=popen(cmdbuf,"r");
    pclose(pipefd);
    pdbFile = fopen(FACTORY_RESET_COUNT_FILE, "r");
    if(pdbFile != 0)
    {
      fread(buf,sizeof(buf),1,pdbFile);
      fclose(pdbFile);
      char *pos;
      if(NULL != (pos=strchr(buf, '\n')))
      {
          *pos = '\0';
      }
      written_value = atoi(buf);
    }
    if (written_value == 0)
    {
       return RETURN_OK;
    }
    return RETURN_ERR;
}

INT platform_hal_PandMDBInit (void)
{
   return RETURN_OK;
}

INT platform_hal_resetDscpCounts (WAN_INTERFACE interfaceType)
{
   return RETURN_OK;
}
INT platform_hal_setDscp (WAN_INTERFACE interfaceType,TRAFFIC_CNT_COMMAND cmd,char * pDscpVals)
{
   return RETURN_OK;
}

INT platform_hal_getDscpClientList (WAN_INTERFACE interfaceType, pDSCP_list_t pDSCP_List)
{
   return RETURN_OK;
}

INT platform_hal_GetFactoryResetCount(ULONG *pulSize)
{
    if(NULL == pulSize)
    {
        return RETURN_ERR;
    }
    FILE *pdbFile = NULL;
    char buf[5]={0};
    pdbFile = fopen(FACTORY_RESET_COUNT_FILE, "r");
    if(pdbFile != NULL)
    {
      fread(buf,sizeof(buf),1,pdbFile);
      fclose(pdbFile);
      *pulSize = atoi(buf);
    }
    else
    {
       *pulSize = 0;
    }
    return RETURN_OK;
}

INT platform_hal_DocsisParamsDBInit(void)
{
    return RETURN_OK;
}

INT platform_hal_SetFanSpeed(ULONG SpeeddInRpms)
{
    //set the fan speed
    return RETURN_OK;
}

INT platform_hal_GetChipTemperature(UINT chipIndex, ULONG *pTempValue)
{
    return RETURN_FAILURE;
}
