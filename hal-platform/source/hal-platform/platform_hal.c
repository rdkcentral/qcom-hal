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
#include <stdbool.h>
#include "platform_hal.h"


#include <time.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <netlink/netlink.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/family.h>
#include <netlink/genl/genl.h>
#include <nss_dscpstats_nl_public.h>

#define MAX_BUFFER_SIZE     1024
#define TMP_BUFFER_SIZE     128
#define ONE_KILOBYTE        1024
#define FACTORY_RESET_COUNT_FILE "/nvram/.factory_reset_count"
#define RETURN_FAILURE 1
#define LED_2G_BRIGHTNESS "/sys/devices/platform/soc/soc:leds/leds/led0_2g/brightness"

#define MAC_STR_SIZE 18
#define WAN_PORT_INTERFACE_SIZE 28

#define PLATFORM_HAL_DBG_FILE "/tmp/platform_hal.dbg"
#define PLATFORM_HAL_LOG_FILE0 "/rdklogs/logs/platform_vendor.log.0"
#define PLATFORM_HAL_LOG_FILE1 "/rdklogs/logs/platform_vendor.log.1"
#define PLATFORM_HAL_LOG_FILE_SIZE (2*1024*1024)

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

typedef enum
{
    PLATFORM_HAL_VERBOSE = 0,
    PLATFORM_HAL_DBG = 1,
    PLATFORM_HAL_INFO = 2,
    PLATFORM_HAL_ERR = 3,
}PLATFORM_HAL_LOG_LEVEL;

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

static int get_formatted_time(char *time)
{
    struct tm *tm_info;
    struct timeval tv_now;
    char tmp[128];

    gettimeofday(&tv_now, NULL);
    tm_info = localtime(&tv_now.tv_sec);
    strftime(tmp, 128, "%y%m%d-%T", tm_info);
    snprintf(time, 128, "%s.%06d", tmp, (int)tv_now.tv_usec);
    return 0;
}

static void platform_hal_logger(char *buffer)
{
    char time[128] = {0};
    FILE *fp_log = NULL;
    struct stat st;
    int ret = 0;

    stat(PLATFORM_HAL_LOG_FILE0, &st);
    if(st.st_size >= PLATFORM_HAL_LOG_FILE_SIZE)
    {
        rename(PLATFORM_HAL_LOG_FILE0, PLATFORM_HAL_LOG_FILE1);
        fp_log = fopen(PLATFORM_HAL_LOG_FILE0, "w");
    }
    else
    {
        fp_log = fopen(PLATFORM_HAL_LOG_FILE0, "a+");
    }
    if (fp_log == NULL)
    {
        return;
    }

    ret = get_formatted_time(time);
    if(ret != 0)
    {
        fprintf(fp_log, "Couldnot fetch the time.");
    }
    fprintf(fp_log, "%s: [platform_hal] ", time);
    fprintf(fp_log, "%s\n", buffer);
    fclose(fp_log);
}

static void platform_hal_dbg_print(int level, char *format, ...)
{
    char buffer[4096] = {0};
    va_list list;
    FILE *fp_dbg = NULL;
    int stored_level;

    va_start(list, format);
    vsnprintf(buffer, sizeof(buffer), format, list);
    va_end(list);

    fp_dbg = fopen(PLATFORM_HAL_DBG_FILE, "r");
    if(fp_dbg == NULL)
    {
        if(level >= PLATFORM_HAL_INFO)
        {
            platform_hal_logger(buffer);
        }
    }
    else
    {
        fscanf(fp_dbg, "%d", &stored_level);
        fclose(fp_dbg);
        if(level >= stored_level)
        {
            platform_hal_logger(buffer);
        }
    }
}

int wan_traffic_sock_cb(struct nl_msg *msg, void *arg)
{
    struct genlmsghdr *genl_hdr = nlmsg_data((nlmsg_hdr(msg)));
    struct nss_dscpstats_nl_rule *rule = genlmsg_data(genl_hdr);

    if(!rule)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to retrieve rule from netlink message.", __func__, __LINE__);
        return NL_SKIP;
    }

    platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d cmd_type:%d ret:%d", __func__, __LINE__, rule->cmd_type, rule->ret);
    return NL_OK;
}

int reset_traffic_count(){

    struct nl_sock *nl_sk;
    struct nl_cb *nl_cb;
    struct nl_msg *msg = NULL;
    struct nss_dscpstats_nl_rule rule = {0};
    pid_t pid = getpid();
    void *user_hdr;
    int family_id;
    int error;

    nl_cb = nl_cb_alloc(NL_CB_CUSTOM);
    nl_cb_set(nl_cb, NL_CB_VALID, NL_CB_CUSTOM, wan_traffic_sock_cb, NULL);

    nl_sk = nl_socket_alloc_cb(nl_cb);
    if (!nl_sk) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink socket.", __func__, __LINE__);
        goto free_cb;
    }

    if (genl_connect(nl_sk)) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to connect to generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    family_id = genl_ctrl_resolve(nl_sk, NSS_DSCPSTATS_FAMILY);
    if (family_id < 0 ) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to resolve generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    msg = nlmsg_alloc();
    if (!msg) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink message.", __func__, __LINE__);
        goto free_sk;
    }

    user_hdr = genlmsg_put(msg, pid, NL_AUTO_SEQ, family_id, sizeof(struct nss_dscpstats_nl_rule), 0, NSS_DSCPSTATS_RESET_MSG, NSS_DSCPSTATS_VER);
    if (!user_hdr) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to put header into netlink message.", __func__, __LINE__);
        goto free_msg;
    }

    rule.cmd_type = NSS_DSCPSTATS_RESET_MSG;

    memcpy(user_hdr, &rule, sizeof(struct nss_dscpstats_nl_rule));

    error = nl_send_sync(nl_sk, msg);
    if (error < 0) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to send netlink message with error:%d.", __func__, __LINE__,error);
    }

    nl_cb_put(nl_cb);
    nl_socket_free(nl_sk);
    return RETURN_OK;

free_msg:
    nlmsg_free(msg);
free_sk:
    nl_socket_free(nl_sk);
free_cb:
    nl_cb_put(nl_cb);
    return RETURN_ERR;
}

uint64_t dscp_string_to_bit_mask(struct nss_dscpstats_nl_rule *rule, char *dscp_str)
{
    char *tok = NULL;
    char *pdscp = dscp_str;

    if(dscp_str == NULL)
    {
        rule->conf_msg.dscp_mask = 0xFFFFFFFFFFFFFFFF;
        platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Setting all DSCP values", __func__, __LINE__);
    }
    else
    {
        tok = strtok_r(dscp_str, ",", &pdscp);
        while(tok != NULL)
        {
            if(atoi(tok) == -1)
            {
                rule->conf_msg.dscp_mask = 0xFFFFFFFFFFFFFFFF;
                platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Setting all DSCP values", __func__, __LINE__);
                break;
            }
            else if(atoi(tok) >= 0 && atoi(tok) <= 63)
            {
                rule->conf_msg.dscp_mask |= ((uint64_t)1 << atoi(tok));
                platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Set DSCP value : %s", __func__, __LINE__, tok);
            }
            else
            {
                platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Invalid DSCP value : %s. Skipping it.", __func__, __LINE__, tok);
            }
            tok = strtok_r(NULL, ",", &pdscp);
        }
    }

    return 0;
}

int enable_traffic_count(char *iface, char *dscp_str)
{
    struct nss_dscpstats_nl_rule rule = {0};
    struct nl_sock *nl_sk;
    struct nl_cb *nl_cb;
    struct nl_msg *msg = NULL;
    pid_t pid = getpid();
    void *user_hdr;
    int family_id;
    int error;
    int ret;

    nl_cb = nl_cb_alloc(NL_CB_CUSTOM);
    nl_cb_set(nl_cb, NL_CB_VALID, NL_CB_CUSTOM, wan_traffic_sock_cb, NULL);

    nl_sk = nl_socket_alloc_cb(nl_cb);
    if (!nl_sk)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink socket.", __func__, __LINE__);
        goto free_cb;
    }

    if(genl_connect(nl_sk))
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to connect to generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    family_id = genl_ctrl_resolve(nl_sk, NSS_DSCPSTATS_FAMILY);
    if(family_id < 0)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to resolve generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    msg = nlmsg_alloc();
    if(!msg)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink message.", __func__, __LINE__);
        goto free_sk;
    }

    user_hdr = genlmsg_put(msg, pid, NL_AUTO_SEQ, family_id, sizeof(struct nss_dscpstats_nl_rule), 0, NSS_DSCPSTATS_ENABLE_MSG, NSS_DSCPSTATS_VER);
    if(!user_hdr)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to put header into netlink message.", __func__, __LINE__);
        goto free_msg;
    }

    strlcpy(rule.conf_msg.name, iface, sizeof(rule.conf_msg.name));

    ret = dscp_string_to_bit_mask(&rule, dscp_str);
    if (ret != 0)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to set dscp bit mask.", __func__, __LINE__);
    }

    rule.cmd_type = NSS_DSCPSTATS_ENABLE_MSG;
    rule.cmd_len = sizeof(struct nss_dscpstats_nl_rule);

    memcpy(user_hdr, &rule, sizeof(struct nss_dscpstats_nl_rule));

    error = nl_send_sync(nl_sk, msg);
    if(error < 0)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to send netlink message with error:%d.", __func__, __LINE__, error);
    }

    nl_cb_put(nl_cb);
    nl_socket_free(nl_sk);
    return RETURN_OK;

free_msg:
    nlmsg_free(msg);
free_sk:
    nl_socket_free(nl_sk);
free_cb:
    nl_cb_put(nl_cb);
    return RETURN_ERR;
}

int disable_traffic_count(char *iface, char *dscp_str)
{
    struct nl_sock *nl_sk;
    struct nl_cb *nl_cb;
    struct nl_msg *msg = NULL;
    struct nss_dscpstats_nl_rule rule = {0};
    pid_t pid = getpid();
    void *user_hdr;
    int family_id;
    int error;
    int ret;

    nl_cb = nl_cb_alloc(NL_CB_CUSTOM);
    nl_cb_set(nl_cb, NL_CB_VALID, NL_CB_CUSTOM, wan_traffic_sock_cb, NULL);

    nl_sk = nl_socket_alloc_cb(nl_cb);
    if (!nl_sk) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink socket.", __func__, __LINE__);
        goto free_cb;
    }

    if (genl_connect(nl_sk)) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to connect to generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    family_id = genl_ctrl_resolve(nl_sk, NSS_DSCPSTATS_FAMILY);
    if (family_id < 0 ) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to resolve generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    msg = nlmsg_alloc();
    if (!msg) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink message.", __func__, __LINE__);
        goto free_sk;
    }

    user_hdr = genlmsg_put(msg, pid, NL_AUTO_SEQ, family_id, sizeof(struct nss_dscpstats_nl_rule), 0, NSS_DSCPSTATS_DISABLE_MSG, NSS_DSCPSTATS_VER);
    if (!user_hdr) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to put header into netlink message.", __func__, __LINE__);
        goto free_msg;
    }

    ret = dscp_string_to_bit_mask(&rule, dscp_str);
    if (ret != 0)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to set dscp bit mask.", __func__, __LINE__);
    }

    rule.cmd_type = NSS_DSCPSTATS_DISABLE_MSG;
    rule.cmd_len = sizeof(struct nss_dscpstats_nl_rule);

    memcpy(user_hdr, &rule, sizeof(struct nss_dscpstats_nl_rule));

    error = nl_send_sync(nl_sk, msg);
    if (error < 0) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to send netlink message with error:%d.", __func__, __LINE__, error);
    }

    nl_cb_put(nl_cb);
    nl_socket_free(nl_sk);
    return RETURN_OK;

free_msg:
    nlmsg_free(msg);
free_sk:
    nl_socket_free(nl_sk);
free_cb:
    nl_cb_put(nl_cb);
    return RETURN_ERR;
}

void update_wan_traffic_count(char *mac, UINT dscp, ULONG txBytes, ULONG rxBytes, pDSCP_list_t pDSCP_List)
{
    int j = 0;
    bool mac_present = false;

    if(pDSCP_List->DSCP_Element[dscp].numClients == 0)
    {
        pDSCP_List->numElements += 1;
        pDSCP_List->DSCP_Element[dscp].dscp_value = dscp;
        platform_hal_dbg_print(PLATFORM_HAL_DBG, "%s:%d Adding new dscp stats for mac: %s dscp: %d",
                __func__, __LINE__, mac, dscp);
    }

    for(j=0; j < pDSCP_List->DSCP_Element[dscp].numClients; j++)
    {
        if(strncmp(pDSCP_List->DSCP_Element[dscp].Client[j].mac, mac, MAC_STR_SIZE-1) == 0)
        {
            mac_present = true;
            pDSCP_List->DSCP_Element[dscp].Client[j].rxBytes += rxBytes;
            pDSCP_List->DSCP_Element[dscp].Client[j].txBytes += txBytes;
            platform_hal_dbg_print(PLATFORM_HAL_DBG, "%s:%d Updated stats for %s tx: %lu rx: %lu dscp: %d",
                     __func__, __LINE__, mac, txBytes, rxBytes, dscp);
            break;
        }
    }

    if(!mac_present)
    {
        if(j > sizeof(pDSCP_List->DSCP_Element[dscp].Client) / sizeof(pDSCP_List->DSCP_Element[dscp].Client[0]))
        {
            platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Maximum number of clients reached", __func__, __LINE__);
            return ;
        }

        pDSCP_List->DSCP_Element[dscp].numClients += 1;
        strlcpy(pDSCP_List->DSCP_Element[dscp].Client[j].mac, mac, sizeof(pDSCP_List->DSCP_Element[dscp].Client[j].mac));
        pDSCP_List->DSCP_Element[dscp].Client[j].rxBytes += rxBytes;
        pDSCP_List->DSCP_Element[dscp].Client[j].txBytes += txBytes;
        platform_hal_dbg_print(PLATFORM_HAL_DBG, "%s:%d Added new traffic stats for %s tx: %lu rx: %lu dscp: %d",
                __func__, __LINE__, mac, txBytes, rxBytes, dscp);
    }
}

int wan_read_traffic_sock_cb(struct nl_msg *msg, void *arg)
{
    int i;
    pDSCP_list_t pDSCP_List = (pDSCP_list_t) arg;
    struct genlmsghdr *genl_hdr = nlmsg_data((nlmsg_hdr(msg)));
    struct nss_dscpstats_nl_read_msg *read_stats = genlmsg_data(genl_hdr);
    char mac[MAC_STR_SIZE] = {0};

    if (!read_stats) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d failed to get NSS NL ACL header", __func__, __LINE__);
        return NL_SKIP;
    }

    for (i = 0; i < read_stats->num_clients; i++) {

        platform_hal_dbg_print(PLATFORM_HAL_DBG,"MAC %02x:%02x:%02x:%02x:%02x:%02x dscp %d rx %lu tx %lu %s:%d\n", read_stats->clients[i].mac[0], read_stats->clients[i].mac[1], read_stats->clients[i].mac[2], read_stats->clients[i].mac[3],  read_stats->clients[i].mac[4],  read_stats->clients[i].mac[5], read_stats->clients[i].dscp, read_stats->clients[i].txBytes, read_stats->clients[i].rxBytes, __func__, __LINE__);

        snprintf(mac, sizeof(mac),"%02x:%02x:%02x:%02x:%02x:%02x",
                read_stats->clients[i].mac[0], read_stats->clients[i].mac[1],
                read_stats->clients[i].mac[2], read_stats->clients[i].mac[3],
                read_stats->clients[i].mac[4], read_stats->clients[i].mac[5]);

        update_wan_traffic_count(mac, read_stats->clients[i].dscp, read_stats->clients[i].txBytes,read_stats->clients[i].rxBytes, pDSCP_List);
    }

    if (read_stats->more) {
        platform_hal_dbg_print(PLATFORM_HAL_DBG, "%s:%d more bit set client %d\n",__func__, __LINE__, read_stats->num_clients);
        return NL_OK;
    }

    platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d more bit not set client %d\n",__func__, __LINE__, read_stats->num_clients);
    return NL_OK;
}


int wan_read_traffic_sock_cb_done(struct nl_msg *msg, void *arg) {
    int *ret = (int *)arg;
    *ret = 1;

    platform_hal_dbg_print(PLATFORM_HAL_INFO, "Executing wan_read_traffic_sock_cb_done\n");
    return NL_SKIP;
}

int read_traffic_count(pDSCP_list_t pDSCP_List)
{
    int family_id;
    struct nl_sock *nl_sk;
    struct nl_cb *nl_cb;
    pid_t pid = getpid();
    struct nl_msg *msg = NULL;
    void *user_hdr;
    struct nss_dscpstats_nl_rule rule = {0};
    int error;
    int ret = 0;

    nl_cb = nl_cb_alloc(NL_CB_CUSTOM);
    nl_cb_set(nl_cb, NL_CB_VALID, NL_CB_CUSTOM, wan_read_traffic_sock_cb, pDSCP_List);
    nl_cb_set(nl_cb, NL_CB_FINISH, NL_CB_CUSTOM, wan_read_traffic_sock_cb_done, &ret);

    nl_sk = nl_socket_alloc();
    if (!nl_sk) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink socket.", __func__, __LINE__);
        goto free_cb;
    }

    if (genl_connect(nl_sk)) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to connect to generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    family_id = genl_ctrl_resolve(nl_sk, NSS_DSCPSTATS_FAMILY);
    if (family_id < 0 ) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to resolve generic netlink.", __func__, __LINE__);
        goto free_sk;
    }

    msg = nlmsg_alloc();
    if (!msg) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to allocate netlink message.", __func__, __LINE__);
        goto free_sk;
    }

    user_hdr = genlmsg_put(msg, pid, NL_AUTO_SEQ, family_id, sizeof(struct nss_dscpstats_nl_rule), NLM_F_DUMP, NSS_DSCPSTATS_READ_MSG, NSS_DSCPSTATS_VER);
    if (!user_hdr) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to put header into netlink message.", __func__, __LINE__);
        goto free_msg;
    }

    rule.cmd_type = NSS_DSCPSTATS_READ_MSG;

    memcpy(user_hdr, &rule, sizeof(struct nss_dscpstats_nl_rule));

    error = nl_send_auto(nl_sk, msg);
    if (error < 0) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to send netlink message with error:%d.", __func__, __LINE__, error);
        goto done;
    }

    platform_hal_dbg_print(PLATFORM_HAL_ERR, "read sent \n");

    do {
        error = nl_recvmsgs(nl_sk, nl_cb);
    } while ((!ret) && (!error));

    if (error < 0) {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Error:%d  received.", __func__,  __LINE__, error);
    }

    platform_hal_dbg_print(PLATFORM_HAL_ERR, "Read msg sent ret %d error %d\n", ret, error);

done:
    nl_cb_put(nl_cb);
    nl_socket_free(nl_sk);
    return RETURN_OK;

free_msg:
    nlmsg_free(msg);
free_sk:
    nl_socket_free(nl_sk);
free_cb:
    nl_cb_put(nl_cb);

    platform_hal_dbg_print(PLATFORM_HAL_ERR, "Send read msg error\n");
    return RETURN_ERR;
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

INT platform_hal_GetInterfaceStats(const char *ifname, PINTF_STATS pIntfStats)
{
    char cmd[256], line[512];
    int rx_found = 0, tx_found = 0;

    if (ifname == NULL || pIntfStats == NULL) {
        printf("Failed %s:%d\n",__func__,__LINE__);
        return RETURN_ERR;
    }

    snprintf(cmd, sizeof(cmd), "ip -s link show %s", ifname);
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        perror("popen failed");
        return RETURN_ERR;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "RX:") && !rx_found) {
            // Skip header line
            fgets(line, sizeof(line), fp);
            sscanf(line, "%lu %lu", &pIntfStats->rx_bytes, &pIntfStats->rx_packet);
            rx_found = 1;
        } else if (strstr(line, "TX:") && !tx_found) {
            // Skip header line
            fgets(line, sizeof(line), fp);
            sscanf(line, "%lu %lu", &pIntfStats->tx_bytes, &pIntfStats->tx_packet);
            tx_found = 1;
        }
    }

    pclose(fp);

    return RETURN_OK;
}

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
    char *interface_names[]={"erouter0", "wwan0", NULL};//list of available wan interfaces
    char interface_name[128]="";
    unsigned int i;

    execute_cmd("ip r | grep default | head -n1 | cut -d ' ' -f5", interface_name);
    for (i=0; interface_names[i]!=NULL; i++) {
        if (!strcmp(interface_names[i],interface_name)) {
            return interface_names[i];
        }
    }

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
    int ret = 0;
    platform_hal_dbg_print(PLATFORM_HAL_DBG,"Inside %s:%d",__func__, __LINE__);

    if(interfaceType != EWAN)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Interface : %s is  not supported", __func__, __LINE__, interfaceType);
        return RETURN_ERR;
    }

    platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Reseting Count", __func__, __LINE__);

    ret = reset_traffic_count();

    if(ret != RETURN_OK)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to reset the count", __func__, __LINE__);
    }

    platform_hal_dbg_print(PLATFORM_HAL_DBG, "RETURN_OK, Exiting %s:%d", __func__, __LINE__);

    return RETURN_OK;
}

INT platform_hal_setDscp (WAN_INTERFACE interfaceType,TRAFFIC_CNT_COMMAND cmd,char * pDscpVals)
{
    char wan_port_interface[WAN_PORT_INTERFACE_SIZE] = {0};
    int ret = 0;
    platform_hal_dbg_print(PLATFORM_HAL_DBG,"Inside %s:%d",__func__, __LINE__);

    if(interfaceType != EWAN)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Interface : %s is  not supported", __func__, __LINE__, interfaceType);
        return RETURN_ERR;
    }

    ret  = execute("syscfg get wan_physical_ifname",wan_port_interface);
    if(RETURN_OK != ret)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR,"Error in executing cmd to get wan port");
        return RETURN_ERR;
    }

    switch(cmd)
    {
        case TRAFFIC_CNT_START:
            platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Starting traffic count", __func__, __LINE__);
            ret = enable_traffic_count(wan_port_interface, pDscpVals);
            if (ret == RETURN_ERR)
                platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Error in enabling traffic count for wan_port_interface", __func__, __LINE__);
            break;
        case TRAFFIC_CNT_STOP:
            platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Stopping traffic count", __func__, __LINE__);
            ret = disable_traffic_count(wan_port_interface, pDscpVals);
            if (ret == RETURN_ERR)
                platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Error in disabling traffic count for wan_port_interface", __func__, __LINE__);
            break;
        default:
            platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Invalid command", __func__, __LINE__);
    }

    if(ret != RETURN_OK)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed.", __func__, __LINE__);
    }

    platform_hal_dbg_print(PLATFORM_HAL_DBG, "Exiting %s:%d ret:%d", __func__, __LINE__, ret);

    return ret;
}

INT platform_hal_getDscpClientList (WAN_INTERFACE interfaceType, pDSCP_list_t pDSCP_List)
{
    int ret = 0;
    platform_hal_dbg_print(PLATFORM_HAL_DBG,"Inside %s:%d",__func__, __LINE__);

    if(interfaceType != EWAN)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Interface : %s is  not supported", __func__, __LINE__, interfaceType);
        return RETURN_ERR;
    }

    platform_hal_dbg_print(PLATFORM_HAL_INFO, "%s:%d Reading Clients List", __func__, __LINE__);

    ret = read_traffic_count(pDSCP_List);

    if(ret != RETURN_OK)
    {
        platform_hal_dbg_print(PLATFORM_HAL_ERR, "%s:%d Failed to read the recent stats from the driver.", __func__, __LINE__);
    }

    platform_hal_dbg_print(PLATFORM_HAL_DBG, "RETURN_OK, Exiting %s:%d", __func__, __LINE__);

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

/*
 * LGI Specific function
*/
#ifdef OFW_RDKB

int platform_hal_GetCustomerIndex (void)
{
    // Get the customer Index from LGI
    return 8;
}

int platform_hal_GetProductClass (char *pValue)
{
    return RETURN_ERR;
}

int platform_hal_GetCmMacAddress (char *pValue, unsigned int len)
{
    unsigned char mac[6];

    if (len == 0)
        return RETURN_ERR;

    pValue[0] = 0;

    mac[0] = 0x11;
    mac[1] = 0x22;
    mac[2] = 0x33;
    mac[3] = 0x44;
    mac[4] = 0x55;
    mac[5] = 0xAA;

    /*
       MAC address with hex chars in upper case.
       If output buffer is too small then return an error, don't truncate.
    */

    if (snprintf (pValue, len, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]) >= len)
    {
        return RETURN_ERR;
    }

    return RETURN_OK;
}

int platform_hal_GetManufacturer (char *pValue)
{
    return RETURN_ERR;
}

int platform_hal_GetDescription (char *pValue)
{
    return RETURN_ERR;
}

int platform_hal_GetManufacturerOUI (char *pValue)
{
    return RETURN_ERR;
}

int platform_hal_SetLedDSErrorTimer(int value)
{
    return RETURN_OK;
}

int platform_hal_SetLedUSErrorTimer(int value)
{
    return RETURN_OK;
}

int platform_hal_SetLedRegistrationErrorTimer(int value)
{
    return RETURN_OK;
}

int platform_hal_SetLedBrightness(int value)
{
    return RETURN_OK;
}

int platform_hal_SetLedMaxBrightness(int value)
{
    return RETURN_OK;
}

int platform_hal_SetSpeedUpMTARFLossDetection(BOOLEAN bValue)
{
    return RETURN_OK;
}

int platform_hal_GetLedPONRegistrationErrorTimer (void)
{
    return 30;
}

int platform_hal_SetLedPONRegistrationErrorTimer (int value)
{
    return RETURN_OK;
}

int platform_hal_GetLedOLTProvisioningErrorTimer (void)
{
    return 30;
}

int platform_hal_SetLedOLTProvisioningErrorTimer (int value)
{
    return RETURN_OK;
}

int platform_hal_GetLedWanDhcpErrorTimer (void)
{
    return 30;
}

int platform_hal_SetLedWanDhcpErrorTimer (int value)
{
    return RETURN_OK;
}

/*
   If the platform supports a factory provisioned default password for
   the UI then return it here. If not return an error.
*/
int platform_hal_getUIDefaultPassword (char *pValue, unsigned int len)
{
    char *passwd;
    size_t passwd_length;

    passwd = "password";
    passwd_length = strlen(passwd);

    /*
       If output buffer is too small then return an error, don't truncate.
    */
    if (len <= passwd_length)
    {
        return RETURN_ERR;
    }

    memcpy (pValue, passwd, passwd_length + 1);

    return RETURN_OK;
}
#endif
