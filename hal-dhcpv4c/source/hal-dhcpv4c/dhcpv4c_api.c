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

/**********************************************************************

    module: dhcpv4c_api.c

        For CCSP Component: DHCPV4-Client Status

    ---------------------------------------------------------------

    description:

        This header file gives the function call prototypes and
        structure definitions used for the RDK-Broadband
        DHCPv4 Client Status abstraction layer

        NOTE:
        THIS VERSION IS AN EARLY DRAFT INTENDED TO GET COMMENTS FROM COMCAST.
        TESTING HAS NOT YET BEEN COMPLETED.

    ---------------------------------------------------------------

    environment:

    ---------------------------------------------------------------

    author:

        Cisco

**********************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "dhcp4cApi.h"
#include "dhcpv4c_api.h"

#define UPTIME_FILE_PATH        "/proc/uptime"
#define MAX_LINE_SIZE           64
#define Init                    1
#define Select                  2
#define Request                 3
#define Rebind                  4
#define Bound                   5
#define Renew                   6
#define None                    0

static int dhcpv4c_get_up_time(unsigned int *up_time)
{
    FILE *fp = NULL;
    char line[MAX_LINE_SIZE] = {0};
    char *ret_val = NULL;
    char *context = NULL;

    /* This file contains two numbers: the uptime of the system (seconds), and the amount of time spent in idle process (seconds).
     * We care only for the first one */
    fp = fopen(UPTIME_FILE_PATH, "r");
    if (fp == NULL)
    {
        return -1;
    }

    ret_val = fgets(line, MAX_LINE_SIZE, fp);
    if (ret_val == NULL)
    {
        fclose(fp);
        return -1;
    }

    /* Extracting the first token (number of up-time in seconds). */
    ret_val = strtok_r(line, " .", &context);
    /* we need only the number of seconds */
    *up_time = atoi(ret_val);
    fclose(fp);
    return 0;
}

/* dhcpv4c_get_ert_lease_time() function */
/*
 * @description Gets the E-Router Offered Lease Time
 * @param
 *    pValue - Value in Seconds.
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_lease_time(UINT *pValue)
{
    char buf[256] = {0};
    FILE *fp = NULL;

    if (pValue == NULL)
    {
        return STATUS_FAILURE;
    }

    fp = popen("sysevent get ipv4_erouter0_lease_time", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fp);
    pclose(fp);
    *pValue = atoi(buf);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_remain_lease_time() function */
/*
 * @description Gets the E-Router Remaining Lease Time
 * @param
 *    pValue - Value in Seconds.
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_remain_lease_time(UINT *pValue)
{
    char buf[256] = {0};
    FILE *fr = NULL;
    unsigned lease_time = 0, start_time = 0, up_time = 0;

    if (pValue == NULL)
    {
       return STATUS_FAILURE;
    }

    fr = popen("sysevent get ipv4_erouter0_lease_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    lease_time = atoi(buf);
    memset(buf, 0, sizeof(buf));

    fr = popen("sysevent get ipv4_erouter0_start_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    start_time = atoi(buf);
    dhcpv4c_get_up_time(&up_time);
    *pValue = lease_time - (up_time - start_time);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_remain_renew_time() function */
/*
 * @description Gets the E-Router Interface Remaining Time to Renew
 * @param
 *    pValue - Value in Seconds.
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_remain_renew_time(UINT *pValue)
{
    char buf[256] = {0};
    FILE *fr = NULL;
    unsigned lease_time = 0, start_time = 0, up_time = 0, renew_time = 0;

    if (pValue == NULL)
    {
        return STATUS_FAILURE;
    }

    fr = popen("sysevent get ipv4_erouter0_lease_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    lease_time = atoi(buf);
    renew_time = lease_time / 2;
    memset(buf, 0, sizeof(buf));

    fr = popen("sysevent get ipv4_erouter0_start_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    start_time = atoi(buf);
    dhcpv4c_get_up_time(&up_time);
    *pValue = renew_time - (up_time - start_time);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_remain_rebind_time() function */
/*
 * @description Gets the E-Router Interface Remaining Time to Rebind
 * @param
 *    pValue - Value in Seconds.
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_remain_rebind_time(UINT *pValue)
{
    char buf[256] = {0};
    FILE *fr = NULL;
    unsigned lease_time = 0, start_time = 0, up_time = 0, rebind_time = 0;

    if (pValue == NULL)
    {
        return STATUS_FAILURE;
    }

    fr = popen("sysevent get ipv4_erouter0_lease_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    lease_time = atoi(buf);
    rebind_time = (lease_time * 7) / 8;
    memset(buf, 0, sizeof(buf));

    fr = popen("sysevent get ipv4_erouter0_start_time", "r");
    if (fr == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(buf, sizeof(buf), fr);
    pclose(fr);
    start_time = atoi(buf);
    dhcpv4c_get_up_time(&up_time);
    *pValue = rebind_time - (up_time - start_time);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_config_attempts() function */
/*
 * @description Gets the E-Router Number of Attemts to Configure.
 * @param
 *    pValue - Count.
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_config_attempts(INT *pValue)
{
    FILE *fp = NULL;
    FILE *fp1 = NULL;
    char ifName[64] = {0};
    char *context = NULL;
    char cmd[128] = {0};
    char cmdbuf[128] = {0};

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL )
    {
        return STATUS_FAILURE;
    }

    fgets(ifName, sizeof(ifName), fp);
    pclose(fp);
    strtok_r(ifName, "\n", &context);
    snprintf(cmd, sizeof(cmd), "cat /sys/class/net/%s/carrier_down_count", ifName);

    fp1 = popen(cmd, "r");
    if (fp1 == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp1);
    *pValue = atoi(cmdbuf);
    pclose(fp1);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_ifname() function */
/*
 * @description Gets the E-Router Interface Name.
 * @param
 *    pName - Interface Name (e.g. ert0)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_ifname(CHAR *pName)
{
    FILE *fp = NULL;
    char *context = NULL;

    if (pName == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(pName, 10, fp);
    strtok_r(pName, "\n", &context);
    pclose(fp);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_fsm_state() function */
/*
 * @description Gets the E-Router DHCP State
 * @param
 *    pValue - State of the DHCP (RENEW/ACQUIRED etc.)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 *
 * Retrieves the status of client,The ip address are assigned to the client by dhcp-server and puts the state in bound,
 * if the IP is not assigned, by default it is in Init state
 * Init                  = 1
 * Selecting             = 2
 * Bound                 = 5
 */

INT dhcpv4c_get_ert_fsm_state(INT *pValue)
{
    FILE *fp = NULL;
    FILE *fp1 = NULL;
    char ifName[20] = {0};
    char *context = NULL;
    char cmd[128] = {0};
    char buf[128] = {0};

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(ifName, sizeof(ifName), fp);
    pclose(fp);
    strtok_r(ifName, "\n", &context);
    snprintf(cmd, sizeof(cmd), "sysevent get ipv4_%s_dhcp_state", ifName);

    fp1 = popen(cmd, "r");
    if (fp1)
    {
        fgets(buf, sizeof(buf), fp1);
        if (strstr(buf, "init"))
        {
            *pValue = Init;
        }
        else if (strstr(buf, "select"))
        {
            *pValue = Select;
        }
        else if (strstr(buf, "request"))
        {
            *pValue = Request;
        }
        else if (strstr(buf, "rebind"))
        {
            *pValue = Rebind;
        }
        else if (strstr(buf, "bound"))
        {
            *pValue = Bound;
        }
        else if (strstr(buf, "renew"))
        {
            *pValue = Renew;
        }
        else
        {
            *pValue = None;
        }
        pclose(fp1);
        return STATUS_SUCCESS;
    }

    return STATUS_FAILURE;
}

/* dhcpv4c_get_ert_ip_addr() function */
/*
 * @description Gets the E-Router Interface IP Address
 * @param
 *    pValue - IP Address (of the Interface)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_ip_addr(UINT *pValue)
{
    FILE *fp = NULL;
    FILE *fp1 = NULL;
    char ifName[64] = {0};
    char *context = NULL;
    char cmd[128] = {0};
    char cmdbuf[128] = {0};
    in_addr_t addr;

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(ifName, sizeof(ifName), fp);
    pclose(fp);
    strtok_r(ifName, "\n", &context);
    snprintf(cmd, sizeof(cmd), "ifconfig %s | grep -m1 inet |awk '{print $2}' | awk -F ':' '{print $2} '", ifName);

    fp1 = popen(cmd, "r");
    if (fp1 == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp1);
    addr = inet_addr(cmdbuf);
    *pValue = addr;
    pclose(fp1);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_mask() function */
/*
 * @description Gets the E-Router Subnet Mask.
 * @param
 *    pValue - Subnet Mask (bitmask)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_mask(UINT *pValue)
{
    FILE *fp = NULL;
    FILE *fp1 = NULL;
    char ifName[64] = {0};
    char *context = NULL;
    char cmd[128] = {0};
    char cmdbuf[128] = {0};
    in_addr_t addr;

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(ifName, sizeof(ifName), fp);
    pclose(fp);
    strtok_r(ifName, "\n", &context);
    snprintf(cmd, sizeof(cmd), "ifconfig %s| awk '/Mask/{print $4}'| awk -F ':' '{print $2}'", ifName);

    fp1 = popen(cmd, "r");
    if (fp1 == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp1);
    addr = inet_addr(cmdbuf);
    *pValue = addr;
    pclose(fp1);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_gw() function */
/*
 * @description Gets the E-Router Gateway IP Address
 * @param
 *    pValue - IP Address (of the Gateway)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_gw(UINT *pValue)
{
    FILE *fp = NULL;
    FILE *fp1 = NULL;
    char ifName[64] = {0};
    char *context = NULL;
    char cmd[128] = {0};
    char cmdbuf[128] = {0};
    in_addr_t addr;

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(ifName, sizeof(ifName), fp);
    pclose(fp);
    strtok_r(ifName, "\n", &context);
    snprintf(cmd, sizeof(cmd), "route -n | grep -m1 %s| awk '{print $2}'", ifName);

    fp1 = popen(cmd, "r");
    if (fp1 == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp1);
    addr = inet_addr(cmdbuf);
    *pValue = addr;
    pclose(fp1);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_dns_svrs() function */
/*
 * @description Gets the E-Router List of DNS Servers
 * @param
 *    pList - List of IP Address (of DNS Servers)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_dns_svrs(dhcpv4c_ip_list_t *pList)
{
    FILE *fp = NULL;
    char cmdbuf[128] = {0};
    char *context = NULL;
    char *t = NULL;
    int i = 0;
    in_addr_t addr;

    if (pList == NULL)
    {
        return STATUS_FAILURE;
    }

    fp = popen("cat /etc/resolv.conf| awk '{print $2}'| tail -2", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp);
    t = strtok_r(cmdbuf, ",", &context);
    while (t != NULL && i < 4)
    {
        /* max no.of dns servers possible to store in list */
        addr = inet_addr(t);
        pList->addrs[i] = addr;
        t = strtok_r(NULL, "\n", &context);
        i++;
    }

    pList->number = i;
    pclose(fp);
    return STATUS_SUCCESS;
}

/* dhcpv4c_get_ert_dhcp_svr() function */
/*
 * @description Gets the E-Router DHCP Server IP Address
 * @param
 *    pValue - IP Address (of DHCP Server)
 * @return The status of the operation.
 * @retval STATUS_SUCCESS if successful.
 * @retval STATUS_FAILURE if any error is detected
 *
 * @note This function must not suspend and must not invoke any blocking system
 * calls. It should probably just send a message to a driver event handler task.
 */

INT dhcpv4c_get_ert_dhcp_svr(UINT *pValue)
{
    FILE *fp = NULL;
    char *context = NULL;
    char cmdbuf[128] = {0};
    in_addr_t addr;

    if (pValue == NULL)
    {
        printf("Memory allocation failed, %s \n", __FUNCTION__);
        return STATUS_FAILURE;
    }

    fp = popen("sysevent get ipv4_erouter0_dhcp_server", "r");
    if (fp == NULL)
    {
        return STATUS_FAILURE;
    }

    fgets(cmdbuf, sizeof(cmdbuf), fp);
    strtok_r(cmdbuf, " ", &context);
    addr = inet_addr(cmdbuf);
    *pValue = addr;
    pclose(fp);
    return STATUS_SUCCESS;
}
