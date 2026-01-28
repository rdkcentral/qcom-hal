/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2018 RDK Management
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

#include "vlan_hal.h"
#include "safec_lib.h"

#define ETHSW_BUF_SIZE   128
#define MAP_BSS_TYPE_TEARDOWN  0x10
#define MAP_BSS_TYPE_FRONTHAUL 0x20
#define MAP_BSS_TYPE_BACKHAUL  0x40
#define MAP_BSS_TYPE_BSTA      0x80
#define MAP2_R1_BSTA_ASSOC_DISALLOW 0x08
#define MAP2_R2_ABOVE_BSTA_ASSOC_DISALLOW 0x04
#define MAX_BUF_SIZE 300
#define MAX_CMD_SIZE 1024
#define VLANID_DEFAULT "1"
vlan_vlanidconfiguration_t *gpvlan_Config_Head = NULL;

/*
 * @description This HAL is used to create a new vlan group, and assign default vlanID.
 * @param const char *groupName - bridge name
 * @param const char *default_vlanID - default VLANID
 *
 * @retval RETURN_OK if successful (or) return RETURN_OK If group is already exist and has expected vlanID
 * @retval RETURN_ERR if any error is detected
 */

int is_qca_interface_exists(const char *fname, char* output)
{
    char *context = NULL;
    FILE *fp = NULL;

    fp = fopen(fname, "r");
    if (fp)
    {
       fgets(output, MAX_BUF_SIZE - 1, fp);
       fclose(fp);
       strtok_r(output, "\n", &context);
       return 1;
    }
    return 0;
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

uint16_t qca_MapBSSType_check (const uint16_t apIndex) {
    uint16_t MapBSSType = 0;
    char cmd[MAX_CMD_SIZE] = {0};
    char buf[MAX_BUF_SIZE] = {0};
    int ret = 0;

    snprintf(cmd, sizeof(cmd), "/sys/class/net/ath%d/parent",apIndex);

    ret = is_qca_interface_exists(cmd, buf);
    if (!ret) 
	    return MAP_BSS_TYPE_TEARDOWN;

    memset(cmd, 0 ,sizeof(cmd));

    snprintf(cmd, sizeof(cmd), "syscfg get wireless.%s.enable",buf);
    execute(cmd, buf, sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';
    if (buf[0] == '\0' || buf[0] == ' ' || buf[0] == '\n' || !atoi(buf)) {

	return MAP_BSS_TYPE_TEARDOWN;
    }
    
    snprintf(cmd, sizeof(cmd), "syscfg get wireless.ath%d.MapBSSType",apIndex);
    execute(cmd,buf,sizeof(buf));
    buf[strcspn(buf, "\n")] = '\0';

    if (buf[0] == '\0' || buf[0] == ' ' || buf[0] == '\n') {

	return MAP_BSS_TYPE_FRONTHAUL;
    }

    MapBSSType = atoi(buf);
    if (!MapBSSType) {
        return RETURN_ERR;
    }
    return MapBSSType;
}

int vlan_hal_addGroup(const char *groupName, const char *default_vlanID)
{
    char cmdBuff[128] = {0};
    errno_t rc = -1;

    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Check whether group existing or not, if existing neglect the system calls without error */
    if (_is_this_group_available_in_linux_bridge(groupName) == 0)
    {
        printf("%s - Already Exists. Grp Name[%s]\n", __FUNCTION__, groupName);
        return RETURN_OK;
    }

    /* Add new group on bridge */
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl addbr %s", groupName);
    ERR_CHK(rc);
    system(cmdBuff);

    rc = snprintf(cmdBuff, sizeof(cmdBuff), "ifconfig %s up", groupName);
    ERR_CHK(rc);
    system(cmdBuff);

    /* If valid default_vlanid received means we need to store that ID and corresponding group into global link */
    if (default_vlanID != NULL)
    {
        /* Insert the default VLANID with groupname into link. Can we have 2 groups with same vlan id  */
        insert_VLAN_ConfigEntry(groupName, default_vlanID);
    }
    return RETURN_OK;
}

/*
 * @description This HAL is used to delete existing vlan group, and delete corresponding interface association.
 * @param const char *groupName - bridge name
 *
 * @retval RETURN_OK if successful (or) RETURN_OK If group is not exist
 * @retval RETURN_ERR if any error is detected
 */

int vlan_hal_delGroup(const char *groupName)
{
    char cmdBuff[128] = {0};
    errno_t rc = -1;

    /* Prevalidation for received params */
    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Check whether group existing or not, if not existing neglect the system calls without error */
    if (_is_this_group_available_in_linux_bridge(groupName) == -1)
    {
        printf("%s - Not Exists. Grp Name[%s]\n", __FUNCTION__, groupName);
        return RETURN_OK;
    }

    /* Before removing the bridges from the network delete all the bridge interfaces from the
     * group and these must be moved to "down state" by the below system call */
    vlan_hal_delete_all_Interfaces(groupName);
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "ip link set %s down", groupName);
    ERR_CHK(rc);
    system(cmdBuff);

    /* Delete already existing group on bridge */
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl delbr %s", groupName);
    ERR_CHK(rc);
    system(cmdBuff);

    /* Delete Group Entry from Link */
    delete_VLAN_ConfigEntry(groupName);
    return RETURN_OK;
}

/*
 * @description This HAL is used to add interface to existing vlan group, and assign the vlanID.
 * @param const char *groupName - bridge name
 * @param const char *ifName - interface name
 * @param const char *vlanID - VLANID
 *
 * @retval RETURN_OK if successful (or) RETURN_OK If interface is already in group, and has expected vlan ID
 * @retval RETURN_ERR if group is not exist (or) if any error is detected
 */

int vlan_hal_addInterface(const char *groupName, const char *ifName, const char *vlanID)
{
    char cmdBuff[128] = {0},cmdBuff1[128] = {0};
    char TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH] = {0};
    errno_t rc = -1; int id;

    /* Prevalidation for received params */
    if ((groupName == NULL) || (ifName == NULL))
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    if (strncmp(ifName, "ath", strlen("ath")) == 0){
	    sscanf(ifName,"ath%d",&id);
	    rc = qca_MapBSSType_check(id);
	    if ( (rc == MAP_BSS_TYPE_TEARDOWN )) {   // MESH skip bringing up of teardown vaps
		    return RETURN_OK;
	    }
    }

    /* Check whether group existing or not, if not existing neglect the system cals without error */
    if (_is_this_group_available_in_linux_bridge(groupName) == -1)
    {
        printf("%s - Grp Not Exists. Grp Name[%s] Inf Name[%s]\n", __FUNCTION__, groupName, ifName);
        return RETURN_ERR;
    }

    /* If invalid vlanid received means we need to get the vlanid for
     * corresponding groupname from global link. Otherwise use received vlanid further */
    if (vlanID == NULL)
    {
        /* Get the default VLANID based on groupname from link */
        if (get_vlanId_for_GroupName(groupName, TempvlanID) == RETURN_ERR)
        {
            printf("%s - VLANID Not Exists in Link. Grp Name[%s] Inf Name[%s]\n", __FUNCTION__, groupName, ifName);
            return RETURN_ERR;
        }
    }
    else
    {
        rc = strlcpy(TempvlanID, vlanID, sizeof(TempvlanID));
        ERR_CHK(rc);
    }

    /* Check whether interface existing or not. If existing, neglect the system calls without error. Because Linux doesn't
     * allow duplicate entry in between bridge */
    if (_is_this_interface_available_in_linux_bridge(ifName, TempvlanID) == 0)
    {
        printf("%s - Inf Already Exists. Inf Name[%s] VlanID[%s]\n", __FUNCTION__, ifName, TempvlanID);
        return RETURN_OK;
    }

    /* Add new device interface into bridge */
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "vconfig add %s %s; " ,ifName, TempvlanID);
    ERR_CHK(rc);
    system(cmdBuff);
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "sleep 1 ");
    ERR_CHK(rc);
    system(cmdBuff);
    rc = snprintf(cmdBuff, sizeof(cmdBuff), "ip link set %s.%s up", ifName, TempvlanID);
    ERR_CHK(rc);
    system(cmdBuff);
    rc = snprintf(cmdBuff1, sizeof(cmdBuff1), "brctl addif %s %s.%s",groupName, ifName, TempvlanID);
    ERR_CHK(rc);
    system(cmdBuff1);
    return RETURN_OK;
}

/*
 * @description This HAL is used to deassociate existing interface from group.
 * @param const char *groupName - bridge name
 * @param const char *ifName - interface name
 * @param const char *vlanID - VLANID
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int vlan_hal_delInterface(const char *groupName, const char *ifName, const char *vlanID)
{
	char cmdBuff[128] = {0};
	char TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH]= {0};
	errno_t rc = -1;

	/* Prevalidation for received params */
	if ((groupName == NULL) || (ifName == NULL))
	{
		printf("%s - Invalid Params\n", __FUNCTION__);
		return RETURN_ERR;
	}

	/* Check whether group existing or not, if not existing neglect the system calls without error */
	if (_is_this_group_available_in_linux_bridge(groupName) == -1)
	{
		printf("%s - Grp Not Exists. Grp Name[%s] Inf Name[%s]\n", __FUNCTION__, groupName, ifName);
		return RETURN_ERR;
	}

	/* If invalid vlanid received means we need to get the vlanid for corresponding groupname
	 * from global link. Otherwise use received vlanid further */
	if (vlanID == NULL)
	{
		/* Get the default VLANID based on groupname from link */
		if (get_vlanId_for_GroupName(groupName, TempvlanID) == RETURN_ERR)
		{
			printf("%s - VLANID Not Exists in Link. Grp Name[%s] Inf Name[%s]\n", __FUNCTION__, groupName, ifName);
			return RETURN_ERR;
		}
	}
	else
	{
		rc = strlcpy(TempvlanID, vlanID, sizeof(TempvlanID));
		ERR_CHK(rc);
	}

	/* Check whether group and interface existing or not, if not existing neglect the system calls without error */
	if (_is_this_interface_available_in_given_linux_bridge(ifName, groupName, TempvlanID) == -1)
	{
		printf("%s - Inf Not Exists. Grp Name[%s] Inf Name[%s] VlanID[%s]\n", __FUNCTION__, groupName, ifName, TempvlanID);
		return RETURN_OK;
	}

	/* Delete already existing device interface from bridge */
	rc = memset_s(cmdBuff, sizeof(cmdBuff), 0, sizeof(cmdBuff));
	ERR_CHK(rc);
	if (strncmp(TempvlanID, VLANID_DEFAULT,strlen(VLANID_DEFAULT)) == 0) {
		rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl delif %s %s", groupName, ifName);
		ERR_CHK(rc);
		system(cmdBuff);
		return RETURN_OK;
	}
	rc = snprintf(cmdBuff, sizeof(cmdBuff), "vconfig rem %s.%s; brctl delif %s %s", ifName, TempvlanID, groupName, ifName);
	ERR_CHK(rc);
	system(cmdBuff);
	return RETURN_OK;
}

/*
 * @description This HAL is used to dump the particular group setting, for debug purpose
 * @param const char *groupName - bridge name
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int vlan_hal_printGroup(const char *groupName)
{
    char cmd[128] = {0};
    errno_t rc = -1;

    /* Prevalidation for received params */
    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    rc = snprintf(cmd, sizeof(cmd), "brctl show %s", groupName);
    ERR_CHK(rc);
    system(cmd);
    return RETURN_OK;
}

/*
 * @description This HAL is used dump all group setting, for debug purpose
 * @param None.
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int vlan_hal_printAllGroup(void)
{
    char cmd[128] = {0};
    errno_t rc = -1;
    rc = strlcpy(cmd, "brctl show", sizeof(cmd));
    ERR_CHK(rc);
    system(cmd);
    return RETURN_OK;
}

/*
 * @description This HAL is used to deassociate all existing interface from group.
 * @param const char *groupName - bridge name
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int vlan_hal_delete_all_Interfaces(const char *groupName)
{
    FILE *fp = NULL;
    char cmdBuff[128] = {0};
    errno_t rc = -1;
    char buf[128] = {0};
    char ifName[VLAN_HAL_MAX_INTERFACE_NAME_TEXT_LENGTH] = {0}, vlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH] = {0};

    /* Prevalidation for received params */
    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Check whether group existing or not, if not existing neglect the system calls without error */
    if (_is_this_group_available_in_linux_bridge(groupName) == -1)
    {
        printf("%s - Not Exists. Grp Name[%s]\n", __FUNCTION__, groupName);
        return RETURN_OK;
    }

    rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl show %s | awk '{ print $NF }' | tail +2", groupName);
    ERR_CHK(rc);

    fp = popen(cmdBuff, "r");
    if (fp == NULL)
    {
        return RETURN_ERR;
    }

    while(fgets(buf, VLAN_HAL_MAX_LINE_BUFFER_LENGTH, fp) != NULL)
    {
        /* Split out interface name and vlanid from buffer */
        sscanf(buf, "%[^.].%s", ifName, vlanID);
        printf("%s - Del Inf, Grp Name[%s] Inf[%s] VlanID[%s]\n", __FUNCTION__, groupName, ifName, vlanID);
        /* Delete interface corresponding group */
        vlan_hal_delInterface(groupName, ifName, vlanID);
    }
    pclose(fp);
    return RETURN_OK;
}

/*
 * @description This HAL utility is used identify given bridge available in linux bridge.
 * @param const char * br_name - bridge name
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int _is_this_group_available_in_linux_bridge(char *br_name)
{
    char buf[512] = {0};
    char cmd[128] = {0};
    errno_t rc = -1;

    /* Prevalidation for received params */
    if (br_name == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    rc = snprintf(cmd, sizeof(cmd), "brctl show | grep -w %s", br_name);
    ERR_CHK(rc);
    _get_shell_outputbuffer(cmd, buf, sizeof(buf));

    if (strstr(buf, br_name))
        return RETURN_OK;
    else
        return RETURN_ERR;
}

/*
 * @description This HAL utility is used identify given interface available in given bridge.
 * @param const char * br_name - bridge name
 * @param char *vlanID - VLAND ID
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int _is_this_interface_available_in_linux_bridge(char *if_name, char *vlanID)
{
    FILE *fp = NULL;
    char TempifName[VLAN_HAL_MAX_INTERFACE_NAME_TEXT_LENGTH] = {0}, TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH] = {0};
    char buf[512] = {0};
    char cmdBuff[128] = {0};
    errno_t rc = -1;

    /* Prevalidation for received params */
    if ((if_name == NULL) || (vlanID == NULL))
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    rc = strlcpy(cmdBuff, "brctl show | awk '{ print $NF }' | tail +2", sizeof(cmdBuff));
    ERR_CHK(rc);

    fp = popen(cmdBuff, "r");
    if (fp)
    {
        while(fgets(buf, VLAN_HAL_MAX_LINE_BUFFER_LENGTH, fp) != NULL)
        {
            /* Split out interface name and vlanid from buffer */
            sscanf(buf, "%[^.].%s", TempifName, TempvlanID);
            printf("%s - Search Inf, For[Inf[%s] VlanID[%s]] Recvd[Inf[%s] VlanID[%s]]\n", __FUNCTION__, TempifName, TempvlanID, if_name, vlanID);
            /* Search whether given Interface and VlanID available or not. If available, return RETURN_OK */
            if ((strcmp(TempifName, if_name) == FALSE) && (strcmp(TempvlanID, vlanID) == FALSE))
            {
                pclose(fp);
                return RETURN_OK;
            }
        }
        pclose(fp);
    }

    return RETURN_ERR;
}

/*
 * @description This HAL utility is used identify given interface available in anyone of linux bridge.
 * @param char * if_name - interface name
 * @param const char * br_name - bridge name
 * @param char *vlanID - VLAND ID
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int _is_this_interface_available_in_given_linux_bridge(char *if_name, char *br_name,char *vlanID)
{
	FILE *fp = NULL;
	char TempifName[VLAN_HAL_MAX_INTERFACE_NAME_TEXT_LENGTH] = {0}, TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH] = {0};
	char cmdBuff[128] = {0};
	char buf[128] = {0};
	errno_t rc = -1;

	/* Prevalidation for received params */
	if ((br_name == NULL) || (if_name == NULL) || (vlanID == NULL))
	{
		printf("%s - Invalid Params\n", __FUNCTION__);
		return RETURN_ERR;
	}

	rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl show %s | awk '{ print $NF }' | tail +2", br_name);
	ERR_CHK(rc);

	fp = popen(cmdBuff, "r");
	if (fp)
	{
		while(fgets(buf, VLAN_HAL_MAX_LINE_BUFFER_LENGTH, fp) != NULL)
		{
			/* Split out interface name and vlanid from buffer */
			if (strncmp(vlanID, VLANID_DEFAULT, strlen(vlanID)) != 0) {
				sscanf(buf, "%[^.].%s", TempifName, TempvlanID);
			}
			else {
				if (strstr(buf, TempifName) != NULL) {
					pclose(fp);
					return RETURN_OK;
				}
			}
			printf("%s - Search Inf, For[Inf[%s] VlanID[%s]] Recvd[Grp Name[%s] Inf[%s] VlanID[%s]]\n",
					__FUNCTION__, TempifName, TempvlanID, br_name, if_name, vlanID);
			/* Search whether give Interface and VlanID available or not. If available, return RETURN_OK */
			if ((strcmp(TempifName, if_name) == FALSE) && (strcmp(TempvlanID, vlanID) == FALSE))
			{
				pclose(fp);
				return RETURN_OK;
			}
		}
		pclose(fp);
	}

	return RETURN_ERR;
}

/*
 * @description This HAL utility is used get the buffer from shell output
 * @param char * cmd - linux shell command
 * @param char * out - construct the linux system command and copy in this parameter
 * @param int len - length of the output string
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

void _get_shell_outputbuffer(char *cmd, char *out, int len)
{
    FILE *fp = NULL;
    char buf[512] = {0};
    char line_buff[128] = {0};
    errno_t rc = -1;

    fp = popen(cmd, "r");
    if (fp == NULL)
    {
        return RETURN_ERR;
    }

    /*
     * Read full buffer of shell command
     * Note:
     * ----
     * 1. Dont use fgetc() -It doesn't end up EOF
     * 2. Dont use fread() -It leads to crash the process
     */
    while(fgets(line_buff, VLAN_HAL_MAX_LINE_BUFFER_LENGTH, fp) != NULL)
    {
        rc = strlcat(buf, line_buff, sizeof(buf));
        ERR_CHK(rc);
    }
    rc = strlcpy(out, buf, len);
    ERR_CHK(rc);
    pclose(fp);
}

/*
 * @description This HAL utility is used store the VLAN ID, Group Name configuration.
 * @param char *groupName - bridge name
 * @param char *vlanID - VLAND ID
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int insert_VLAN_ConfigEntry(char *groupName, char *vlanID)
{
    vlan_vlanidconfiguration_t *pvlan_Config_Temp = NULL, *pvlan_Config_curr = NULL, *pvlan_Config_prev = NULL;
    errno_t rc = -1;

    if ((groupName == NULL) || (vlanID == NULL))
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Allocate memory for VLAN Config Struct */
    pvlan_Config_Temp = (vlan_vlanidconfiguration_t*)malloc(sizeof(vlan_vlanidconfiguration_t));
    if (pvlan_Config_Temp == NULL)
    {
        printf("%s - Memory Allocate Fails\n", __FUNCTION__);
        return RETURN_ERR;
    }

    rc = memset_s(pvlan_Config_Temp, sizeof(vlan_vlanidconfiguration_t), 0, sizeof(vlan_vlanidconfiguration_t));
    ERR_CHK(rc);
    rc = strlcpy(pvlan_Config_Temp->groupName, groupName, sizeof(pvlan_Config_Temp->groupName));
    ERR_CHK(rc);
    rc = strlcpy(pvlan_Config_Temp->vlanID, vlanID, sizeof(pvlan_Config_Temp->vlanID));
    ERR_CHK(rc);
    pvlan_Config_Temp->nextlink = NULL;

    /* Insert this configuration into link */
    if (gpvlan_Config_Head == NULL)
    {
        gpvlan_Config_Head  = pvlan_Config_Temp;
    }
    else
    {
        pvlan_Config_curr = gpvlan_Config_Head;
        /* Traverse the link while getting the corresponding link */
        while(pvlan_Config_curr->nextlink != NULL)
        {
            /* Return error when trying to add same groupname and VLAN ID for second time */
            if ((strcmp(pvlan_Config_curr->groupName, groupName) == FALSE) && (strcmp(pvlan_Config_curr->vlanID, vlanID) == FALSE))
            {
                printf("%s - Grp and VLAN ID Already Exist. Grp Name[%s] Vlan ID[%s]\n", __FUNCTION__, groupName, vlanID);
                return RETURN_ERR;
            }
            pvlan_Config_prev = pvlan_Config_curr;
            pvlan_Config_curr = pvlan_Config_curr->nextlink;
        }
        pvlan_Config_curr->nextlink = pvlan_Config_Temp;
    }

    return RETURN_OK;
}

/*
 * @description This HAL utility is used delete the VLAN ID, Group Name configuration
 * @param char *groupName - bridge name
 *
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int delete_VLAN_ConfigEntry(char *groupName)
{
    vlan_vlanidconfiguration_t *pvlan_Config_prev = NULL, *pvlan_Config_curr = NULL;

    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_prev = NULL;
    pvlan_Config_curr = gpvlan_Config_Head;

    /* Traverse the link while getting corresponding link */
    while(pvlan_Config_curr != NULL)
    {
        if (strcmp(pvlan_Config_curr->groupName, groupName) == FALSE)
        {
            if (pvlan_Config_prev == NULL)
            {
                gpvlan_Config_Head = pvlan_Config_curr->nextlink;
            }
            else
            {
                pvlan_Config_prev->nextlink = pvlan_Config_curr->nextlink;
            }
            free(pvlan_Config_curr);
            pvlan_Config_curr = NULL;
            return RETURN_OK;
        }
        pvlan_Config_prev = pvlan_Config_curr;
        pvlan_Config_curr = pvlan_Config_curr->nextlink;
    }

    /* Return Error when trying to delete groupname that is not matching */
    printf("%s - Grp Not Exists. Grp Name[%s]\n", __FUNCTION__, groupName);
    return RETURN_ERR;
}

/*
 * @description This HAL utility is used get the VLAN ID for corresponding Group Name from link
 * @param None.
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int get_vlanId_for_GroupName(const char *groupName, char *vlanID)
{
    vlan_vlanidconfiguration_t *pvlan_Config_temp = NULL;
    errno_t rc = -1;

    if (groupName == NULL)
    {
        printf("%s - Invalid Params\n", __FUNCTION__);
        return RETURN_ERR;
    }

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_temp = gpvlan_Config_Head;

    /* Traverse the link while getting corresponding link */
    while(pvlan_Config_temp != NULL)
    {
        /* Find and Copy the VLANID for corresponding group then break the loop */
        if (strcmp(pvlan_Config_temp->groupName, groupName) == FALSE)
        {
            rc = memcpy_s(vlanID, 32, pvlan_Config_temp->vlanID, sizeof(pvlan_Config_temp->vlanID) - 1);
            ERR_CHK(rc);
            return RETURN_OK;
        }
        pvlan_Config_temp = pvlan_Config_temp->nextlink;
    }

    return RETURN_ERR;
}

/*
 * @description This HAL utility is used to print all VLAN ID configurations
 * @param None.
 *
 * @return The status of the operation.
 * @retval RETURN_OK if successful
 * @retval RETURN_ERR if any error is detected
 */

int print_all_vlanId_Configuration(void)
{
    vlan_vlanidconfiguration_t *pvlan_Config_temp = NULL;

    /* Assign the Head Configuration into pre and curr Configuration */
    pvlan_Config_temp = gpvlan_Config_Head;
    printf("-----------------------------\n");
    printf("- GroupName     |       VLANID -\n");
    printf("-----------------------------\n");

    /* Traverse the full link to print vlan configuration */
    while(pvlan_Config_temp != NULL)
    {
        printf("  [%s]  |       [%s]\n", pvlan_Config_temp->groupName, pvlan_Config_temp->vlanID);
        pvlan_Config_temp = pvlan_Config_temp->nextlink;
    }
    return RETURN_OK;
}

int add_primary_interfaces(const char *groupName,  const char *ifName,  const char *vlanID)
{
	char cmdBuff[128] = {0};
	char TempvlanID[VLAN_HAL_MAX_VLANID_TEXT_LENGTH] = {0};
	errno_t rc = -1;
	uint16_t id = 0;

	/* Store the VLANID */
	rc = strlcpy(TempvlanID, vlanID, sizeof(TempvlanID));
	ERR_CHK(rc);
	/* Check whether interface existing or not. If existing, neglect the system calls without error. Because Linux doesn't
	 * allow duplicate entry in between bridge */
	if (_is_this_interface_available_in_linux_bridge(ifName, TempvlanID) == 0)
	{
		printf("%s - Inf Already Exists. Inf Name[%s] VlanID[%s]\n", __FUNCTION__, ifName, TempvlanID);
		return RETURN_OK;
	}

	if (strncmp(ifName, "ath", strlen("ath")) == 0){
		sscanf(ifName,"ath%d",&id);
		rc = qca_MapBSSType_check(id);
		if ( (rc == MAP_BSS_TYPE_TEARDOWN )) {   // MESH skip bringing up of teardown vaps
			return RETURN_OK;
		}
	}
	rc = snprintf(cmdBuff, sizeof(cmdBuff), "ip link set %s up", ifName);
	ERR_CHK(rc);
	system(cmdBuff);
	rc = snprintf(cmdBuff, sizeof(cmdBuff), "brctl addif %s %s", groupName,ifName);
	ERR_CHK(rc);
	system(cmdBuff);	
	return RETURN_OK;
}
