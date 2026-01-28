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

    File: ccsp_hal_ethsw.c

        For CCSP Component:  Ccsp Provisioning & Managment

    ---------------------------------------------------------------

    description:

        This is the stub implementation of Ethernet Switch control.

    ---------------------------------------------------------------

    environment:

        platform dependent

    ---------------------------------------------------------------

    author:

        Cisco


    ---------------------------------------------------------------

    author:

        Ding Hua

    ---------------------------------------------------------------

    revision:

        02/28/2013  initial revision.

**********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <stdbool.h>
#include <errno.h>
#include "ccsp_hal_ethsw.h"

/**********************************************************************
                    DEFINITIONS
**********************************************************************/

#define CcspHalEthSwTrace(msg)                     printf("%s - ", __FUNCTION__); printf msg;
#define ETHSW_MAX_BUF_SIZE 1024
#define MACADDRESS_SIZE 6
#define ETH_WAN_INTERFACE  "erouter0"
#define LM_ARP_ENTRY_FORMAT  "%63s %63s %63s %63s %17s %63s"
static pthread_t ethsw_tid;
static int hal_init_done = 0;
appCallBack ethWanCallbacks;
static int ethWanCallback_registered = 0;
#define ETH_INITIALIZE  "/tmp/ethagent_initialized"
#define LINK_VALUE_SIZE  50
#if defined(_PLATFORM_IPQ807x)
#define ETH_WAN_IFNAME   "eth4"
#else
#define ETH_WAN_IFNAME   "eth0"
#endif
#define ETHSW_LINK_10G_SPEED   10000
#define ETHSW_LINK_5G_SPEED    5000
#define ETHSW_LINK_2_5G_SPEED  2500
#define ETHSW_LINK_1G_SPEED    1000
#define ETHSW_LINK_100MB_SPEED 100
#define ETHSW_LINK_10MB_SPEED  10
#define ETHSW_LINK_NULL_SPEED  0
#define ETH_WAN_LINK_UP        1
#define ETH_WAN_LINK_DOWN      0
#define ETHSW_PATHSIZE   50
#define ETHSW_BUF_SIZE   128
#define ETHSW_SDSIZE     6
#define ETHSW_OPSIZE     15
#define ETHSW_OUTSIZE    10
static bool ethwan_enabled = 1;
/**********************************************************************
                            MAIN ROUTINES
**********************************************************************/

CCSP_HAL_ETHSW_ADMIN_STATUS admin_status;

int is_interface_exists(const char *fname)
{
    FILE *file = fopen(fname, "r");
    if (file)
    {
      fclose(file);
      return 1;
    }
    return 0;
}

void get_ifname_for_port(CCSP_HAL_ETHSW_PORT portnumber, char *buffer, int *buflen)
{
    /* TODO: Check for configuring any port from eth1 to eth5 as "erouter0" */
    if (portnumber <= 5)
    {
        snprintf(buffer, 5, "eth%d", portnumber);
        *buflen = 4;
    }
}

static int execute(char *command, char *result, int size)
{
    char output[ETHSW_BUF_SIZE] = {0};
    char *str = NULL, *pos = NULL;
    FILE *fp = NULL;

    fp = popen(command, "r");
    if (fp == NULL)
    {
        printf("Failed to run command\n");
        return RETURN_ERR;
    }

    /* only the first line of the output is of interest */
    fgets(output, sizeof(output) - 1, fp);
    if ((pos = strchr(output, '\n')) != NULL)
    {
        *pos = '\0';
    }

    str = strstr(output, ":");
    if (str != NULL)
    {
        strlcpy(result, (str + 1), size);
    }
    else
    {
        strlcpy(result, output, size);
    }
    pclose(fp);
    return RETURN_OK;
}

static int ssdk_execute(char *command, const char* pattern, char *result, int size)
{
    char output[ETHSW_BUF_SIZE] = {0};
    char* start = NULL;
    FILE *fp = NULL;
    int len = 0;

    fp = popen(command, "r");
    if (fp == NULL)
    {
        printf("Failed to run command\n");
        return RETURN_ERR;
    }

    while (fgets(output, sizeof(output), fp))
    {
        if(strstr(output, "SSDK Init OK!"))
        {
            start = strstr(output,pattern);
            if(start != NULL)
            {
                start += strlen(pattern);
                strlcpy(result,start, size-1 );
                result[size-1] = '\0';

                len = strlen(result);
                if(len > 0 && result[len -1] == "\n")
                {
                    result[len-1] = '\0';
                }
            }
            else
            {
                result[0] = '\0';
            }
            break;
        }
    }
    pclose(fp);

    return RETURN_OK;
}

int CcspHalEthSwGetEthPortStats(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETH_STATS pStats)
{
    FILE *fp = NULL;
    struct PortStats
    {
        char rx_pacout[15];
        char rx_bytout[15];
        char rx_errout[15];
        char rx_dropout[15];
        char tx_pacout[15];
        char tx_bytout[15];
        char tx_errout[15];
        char tx_dropout[15];
        char rx_mcpkts[10];
        char tx_mcpkts[10];
        char rx_bcpkts[10];
        char tx_bcpkts[10];
    };
    struct PortStats portstats;
    char path[100] = {0};
    char cmdbuf[50] = {0};
    int eth_if = 0, size = 0, rt2 = 0;
    char out_value[ETHSW_OUTSIZE] = {0};
    char *txt2 = NULL;

    CcspHalEthSwTrace(("port id %d", PortId));
    get_ifname_for_port(PortId, out_value, &size);
    snprintf(path, sizeof(path), "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);

    if (eth_if == 0)
    {
        return RETURN_ERR;
    }

    snprintf(path, sizeof(path), "ethtool --statistics %s | grep -i rx_unicast|awk '{print $2}'", out_value);
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/rx_packets", out_value);
    execute(cmdbuf, portstats.rx_pacout, sizeof(portstats.rx_pacout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/rx_bytes", out_value);
    execute(cmdbuf, portstats.rx_bytout, sizeof(portstats.rx_bytout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/rx_errors", out_value);
    execute(cmdbuf, portstats.rx_errout, sizeof(portstats.rx_errout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/rx_dropped", out_value);
    execute(cmdbuf, portstats.rx_dropout, sizeof(portstats.rx_dropout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/tx_packets", out_value);
    execute(cmdbuf, portstats.tx_pacout, sizeof(portstats.tx_pacout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/tx_bytes", out_value);
    execute(cmdbuf, portstats.tx_bytout, sizeof(portstats.tx_bytout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/tx_errors", out_value);
    execute(cmdbuf, portstats.tx_errout, sizeof(portstats.tx_errout));
    snprintf(cmdbuf, sizeof(cmdbuf), "cat /sys/class/net/%s/statistics/tx_dropped", out_value);
    execute(cmdbuf, portstats.tx_dropout, sizeof(portstats.tx_dropout));

    pStats->PacketsReceived = atoi(portstats.rx_pacout);
    pStats->BytesReceived = atoi(portstats.rx_bytout);
    pStats->ErrorsReceived = atoi(portstats.rx_errout);
    pStats->DiscardPacketsReceived = atoi(portstats.rx_dropout);
    pStats->PacketsSent = atoi(portstats.tx_pacout);
    pStats->BytesSent = atoi(portstats.tx_bytout);
    pStats->ErrorsSent = atoi(portstats.tx_errout);
    pStats->DiscardPacketsSent = atoi(portstats.tx_dropout);

    txt2 = (char *)malloc(12);
    rt2 = execute(path, txt2, 12);
    pStats->UnicastPacketsReceived = txt2 ? atoi(txt2) : 0;

    snprintf(path, sizeof(path), "cat /proc/net/netstat | tail -1 | awk '{print $4}'");
    execute(path, portstats.rx_mcpkts, sizeof(portstats.rx_mcpkts));
    snprintf(path, sizeof(path), "cat /proc/net/netstat | tail -1 | awk '{print $5}'");
    execute(path, portstats.tx_mcpkts, sizeof(portstats.tx_mcpkts));
    snprintf(path, sizeof(path), "cat /proc/net/netstat | tail -1 | awk '{print $6}'");
    execute(path, portstats.rx_bcpkts, sizeof(portstats.rx_bcpkts));
    snprintf(path, sizeof(path), "cat /proc/net/netstat | tail -1 | awk '{print $7}'");
    execute(path, portstats.tx_bcpkts, sizeof(portstats.tx_bcpkts));

    pStats->MulticastPacketsReceived = atoi(portstats.rx_mcpkts);
    pStats->MulticastPacketsSent = atoi(portstats.tx_mcpkts);
    pStats->BroadcastPacketsReceived = atoi(portstats.rx_bcpkts);
    pStats->BroadcastPacketsSent = atoi(portstats.tx_bcpkts);
    pStats->UnknownProtoPacketsReceived = 0;
    free(txt2);
    return RETURN_OK;
}

void *ethsw_thread_main(void *context __attribute__((unused)))
{
    FILE *fp = NULL;
    char command[ETHSW_BUF_SIZE] = {0};
    char *pLink = NULL;
    char previousLinkDetected[10] = "no";
    int timeout = 0, file = 0;
    char buff[ETHSW_PATHSIZE] = {0};
    int count = 0;
    if (buff == NULL)
    {
        return RETURN_ERR;
    }

    while(timeout != 180)
    {
        if (file == access(ETH_INITIALIZE, R_OK))
        {
            CcspHalEthSwTrace(("Eth agent initialized \n"));
            break;
        }
        else
        {
            timeout = timeout + 1;
            sleep(1);
        }
    }

   /* Waiting for 25sec for Link status to Up and erouter ip, so that it has
    * enough time to send message to wanmanager.
    */
    sleep(25);
    while(1)
    {
        memset(buff, 0, sizeof(buff));
        snprintf(command, ETHSW_BUF_SIZE, "ethtool erouter0 | grep \"Link detected\" | cut -d ':' -f2 | cut -d ' ' -f2");
        fp = popen(command, "r");
        if (fp == NULL)
        {
            continue;
        }

        while(fgets(buff, ETHSW_PATHSIZE, fp) != NULL)
        {
            pLink = strchr(buff, '\n');
            if (pLink)
            {
                *pLink = '\0';
            }
        }
        pclose(fp);

        if (strcmp(buff, (const char *)previousLinkDetected))
        {
            if (strcmp(buff, "yes") == 0)
            {
                CcspHalEthSwTrace(("send_link_event: Got Link UP Event\n"));
                if (ethWanCallback_registered && ethwan_enabled)
                {
                    ethWanCallbacks.pGWP_act_EthWanLinkUP();
                }
            }
            else
            {
                CcspHalEthSwTrace(("send_link_event: Got Link DOWN Event\n"));
                if (ethWanCallback_registered && ethwan_enabled )
                {
                    ethWanCallbacks.pGWP_act_EthWanLinkDown();
                }
            }
            memset(previousLinkDetected, 0, sizeof(previousLinkDetected));
            strlcpy((char *)previousLinkDetected, buff, sizeof(previousLinkDetected));
        }
        sleep(5);
    }

    return NULL;
}

void GWP_RegisterEthWan_Callback(appCallBack *obj)
{
    if (obj == NULL)
    {
       ethWanCallback_registered = 0;
       return;
    }

    ethWanCallbacks.pGWP_act_EthWanLinkUP = obj->pGWP_act_EthWanLinkUP;
    ethWanCallbacks.pGWP_act_EthWanLinkDown = obj->pGWP_act_EthWanLinkDown;
    ethWanCallback_registered = 1;
    return;
}

INT GWP_GetEthWanInterfaceName(unsigned char *Interface, ULONG maxSize)
{
    if ((Interface == NULL) || (maxSize < (strlen(ETH_WAN_IFNAME) + 1)))
    {
        printf("ERROR: Invalid argument. \n");
        return RETURN_ERR;
    }
    snprintf(Interface, maxSize, "%s", ETH_WAN_IFNAME);
    return RETURN_OK;
}

/* CcspHalEthSwInit :  */
/*
 * @description Do what needed to intialize the Eth hal.
 * @param None
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwInit(void)
{
    int rc;
    if (hal_init_done)
    {
        return RETURN_OK;
    }

    /* Create thread to handle async events and callbacks. */
    rc = pthread_create(&ethsw_tid, NULL, ethsw_thread_main, NULL);
    if (rc != 0)
    {
        return RETURN_ERR;
    }
    hal_init_done = 1;
    return  RETURN_OK;
}

/* CcspHalEthSwGetPortStatus :  */
/*
 * @description Retrieve the current port status -- link speed, duplex mode, etc.
 *
 * @param PortId      -- Port ID as defined in CCSP_HAL_ETHSW_PORT
 * @param pLinkRate   -- Receives the current link rate, as in CCSP_HAL_ETHSW_LINK_RATE
 * @param pDuplexMode -- Receives the current duplex mode, as in CCSP_HAL_ETHSW_DUPLEX_MODE
 * @param pStatus     -- Receives the current link status, as in CCSP_HAL_ETHSW_LINK_STATUS
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */
INT CcspHalEthSwGetPortStatus(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETHSW_LINK_RATE pLinkRate, PCCSP_HAL_ETHSW_DUPLEX_MODE pDuplexMode, PCCSP_HAL_ETHSW_LINK_STATUS pStatus)
{
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *oper = (char*)malloc(ETHSW_OPSIZE);
    char *spd = (char*)malloc(ETHSW_SDSIZE);
    char *dup = (char*)malloc(ETHSW_SDSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    int eth_if = 0, size = 0, sp = 0;

    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
        get_ifname_for_port(PortId, out_value, &size);
        snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
        eth_if = is_interface_exists(path);
        if (eth_if == 0)
        {
            goto ethsw_err;
        }
        break;
    default:
        CcspHalEthSwTrace(("Unsupported port id %d\n", PortId));
        goto ethsw_err;
    }
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/operstate", out_value);
    execute(path, oper, ETHSW_OPSIZE);
    *pStatus = strstr(oper, "up") ? CCSP_HAL_ETHSW_LINK_Up : CCSP_HAL_ETHSW_LINK_Down;
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/duplex", out_value);
    execute(path, dup, ETHSW_SDSIZE);
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/speed", out_value);
    execute(path, spd, ETHSW_SDSIZE);
    sp = atoi(spd);

    switch (sp) {
    case ETHSW_LINK_10G_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_10Gbps;
        break;
    case ETHSW_LINK_5G_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_5Gbps;
        break;
    case ETHSW_LINK_2_5G_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_2_5Gbps;
        break;
    case ETHSW_LINK_1G_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_1Gbps;
        break;
    case ETHSW_LINK_100MB_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_100Mbps;
        break;
    case ETHSW_LINK_10MB_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_10Mbps;
        break;
    case ETHSW_LINK_NULL_SPEED:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_NULL;
        break;
    default:
        *pLinkRate = CCSP_HAL_ETHSW_LINK_Auto;
        break;
    }

    if (strstr(dup, "full"))
    {
        *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
    }
    else if (strstr(dup, "half"))
    {
        *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
    }
    else
    {
        *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Auto;
    }
    free(path);
    free(oper);
    free(dup);
    free(out_value);
    free(spd);
    return RETURN_OK;

ethsw_err:
    free(path);
    free(oper);
    free(dup);
    free(out_value);
    free(spd);
    return RETURN_ERR;
}

/*CcspHalEthSwGetPortCfg :  */
/*
 * @description Retrieve the current port config -- link speed, duplex mode, etc.
 *
 * @param PortId      -- Port ID as defined in CCSP_HAL_ETHSW_PORT
 * @param pLinkRate   -- Receives the current link rate, as in CCSP_HAL_ETHSW_LINK_RATE
 * @param pDuplexMode -- Receives the current duplex mode, as in CCSP_HAL_ETHSW_DUPLEX_MODE
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwGetPortCfg(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETHSW_LINK_RATE pLinkRate, PCCSP_HAL_ETHSW_DUPLEX_MODE pDuplexMode)
{
    char *command = (char*)malloc(ETHSW_PATHSIZE);
    char *spd = (char*)malloc(ETHSW_OPSIZE);
    char *dup = (char*)malloc(ETHSW_OPSIZE);
    int size = 0, eth_if = 0, sp = 0;

    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
        system("echo 1 >> /sys/ssdk/dev_id");
        break;
    default:
        CcspHalEthSwTrace(("Unsupported port id %d\n", PortId));
        goto ethsw_err;
    }

    // Get Duplex mode
    memset(command, 0, sizeof(command));
    snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port duplex get %d", PortId);
    if(ssdk_execute(command, "[duplex]:", dup, ETHSW_OPSIZE) == 0)
    {
        if(dup != NULL)
        {
            if (strstr(dup, "FULL"))
            {
                *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Full;
            }
            else if (strstr(dup, "HALF"))
            {
                *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Half;
            }
            else
            {
                *pDuplexMode = CCSP_HAL_ETHSW_DUPLEX_Auto;
            }
        }
    }

    // Get Link Speed
    memset(command, 0, sizeof(command));
    snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port speed get %d", PortId);
    if(ssdk_execute(command, "[speed]:", spd, ETHSW_OPSIZE) == 0)
    {
        if(spd != NULL)
        {
            sscanf(spd, "%d", &sp);
            switch (sp) 
            {
                case ETHSW_LINK_10G_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_10Gbps;
                    break;
                case ETHSW_LINK_5G_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_5Gbps;
                    break;
                case ETHSW_LINK_2_5G_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_2_5Gbps;
                    break;
                case ETHSW_LINK_1G_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_1Gbps;
                    break;
                case ETHSW_LINK_100MB_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_100Mbps;
                    break;
                case ETHSW_LINK_10MB_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_10Mbps;
                    break;
                case ETHSW_LINK_NULL_SPEED:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_NULL;
                    break;
                default:
                    *pLinkRate = CCSP_HAL_ETHSW_LINK_Auto;
                    break;
            }
        }
    }

    system("echo 0 >> /sys/ssdk/dev_id");
    free(command);
    free(dup);
    free(spd);
    return RETURN_OK;

ethsw_err:
    system("echo 0 >> /sys/ssdk/dev_id");
    free(command);
    free(dup);
    free(spd);
    return RETURN_ERR;
}

/* CcspHalEthSwSetPortCfg :  */
/*
 * @description Set the port configuration -- link speed, duplex mode
 *
 * @param PortId      -- Port ID as defined in CCSP_HAL_ETHSW_PORT
 * @param LinkRate    -- Set the link rate, as in CCSP_HAL_ETHSW_LINK_RATE
 * @param DuplexMode  -- Set the duplex mode, as in CCSP_HAL_ETHSW_DUPLEX_MODE
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwSetPortCfg(CCSP_HAL_ETHSW_PORT PortId, CCSP_HAL_ETHSW_LINK_RATE LinkRate, CCSP_HAL_ETHSW_DUPLEX_MODE DuplexMode)
{
    int size = 0, eth_if = 0;
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *path1 = (char*)malloc(ETHSW_PATHSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *oper = (char*)malloc(ETHSW_OPSIZE);
    char speed[ETHSW_SDSIZE] = {0};
    char duplex[ETHSW_SDSIZE] = {0};
    char exe[ETHSW_PATHSIZE] = {0};
    memset(out_value, 0, sizeof(out_value));

    CcspHalEthSwTrace(("set port %d LinkRate to %d, DuplexMode to %d", PortId, LinkRate, DuplexMode));
    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
        get_ifname_for_port(PortId, out_value, &size);
        snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
        eth_if = is_interface_exists(path);
        if (eth_if == 0)
        {
            goto ethsw_err;
        }
        break;
    default:
        CcspHalEthSwTrace(("Unsupported port id %d\n", PortId));
        goto ethsw_err;
    }
    snprintf(path1, ETHSW_PATHSIZE, "cat /sys/class/net/%s/operstate", out_value);
    execute(path1, oper, ETHSW_OPSIZE);
    if (!strstr(oper, "up"))
    {
        CcspHalEthSwTrace(("port %d admin status is not up", PortId));
        goto ethsw_err;
    }

    switch (LinkRate) {
    case CCSP_HAL_ETHSW_LINK_NULL:
        snprintf(speed, ETHSW_SDSIZE, "%s", "0");
        break;
    case CCSP_HAL_ETHSW_LINK_10Mbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "10");
        break;
    case CCSP_HAL_ETHSW_LINK_100Mbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "100");
        break;
    case CCSP_HAL_ETHSW_LINK_1Gbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "1000");
        break;
    case CCSP_HAL_ETHSW_LINK_2_5Gbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "2500");
        break;
    case CCSP_HAL_ETHSW_LINK_5Gbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "5000");
        break;
    case CCSP_HAL_ETHSW_LINK_10Gbps:
        snprintf(speed, ETHSW_SDSIZE, "%s", "10000");
        break;
    case CCSP_HAL_ETHSW_LINK_Auto:
        snprintf(speed, ETHSW_SDSIZE, "%s", "1000");
        break;
    }

    switch (DuplexMode) {
    case CCSP_HAL_ETHSW_DUPLEX_Auto:
        snprintf(duplex, ETHSW_SDSIZE, "%s", "full");
        break;
    case CCSP_HAL_ETHSW_DUPLEX_Half:
        snprintf(duplex, ETHSW_SDSIZE, "%s", "half");
        break;
    case CCSP_HAL_ETHSW_DUPLEX_Full:
        snprintf(duplex, ETHSW_SDSIZE, "%s", "full");
        break;
    }

    snprintf(exe, ETHSW_PATHSIZE, "ethtool -s %s duplex %s speed %s", out_value, duplex, speed);
    system(exe);
    free(oper);
    free(out_value);
    free(path);
    free(path1);
    return RETURN_OK;

ethsw_err:
    free(oper);
    free(out_value);
    free(path);
    free(path1);
    return RETURN_ERR;
}

/* CcspHalEthSwGetPortAdminStatus :  */
/*
 * @description Retrieve the current port admin status.
 *
 * @param PortId      -- Port ID as defined in CCSP_HAL_ETHSW_PORT
 * @param pAdminStatus -- Receives the current admin status
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 *
 */

INT CcspHalEthSwGetPortAdminStatus(CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETHSW_ADMIN_STATUS pAdminStatus)
{
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *ops = (char*)malloc(ETHSW_OPSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    FILE *fdConsole = NULL;
    int eth_if = 0, size = 0;
    memset(out_value, 0, sizeof(out_value));

    fdConsole = fopen("/rdklogs/logs/Consolelog.txt.0", "a+");
    if (fdConsole)
    {
        fprintf(fdConsole, "port id %d \n", PortId);
    }
    else
    {
        printf("Could not open log file \n");
    }

    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
        get_ifname_for_port(PortId, out_value, &size);
        snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
        eth_if = is_interface_exists(path);
        if (eth_if == 0)
        {
           goto ethsw_err;
        }
        break;
    default:
        if (fdConsole)
        {
            fprintf(fdConsole, "Unsupported port id %d \n", PortId);
        }
        goto ethsw_err;
    }

    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/operstate", out_value);
    execute(path, ops, ETHSW_OPSIZE);
    *pAdminStatus = strstr(ops, "up") ? CCSP_HAL_ETHSW_AdminUp : CCSP_HAL_ETHSW_AdminDown;

    if (fdConsole)
    {
       fclose(fdConsole);
    }
    free(path);
    free(ops);
    free(out_value);
    return RETURN_OK;

ethsw_err:
    if (fdConsole)
    {
        fclose(fdConsole);
    }
    free(path);
    free(ops);
    free(out_value);
    return RETURN_ERR;

}

/* CcspHalEthSwSetPortAdminStatus :  */
/*
 * @description Set the ethernet port admin status
 * @param AdminStatus -- set the admin status, as defined in CCSP_HAL_ETHSW_ADMIN_STATUS
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwSetPortAdminStatus(CCSP_HAL_ETHSW_PORT PortId, CCSP_HAL_ETHSW_ADMIN_STATUS AdminStatus)
{
    char *cmd1 = (char*)malloc(ETHSW_PATHSIZE);
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    int eth_if = 0, size = 0;
    memset(out_value, 0, sizeof(out_value));
    CcspHalEthSwTrace(("set port %d AdminStatus to %d", PortId, AdminStatus));

    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:

        get_ifname_for_port(PortId, out_value, &size);
        snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
        eth_if = is_interface_exists(path);
        if (eth_if == 0)
        {
            goto ethsw_err;
        }
        break;
    default:
        CcspHalEthSwTrace(("Unsupported port id %d", PortId));
        goto ethsw_err;
    }

    if (AdminStatus == 0)
    {
        snprintf(cmd1, ETHSW_PATHSIZE, "ifconfig %s up", out_value);
    }
    else
    {
        snprintf(cmd1, ETHSW_PATHSIZE, "ifconfig %s down", out_value);
    }
    system(cmd1);
    free(cmd1);
    free(path);
    free(out_value);
    return RETURN_OK;

ethsw_err:
    free(cmd1);
    free(path);
    free(out_value);
    return RETURN_ERR;

}

/* CcspHalEthSwSetAgingSpeed :  */
/*
 * @description Set the ethernet port configuration -- admin up/down, link speed, duplex mode
 *
 * @param PortId      -- Port ID as defined in CCSP_HAL_ETHSW_PORT
 * @param AgingSpeed  -- integer value of aging speed
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwSetAgingSpeed(CCSP_HAL_ETHSW_PORT PortId, INT AgingSpeed)
{
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    int outbufsz = sizeof(out_value);
    int eth_if = 0;
    memset(out_value, 0, sizeof(out_value));

    CcspHalEthSwTrace(("set port %d aging speed to %d", PortId, AgingSpeed));
    get_ifname_for_port(PortId, out_value, &outbufsz);
    snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);

    if (eth_if == 0)
    {
        goto ethsw_err;
    }
    CcspHalEthSwSetPortAdminStatus(PortId, CCSP_HAL_ETHSW_AdminUp);
    CcspHalEthSwSetPortCfg(PortId, CCSP_HAL_ETHSW_LINK_100Mbps, CCSP_HAL_ETHSW_DUPLEX_Full);
    free(path);
    free(out_value);
    return RETURN_OK;

ethsw_err:
    free(path);
    free(out_value);
    return RETURN_ERR;
}

/* CcspHalEthSwLocatePortByMacAddress :  */
/*
 * @description Retrieve the port number that the specificed MAC address is associated with (seen)
 *
 * @param pMacAddr    -- Specifies the MAC address -- 6 bytes
 * @param pPortId     -- Receives the found port number that the MAC address is seen on
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 * @execution Synchronous.
 * @sideeffect None.
 */

INT CcspHalEthSwLocatePortByMacAddress(unsigned char *pMacAddr, INT *pPortId)
{
    int eth_if = 0;
    FILE *fdConsole = NULL;
    char *path = (char*)malloc(ETHSW_BUF_SIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    *pPortId = 0;
    memset(out_value, 0, sizeof(out_value));
    if ((pMacAddr == NULL) || (pPortId == NULL))
    {
        goto ethsw_err;
    }

    fdConsole = fopen("/rdklogs/logs/Consolelog.txt.0", "a+");
    if (fdConsole)
    {
        fprintf(fdConsole, "%s -- search for MAC address %02u.%02u.%02u.%02u.%02u.%02u",
            __FUNCTION__,
            pMacAddr[0], pMacAddr[1], pMacAddr[2],
            pMacAddr[3], pMacAddr[4], pMacAddr[5]);
    }
    else
    {
        printf("Could not open log file \n");
    }
    snprintf(path, ETHSW_BUF_SIZE, "bridge fdb show brlan0 | grep -i %s | awk '{print $3}'", pMacAddr);
    execute(path, out_value, ETHSW_OUTSIZE );
    out_value[strcspn(out_value, "\n")] = '\0';
    snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);

    if (eth_if == 0)
    {
        goto ethsw_err;
    }

    if (!sscanf(out_value, "eth%d", pPortId))
    {
        if (!sscanf(out_value, "erouter%d", pPortId))
        {
            goto ethsw_err;
        }
    }

    if (fdConsole)
    {
        fclose(fdConsole);
    }
    free(path);
    free(out_value);
    return RETURN_OK;

ethsw_err:
    if (fdConsole)
    {
        fclose(fdConsole);
    }
    free(path);
    free(out_value);
    return RETURN_ERR;
}

static INT CcspHalEthSwLocatePortByMacAddress_InName(unsigned char *pMacAddr, INT *pPortId, char *InName)
{
    if (CcspHalEthSwLocatePortByMacAddress(pMacAddr, pPortId) == RETURN_OK)
    {
        if (*pPortId == 0)
        {
            snprintf(InName, ETHSW_OUTSIZE, "erouter%d", *pPortId);
        }
        else
        {
            snprintf(InName, ETHSW_OUTSIZE, "eth%d", *pPortId);
        }
        return RETURN_OK;
    }
    return RETURN_ERR;
}


/* For Getting Current Interface Name from corresponding hostapd configuration */
void GetInterfaceName(char *interface_name, char *conf_file)
{
    FILE *fp = NULL;
    char path[ETHSW_MAX_BUF_SIZE] = {0}, output_string[ETHSW_MAX_BUF_SIZE] = {0}, fname[ETHSW_MAX_BUF_SIZE] = {0};
    int count = 0;
    char *interface = NULL, *context = NULL;

    fp = fopen(conf_file, "r");
    if (fp == NULL)
    {
        printf("conf_file %s not exists \n", conf_file);
        return RETURN_ERR;
    }

    fclose(fp);
    snprintf(fname, ETHSW_MAX_BUF_SIZE, "%s%s%s", "cat ",conf_file," | grep -w interface");
    fp = popen(fname, "r");

    if (fp == NULL)
    {
        printf("Failed to run command in Function %s\n", __FUNCTION__);
        strlcpy(interface_name, "", sizeof(interface_name));
        return RETURN_ERR;
    }

    if (fgets(path, sizeof(path)-1, fp) != NULL)
    {
        interface = strtok_r(path, "=", &context);
        while (interface != NULL)
        {
		strlcpy(output_string, interface, sizeof(output_string));
		interface = strtok_r(NULL, "=", &context);
        }
    }

    for(count = 0; output_string[count]!='\n'; count++)
    {
        interface_name[count] = output_string[count];
    }
    interface_name[count]='\0';
    pclose(fp);
}

/* CcspHalExtSw_getAssociatedDevice :  */
/*
 * @description Collected the active wired clients information
 *
 * @param output_array_size    -- Size of the active wired connected clients
 * @param output_struct     -- Structure of  wired clients informations
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 */

INT CcspHalExtSw_getAssociatedDevice(ULONG *output_array_size, eth_device_t **output_struct)
{
    CHAR buf[ETHSW_MAX_BUF_SIZE] = {0}, str[ETHSW_MAX_BUF_SIZE] = {0}, interface_name[ETHSW_PATHSIZE] = {0}, macAddr[ETHSW_PATHSIZE] = {0};
    FILE *fp = NULL, *fp1 = NULL, *fdConsole = NULL;
    INT count = 0, str_count = 0, id = 1;
    ULONG maccount = 0, eth_count = 0;
    char path[ETHSW_BUF_SIZE] = {0};
    char out_value[ETHSW_OUTSIZE] = {0};
    char InName[ETHSW_OUTSIZE] = {0};
    INT arr[MACADDRESS_SIZE] = {0};
    UCHAR mac[MACADDRESS_SIZE] = {0};
    CHAR ipAddr[ETHSW_PATHSIZE], stub[ETHSW_PATHSIZE], phyAddr[ETHSW_BUF_SIZE], ifName[32], status[32];
    char path1[ETHSW_BUF_SIZE] = {0}, path2[ETHSW_BUF_SIZE] = {0}, path3[ETHSW_BUF_SIZE] = {0}, var[32] = {0};
    char vlanid[10] = {0}, rx[20] = {0}, tx[20] = {0};
    int ret;
    eth_device_t *temp = NULL;

    fdConsole = fopen("/rdklogs/logs/Consolelog.txt.0", "a+");
    if (fdConsole == NULL)
    {
        printf("Could not open log file \n");
    }

    if (output_struct == NULL)
    {
        if (fdConsole)
        {
            fprintf(fdConsole, "Not enough memory\n");
            fclose(fdConsole);
        }
        return RETURN_ERR;
    }

    if (access("/tmp/ethernetmac.txt", F_OK) != -1)
    {
        remove("/tmp/ethernetmac.txt");
    }

    system("cat /nvram/dnsmasq.leases | cut -d ' ' -f2 > /tmp/connected_mac.txt"); /* storing all associated device information in tmp folder */
    /* storing the private wifi associated device iformation in tmp folder */
    GetInterfaceName(interface_name, "/nvram/hostapd0.conf");
    snprintf(buf, ETHSW_MAX_BUF_SIZE, "wlanconfig %s list sta | grep -i ieee | grep -v phymode | cut -d \" \" -f1 > /tmp/Associated_Devices.txt", interface_name);
    system(buf);
    GetInterfaceName(interface_name, "/nvram/hostapd1.conf");
    snprintf(buf, ETHSW_MAX_BUF_SIZE, "wlanconfig %s list sta | grep -i ieee | grep -v phymode | cut -d \" \" -f1 >> /tmp/Associated_Devices.txt", interface_name);
    system(buf);

    /* Separating the ethernet associated device information from connected_mac test file */
    system("grep -v -f /tmp/Associated_Devices.txt /tmp/connected_mac.txt > /tmp/ethernet_connected_clients.txt");
    fp = popen("cat /tmp/ethernet_connected_clients.txt | wc -l", "r"); /* For getting the ethernet connected mac count */

    if (fp == NULL)
    {
        if (fdConsole)
        {
            fprintf(fdConsole, "could not read /tmp/ethernet_connected_clients.txt\n");
            fclose(fdConsole);
        }

        return RETURN_ERR;
    }
    else
    {
        fgets(buf, ETHSW_MAX_BUF_SIZE, fp);
        maccount = atol(buf);
        if (fdConsole)
        {
            fprintf(fdConsole, "ethernet umac is %d \n", maccount);
        }
    }

    pclose(fp);

    temp = (eth_device_t*)calloc(1, sizeof(eth_device_t) * maccount);
    if (temp == NULL)
    {
        if (fdConsole)
        {
            fprintf(fdConsole, "Not enough memory \n");
            fclose(fdConsole);
        }
        return RETURN_ERR;
    }

    fp = fopen("/tmp/ethernet_connected_clients.txt", "r"); /* Reading the ethernet associated device information */
    if (fp == NULL)
    {
        *output_struct = NULL;
        *output_array_size = 0;
        if (fdConsole)
        {
            fprintf(fdConsole, "Could not read /tmp/ethernet_connected_clients.txt \n");
            fclose(fdConsole);
        }
        if(temp!=NULL)
        {
           free(temp);
           temp = NULL;
        }
        return RETURN_ERR;
    }
    else
    {
        for(count = 0; count < maccount; count++)
        {
            fgets(str, ETHSW_MAX_BUF_SIZE, fp);
            for(str_count = 0; str[str_count]!='\n'; str_count++)
            {
                macAddr[str_count] = str[str_count];
            }
            macAddr[str_count] = '\0';
            system("ip nei show | grep brlan0 > /tmp/arp_cache");
            fp1 = fopen("/tmp/arp_cache", "r");
            if (fp1 == NULL)
            {
                if (fdConsole)
                {
                    fprintf(fdConsole, "Could not read /tmp/arp_cache \n");
                    fclose(fdConsole);
                }
                if(temp!=NULL)
                {
                    free(temp);
                    temp = NULL;
                }
                if(fp)
                {
                    fclose(fp);
                }

                return RETURN_ERR;
            }

            while(fgets(buf, sizeof(buf), fp1) != NULL)
            {
                if (strstr(buf, "FAILED") != 0)
                {
                    continue;
                }

                /*
                    Sample:
                        10.0.0.208 dev brlan0 lladdr d4:be:d9:99:7f:47 STALE
                        10.0.0.107 dev brlan0 lladdr 64:a2:f9:d2:f5:67 REACHABLE
                */
                ret = sscanf(buf, LM_ARP_ENTRY_FORMAT, ipAddr, stub, ifName, stub, phyAddr, status);
                if (ret != 6)
                {
                    continue;
                }

                if (strcmp(phyAddr, macAddr) == 0)
                {
                    memset(buf, 0, sizeof(buf));
                    if (strcmp(status, "REACHABLE") == 0)
                    {
                        snprintf(buf, ETHSW_MAX_BUF_SIZE, "echo %s >> /tmp/ethernetmac.txt", macAddr);
                        system(buf);
                        eth_count++;
                        break;
                    }
                    else if ((strcmp(status,"STALE") == 0) || (strcmp(status,"DELAY")))
                    {
                        snprintf(buf, ETHSW_MAX_BUF_SIZE, "ping -q -c 1 -W 1  \"%s\"  > /dev/null 2>&1", ipAddr);
                        if (fdConsole)
                        {
                            fprintf(fdConsole, "buf is %s and MACADRRESS %s \n", buf, macAddr);
                        }

                        if (WEXITSTATUS(system(buf)) == 0)
                        {
                            if (fdConsole)
                            {
                                fprintf(fdConsole, "Inside STALE SUCCESS \n");
                            }
                            memset(buf, 0, sizeof(buf));
                            snprintf(buf, ETHSW_MAX_BUF_SIZE, "echo %s >> /tmp/ethernetmac.txt", macAddr);
                            system(buf);
                            eth_count++;
                            break;
                        }
                    }
                    else
                    {
                        if (fdConsole)
                        {
                            fprintf(fdConsole, "Running in different state \n");
                        }
                        break;
                    }
                }
                else
                {
                    if (fdConsole)
                    {
                        fprintf(fdConsole, "MAcAddress is not valid \n");
                    }
                }
            }
            fclose(fp1);
        }
    }

    fclose(fp);
    fp = fopen("/tmp/ethernetmac.txt", "r");

    if (fp == NULL)
    {
        *output_struct = NULL;
        *output_array_size = 0;

        if (fdConsole)
        {
            fprintf(fdConsole, "Could not read /tmp/ethernetmac.txt \n");
            fclose(fdConsole);
        }
        if(temp!=NULL)
        {
           free(temp);
           temp = NULL;
        }
        return RETURN_OK;
    }
    else
    {
        memset(buf, 0, sizeof(buf));
        for(count = 0; count < eth_count; count++)
        {
            fgets(buf, sizeof(buf), fp);
            if (MACADDRESS_SIZE == sscanf(buf, "%02x:%02x:%02x:%02x:%02x:%02x", &arr[0], &arr[1], &arr[2], &arr[3], &arr[4], &arr[5]))
            {
                for(int ethclientindex = 0; ethclientindex < 6; ++ethclientindex)
                {
                    mac[ethclientindex] = (unsigned char) arr[ethclientindex];
                }
                memcpy(temp[count].eth_devMacAddress, mac, (sizeof(unsigned char)) * 6);

                if (fdConsole)
                {
                    fprintf(fdConsole, "MAC %d = %X:%X:%X:%X:%X:%X \n", count, temp[count].eth_devMacAddress[0],temp[count].eth_devMacAddress[1], temp[count].eth_devMacAddress[2], temp[count].eth_devMacAddress[3], temp[count].eth_devMacAddress[4], temp[count].eth_devMacAddress[5]);
                }
            }

            if (CcspHalEthSwLocatePortByMacAddress_InName(macAddr, &id, InName) != -1)
            {
                snprintf(path3, sizeof(path3), "ifconfig -a | grep -w %s|awk 'END {print $1}'| cut -d '.' -f2", InName);
                execute(path3, vlanid, 10);

                snprintf(path1, sizeof(path1), "cat /sys/class/net/%s/statistics/tx_bytes", InName);
                snprintf(path2, sizeof(path2), "cat /sys/class/net/%s/statistics/rx_bytes", InName);
                execute(path1, tx, 20);
                execute(path2, rx, 20);
            }
            temp[count].eth_port = id;
            temp[count].eth_vlanid = atoi(vlanid) > 0 ? atoi(vlanid) : 1 ;
            temp[count].eth_devTxRate = strlen(tx) > 0 ? atoi(tx) : 0;
            temp[count].eth_devRxRate = strlen(rx) > 0 ? atoi(rx) : 0;
            temp[count].eth_Active = 1;
        }
    }

    fclose(fp);
    *output_struct = temp;
    *output_array_size = eth_count;
    if (fdConsole)
    {
        fprintf(fdConsole, "Connected Active ethernet clients count is %ld \n", *output_array_size);
        fclose(fdConsole);
    }
    return RETURN_OK;
}

/* CcspHalExtSw_getEthWanEnable  */
/*
 * @description Return the Ethwan Enbale status
 * @param enable    -- Having status of WANMode ( Ethernet,DOCSIS)
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 */

INT CcspHalExtSw_getEthWanEnable(BOOLEAN *pFlag)
{
    FILE *fp = NULL;
    char *context = NULL;
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *ops = (char*)malloc(ETHSW_OPSIZE);
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    int eth_if = 0;
    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);
    snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);
    if (eth_if == 0)
    {
        goto ethsw_err;
    }
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/operstate", out_value);
    execute(path, ops, ETHSW_OPSIZE);
    *pFlag = strstr(ops, "up") ? 1 : 0;
    free(out_value);
    free(ops);
    free(path);
    return RETURN_OK;

ethsw_err:
    free(out_value);
    free(ops);
    free(path);
    return RETURN_ERR;
}

/* CcspHalExtSw_getEthWanPort:  */
/*
 * @description Return the ethwan port
 * @param port    -- having ethwan port
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 */

INT CcspHalExtSw_getEthWanPort(UINT *pPort)
{
    FILE *fp = NULL;
    char *context = NULL;
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char port[ETHSW_OUTSIZE] = {0};
    int eth_if = 0;
    memset(out_value, 0, sizeof(out_value));

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
       goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);
    snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);

    if (eth_if == 0)
    {
       goto ethsw_err;
    }
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/dev_port", out_value);
    execute(path, port, ETHSW_OUTSIZE) ;
    *pPort = (unsigned int)atoi(port);
    free(path);
    free(out_value);
    return RETURN_OK;

ethsw_err:
    free(path);
    free(out_value);
    return RETURN_ERR;
}

void CcspHalExtSw_ethAssociatedDevice_callback_register(CcspHalExtSw_ethAssociatedDevice_callback callback_proc)
{
    FILE *fp = NULL;
    eth_device_t *pstRecvEthDevice = NULL;
    ULONG ulTotalEthDeviceCount = 0;

    if (CcspHalExtSw_getAssociatedDevice(&ulTotalEthDeviceCount, &pstRecvEthDevice) == -1)
    {
       CcspHalEthSwTrace(("%s %d - Fail to get AssociatedDevice details\n", __FUNCTION__, __LINE__));
       return;
    }
    (*callback_proc)(pstRecvEthDevice);
}

/* CcspHalExtSw_setEthWanEnable :  */
/*
 * @description setting the ethwan enable status
 * @enable    -- Switch from ethernet mode to docsis mode or vice-versa
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 */

INT CcspHalExtSw_setEthWanEnable(BOOLEAN Flag)
{
    FILE *fp = NULL;
    char *context = NULL;
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *path = (char *)malloc(ETHSW_PATHSIZE);
    int eth_if = 0;
    memset(out_value, 0, sizeof(out_value));

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
       goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);

    if (Flag)
    {
        snprintf(path, ETHSW_PATHSIZE, "ifconfig %s up;ifconfig %s up", ETH_WAN_IFNAME,ETH_WAN_INTERFACE);
	ethwan_enabled = 1;
    }
    else
    {
        snprintf(path, ETHSW_PATHSIZE, "ifconfig %s down", out_value);
	ethwan_enabled = 0;
    }

    system(path);
    free(out_value);
    free(path);
    return RETURN_OK;

ethsw_err:
    free(out_value);
    free(path);
    return RETURN_ERR;
}

/* CcspHalExtSw_setEthWanPort :  */
/*
 * @param port    -- Setting the ethwan port
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful.
 * @retval RETURN_ERR if any error is detected
 *
 */

INT CcspHalExtSw_setEthWanPort(UINT Port)
{
    FILE *fp = NULL;
    char *context = NULL;
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char port[ETHSW_OUTSIZE] = {0};
    int eth_if = 0;
    memset(out_value, 0, sizeof(out_value));

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
         goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);

    snprintf(path, ETHSW_PATHSIZE, "ifconfig eth%d down",Port);
    system(path);

    snprintf(path, ETHSW_PATHSIZE, "ip link set eth%d name %s",Port,ETH_WAN_INTERFACE);
    system(path);

    free(out_value);
    free(path);
    return RETURN_OK;

ethsw_err:
    free(out_value);
    free(path);
    return RETURN_ERR;
}

INT GWP_GetEthWanLinkStatus()
{
    FILE *fp = NULL;
    char *context = NULL;
    char *path = (char*)malloc(ETHSW_PATHSIZE);
    char *out_value = (char *)malloc(ETHSW_OUTSIZE);
    char *ops = (char*)malloc(ETHSW_OPSIZE);
    int eth_if = 0;
    memset(out_value, 0, sizeof(out_value));

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
        goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);
    snprintf(path, ETHSW_PATHSIZE, "/sys/class/net/%s", out_value);
    eth_if = is_interface_exists(path);
    if (eth_if == 0)
    {
        goto ethsw_err;
    }
    snprintf(path, ETHSW_PATHSIZE, "cat /sys/class/net/%s/operstate", out_value);
    execute(path, ops, ETHSW_OPSIZE);
    if (strstr(ops, "up"))
    {
        free(out_value);
        free(ops);
        free(path);
        return ETH_WAN_LINK_UP;
    }
    free(out_value);
    free(ops);
    free(path);
    return ETH_WAN_LINK_DOWN;

ethsw_err:
    free(out_value);
    free(ops);
    free(path);
    return RETURN_ERR;
}
