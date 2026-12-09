/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * Licensed under the Apache License, Version 2.0
 */

#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<unistd.h>
#include "gpon_json_hal_server.h"
#include "json_hal_server.h"
#include "json_rpc_common.h"

int trexmodule_load_status()
{
    FILE *fp = NULL;
    char output[4] = {'\0'};
    int count=-1;
    fp = popen("lsmod | grep trex | wc -l", "r");
    if(NULL == fp)
    {
        printf("Failed to run command\n" );
        return -1;
    }
    // * only the first line of the output is of interest * //
    fgets(output, 4, fp);
    sscanf(output, "%d", &count );
    printf("\ngpon-server:trexmodule_load_status: output=%s,count=%d\n", output, count);
    pclose(fp);
    return count;
}


int gponmgrdml_datainit(void)
{
    gpon_pm_enable=1;
    if(gpon_pm_enable == 1)
    {
        if(trexmodule_load_status() < 13)
        {
            sleep(25);
            system("/etc/init.d/omci_done start &");
            sleep(45);
            printf("/etc/init.d/omci_done start has requested in init stage");
        }
    }
    return 0;
}

static int execute(char *command, char *result)
{
    FILE *fp = NULL;
    char output[256] = {'\0'};
    char *str = NULL,*pos=NULL;
    fp = popen(command, "r");
    if(NULL == fp)
    {
        printf("Failed to run command\n" );
        return -1;
    }
    // * only the first line of the output is of interest * //
    fgets(output, sizeof(output)-1, fp);
    if (NULL != (pos=strchr(output, '\n')) ) {
        *pos = '\0';
    }
    snprintf(result, sizeof(output), "%s", output);
    pclose(fp);
    return 0;
}

char* platform_hal_Get_pm_moduleversion()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/sys/global  | grep 'target revision' | awk '{print$6}' | cut -d '(' -f2 | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_Get_pm_voltage_currentvolage()
{
    char sv[32] = {'\0'};
    char sv1[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w vcc  | awk '{print $2}' | cut -d '.' -f2", sv1);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        execute("omci -c 'info anig' | grep -w vcc  | awk '{print $2}' | cut -d '.' -f1", sv);
        strlcat(sv, sv1, sizeof(sv1));
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char*  platform_hal_get_pm_voltage_minvoltage()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w vcc  | awk '{print $4}' | cut -d '[' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_get_pm_voltage_maxvoltage()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w vcc  | awk '{print $6}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char*  platform_hal_get_pm_wavelength_downstream()
{
    char sv[32] = {'\0'};
    char *str = NULL;
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/gpon/global | grep -w gpon_mode | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        printf("\n3:%s:sv=%s", __func__, sv);
    	str = strstr(sv, "XG");
    	if(NULL != str)
    	{
	    return "1577";
    	}
    	else
    	{
	    return "1490";
    	}
    }
    return "-1";
}
char* platform_hal_get_wavelength_upstream()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *str = NULL;
    ret = execute("cat /proc/trex/gpon/global | grep -w gpon_mode | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
	printf("\n4:%s:sv=%s", __func__, sv);
        str = strstr(sv, "XG");
        if(NULL != str)
        {
            return "1271";
        }
        else
        {
            return "1310";
        }
    }
    return "-1";
}
char* platform_hal_get_pm_bais_currentbais()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w bias  | awk '{print $2}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
	memset(retValue, 0, 32);
	strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_get_pm_bais_highbais()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w bias  | awk '{print $6}' ", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;

    }
    return "-1";
}

char* platform_hal_get_pm_temp_currentTemp()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w degree | awk '{print $2}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}
char* platform_hal_get_pm_temp_minTemp()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w degree | awk '{print $4}' | cut -d '[' -f2-", sv);
    //ret = execute("omci -c 'info anig' | grep -w degree | awk '{print $4}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}
char* platform_hal_get_pm_temp_maxTemp()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    ret = execute("omci -c 'info anig' | grep -w degree | awk '{print $6}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}
char* platform_hal_get_pm_adminstrativestate()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info anig' | grep -w degree | awk '{print $6}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        printf("\n10:%s=%s", __func__, sv);
	memset(retValue, 0, 32);
	strlcpy(retValue, sv, strlen(sv) + 1);
        return "HC:01";
    }
    return "-1";
}
char*  platform_hal_get_pm_operationalstate()
{
    char sv[32] = {'\0'};
    int res = RETURN_ERR;
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        //return "-1";
    }
    else
    {
        printf("\n11:%s=%s", __func__, sv);
	res=strcmp(sv,"O5");
        if(res==0)
	   return "Active";
        else
	   return "InActive";
    }
    return "-1";
}
/*char* platform_hal_Get_pm_cage()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;
    
    ret = execute("cat /proc/device-tree/model", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
	str = strstr(sv, "AP-AL06");
        if(NULL != str)
        {
            strlcpy(retValue, "BoB", strlen("BoB") + 1);
        }
        else
        {
            strlcpy(retValue, "SFP", strlen("SFP") + 1);
        }
        return retValue;
    }
    return "-1";
}*/

char* platform_hal_Get_pm_cage()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'cage' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_Get_pm_modulename()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'modulename' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_Get_pm_modulevendor()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'modulevendor' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_Get_pm_modulefirmwareversion()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    
    ret = execute("cat /version.txt | grep 'VERSION' -w | cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        // sscanf(sv, "%x", &itemp );
	memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_Get_pm_connector()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'connector' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

int platform_hal_Get_PM_ponmode(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/global | grep -w gpon_mode | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        // sscanf(sv, "%x", &itemp );
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_nominalbitratedownstream(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/global | grep -w us_rate | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1 | cut -d 'G' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}
int platform_hal_Get_PM_nominalbitrateupstream(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/global | grep -w us_rate | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1 | cut -d 'G' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}

char* platform_hal_Get_pm_redundancystate()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'redundancystate' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_get_pm_upstream()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("/etc/omci/script/misc/bosa.sh phymedia_info | grep 'upstream' -w |cut -d '=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

int platform_hal_Get_PM_alam_rdi(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w RDI | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active") +1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_pee(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w PEE | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active") +1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_mis(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w MIS | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active") +1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_los(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
//    ret = execute("grep -w rx_los /proc/trex/io/pon | awk '{print $2}'", sv);
    ret = execute("cat /proc/trex/gpon/alarm | grep -w LOS | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active") +1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_lof(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
//    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
      ret = execute("cat /proc/trex/gpon/alarm | grep -w LOF | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_dact(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w DACT | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;

}

int platform_hal_Get_PM_alam_dis(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res=RETURN_ERR;
    int msgonuid = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w DIS | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &msgonuid);
        memset(sv, 0, 32);
        ret = execute("cat /proc/trex/gpon/alarm | grep -w DIS | awk '{ print $4 }'", sv);
        if(RETURN_OK != ret)
        {
            printf("\nError %s\n", __func__);
        }
        else
        {
            if(msgonuid>0 && strcmp(sv, "-")!=0)
               strlcpy(pValue, "Active", strlen("Active")+1);
            else
               strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);
        }

    }
    return ret;
}
int platform_hal_Get_PM_alam_mem(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res=RETURN_ERR;
    int msgonuid = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w MEM | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &msgonuid);
        memset(sv, 0, 32);
        ret = execute("cat /proc/trex/gpon/alarm | grep -w MEM | awk '{ print $4 }'", sv);
        if(RETURN_OK != ret)
        {
            printf("\nError %s\n", __func__);
        }
        else
        {
            if(msgonuid>0 && strcmp(sv, "-")!=0)
               strlcpy(pValue, "Active", strlen("Active")+1);
            else
               strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);
        }

    }
    return ret;
}
int platform_hal_Get_PM_alam_suf(CHAR* pValue)
{
    char sv[32] = {'\0'}, conustate[32]={'\0'};
    int ret = RETURN_ERR,res=RETURN_ERR;
    int msgonuid = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w SUF | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv,"%s", conustate);
        memset(sv, 0, 32);
        ret = execute("cat /proc/trex/gpon/alarm | grep -w SUF | awk '{ print $4 }'", sv);
        if(RETURN_OK != ret)
        {
            printf("\nError %s\n", __func__);
        }
        else
        {
            sscanf(sv, "%d", &msgonuid);
            if(msgonuid>0 && (strcmp(conustate, "O5") != 0) )
               strlcpy(pValue, "Active", strlen("Active")+1);
            else
               strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);
        }

    }
    return ret;
}
int platform_hal_Get_PM_alam_rogue(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w ROGUE | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_sf(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep ' SF' | awk {'print $3'}", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_sd(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep ' SD' | awk {'print $3'}", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}


int platform_hal_Get_PM_alam_tf(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    int ltempdata1=0;
    int ltempdata2=0;
    int ltempdata3=0;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w TF | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &ltempdata1);

        execute("cat /proc/trex/gpon/alarm | grep -w TF | awk '{ print $4 }'", sv);
        sscanf(sv, "%d", &ltempdata2);

        if(ltempdata1>ltempdata2)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}


int platform_hal_Get_PM_alam_lcdg(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res= RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w LCDG | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        //strlcpy(pValue, sv, strlen(sv));
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(pValue, "Active", strlen("Active")+1);
        else
           strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);

    }
    return ret;
}

int platform_hal_Get_PM_alam_lods(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR,res=RETURN_ERR;
    int msgonuid = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/alarm | grep -w LODS | awk '{ print $3 }'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%d", &msgonuid);
        memset(sv, 0, 32);
        ret = execute("cat /proc/trex/gpon/alarm | grep -w LODS | awk '{ print $4 }'", sv);
        if(RETURN_OK != ret)
        {
            printf("\nError %s\n", __func__);
        }
        else
        {
            if(msgonuid>0 && strcmp(sv, "-")!=0)
               strlcpy(pValue, "Active", strlen("Active")+1);
            else
               strlcpy(pValue, "INACTIVE", strlen("INACTIVE")+1);
        }
   }
   return ret;
}

int platform_hal_Get_PM_status(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        if(strcmp(sv,"O1") == 0)
           strlcpy(pValue, "Down", strlen("Down")+1);
        else if(strcmp(sv,"O5") == 0)
           strlcpy(pValue, "Up", strlen("Up")+1);
        else
           strlcpy(pValue, "NotPresent", strlen("NotPresent")+1);

    }
    return ret;
}

int platform_hal_Get_PM_pt_signalfail(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w SF_threshold | awk '{print$3}' | cut -d '(' -f2 |cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_pt_signaldegrade(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w SD_threshold | awk '{print$3}' | cut -d '(' -f2 |cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_rxp_signalevel(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Optical_signal_level | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_rxp_signalevellt(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Lower_optical_threshold | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}

int platform_hal_Get_PM_rxp_signalevelut(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Upper_optical_threshold | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}

int platform_hal_Get_PM_txp_signalevel(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Transmit_optical_level | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_txp_signalevellt(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Lower_transmit_power_threshold | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_Get_PM_txp_signalevelut(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Upper_transmit_power_threshold | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
        //strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_get_gem_entrycount(CHAR* pValue)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue )
    {
        return RETURN_ERR;
    }

    ret = execute("cat /proc/trex/gpon/xgem", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, "01", strlen("01")+1);
    }
    return 1;
}
int platform_hal_get_gem_portid(CHAR* pValue, int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 128, "cat /proc/trex/gpon/xgem | sed -n '/us total:/q;p' | awk '{print $4}' | awk 'NR==%d' | cut -d '(' -f1", index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}
int platform_hal_get_gem_traffctype(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR, res=RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 128, "cat /proc/trex/gpon/xgem | grep 'encrypt' | grep 'intid=' | awk '{print$7}' | awk 'NR==%d' | cut -d '(' -f2 | cut -d ')' -f1", index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	res=strcmp(sv,"ucast");
        if(res==0)
	    strlcpy(pValue, "Unidirectional", strlen("Unidirectional")+1);
        else
	    strlcpy(pValue, "Bidirectional", strlen("Bidirectional")+1);
    }
}
int platform_hal_get_gem_transmittedframes(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 128, "cat /proc/trex/pmhd/gpon | grep 'tx frames'  -A65536 | awk '{print $4}' | awk 'NR==%d' | awk '{sum += $1} END {print sum}'", index+2);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, sv, strlen(sv) + 1);
    }
}
int platform_hal_get_gem_receivedframes(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 128, "cat /proc/trex/pmhd/gpon | grep 'rx frames'  -A65536 | awk '{print $4}' | awk 'NR==%d' | awk '{sum += $1} END {print sum}'", index+2);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, sv, strlen(sv) + 1);
    }
}
int platform_hal_get_gem_allocid(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 128, "omci -c 'gpon gem' | grep 'Alloc-Id' -A64536 | awk {'print $2'} | awk 'NR==%d' | awk '{sum += $1} END {print sum}'", index+2);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, sv, strlen(sv) + 1);
        //return "HC=22";
    }
}
int platform_hal_get_gem_directions(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }

    snprintf (snbuf, 128, "omci -c 'gpon gem' | grep Mcast -A65536 | awk '{print $10}' | awk 'NR==%d'", index+2);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
        if(strcmp(sv,"0")==0)
            strlcpy(pValue, "Bidirectional", strlen("Bidirectional")+1);
        else
            strlcpy(pValue, "Unidirectional", strlen("Unidirectional")+1);
    }
}
int platform_hal_get_gem_framehecerrors(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue )
    {
        return RETURN_ERR;
    }

    // snprintf (snbuf, 128, "cat /proc/trex/gpon/xgem | sed -n '/us total:/q;p' | awk '{print $4}' | awk 'NR==%d' | cut -d '(' -f1", index);
    // ret = execute(snbuf, sv);
    ret = execute("cat /proc/trex/gpon/xgem", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, "HCxxx", strlen("HCxxx")+1);
        //return "HC=33";
    }
}
int platform_hal_get_gem_frameslost(CHAR* pValue, int index)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    // snprintf (snbuf, 128, "cat /proc/trex/gpon/xgem | sed -n '/us total:/q;p' | awk '{print $4}' | awk 'NR==%d' | cut -d '(' -f1", index);
    // ret = execute(snbuf, sv);
    ret = execute("cat /proc/trex/gpon/xgem", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
	strlcpy(pValue, "12345", strlen("12345")+1);
        //return "HC=0";
    }
}
int platform_hal_get_gem_ethernetflow_egress_tagged(CHAR* pValue, int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $11'} | awk 'NR==%d' | tr -d ','", tot+1-index); // 8+1-8
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return -1;
    }
    else
    {
        if(strcmp(sv,"1") == 0)
           strlcpy(pValue, "Single", strlen("Single")+1);
        else if(strcmp(sv,"2") == 0)
           strlcpy(pValue, "Double", strlen("Double")+1);
        else
           strlcpy(pValue, "Untagged", strlen("Untagged")+1);
    }
    return 0;
}

char* platform_hal_get_gem_ethernetflow_egress_cvlan_vid(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $15'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}' ", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}

char* platform_hal_get_gem_ethernetflow_egress_cvlan_pcp(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $16'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_egress_cvlan_dei(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $17'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_egress_svlan_vid(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $12'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_egress_svlan_pcp(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $13'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_egress_svlan_dei(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $14'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_tagged(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $4'} | awk 'NR==%d' | tr -d ','", tot+1-index); // 8+1-8
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        if(strcmp(sv,"0") == 0)
           strlcpy(svValue, "Single", strlen("Single")+1);
        else if(strcmp(sv,"1") == 0)
           strlcpy(svValue, "Double", strlen("Double")+1);
        else
          // strlcpy(svValue, "Untagged", strlen("Untagged")+1);
	  strlcpy(svValue, "Single", strlen("Single")+1);
        return svValue;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_cvlan_vid(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $8'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_cvlan_pcp(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $9'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_cvlan_dei(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $10'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_svlan_vid(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $5'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_svlan_pcp(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $6'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gem_ethernetflow_ingress_svlan_dei(int index, int tot)
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk {'print $7'} | awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", tot+1-index);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}


char* platform_hal_get_gtc_correctedfecbytes()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fec_byte_corrected' | awk '{print $7}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gtc_correctedfeccodewords()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fec_codewd_corrected' | awk '{print $3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gtc_uncorrectedfeccodewords()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fec_codewd_uncorrected' | awk '{print $7}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gtc_totalfeccodewords()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fec_codewd' | awk '{print $3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}

char* platform_hal_get_gtc_hecerrorcount()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'xgem_hd_hec_err' | awk '{print $7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fs_hec_err' | awk '{print $3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'psbd_hec_err' | awk '{print $7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, 32,"%lu", sumhecerr);
        return svValue;
    }
}


char* platform_hal_get_gtc_psbdhecerrors()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'psbd_hec_err' | awk '{print $7}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gtc_framehecerrors()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fs_hec_err' | awk '{print $3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_gtc_framelost()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'fs_hec_err' | awk '{print $3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/gpon | grep -w 'psbd_hec_err' | awk '{print $7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	snprintf(svValue, 32, "%lu", sumhecerr);
        return svValue;
    }
}


int platform_hal_get_ploam_onuid(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep -w id  | cut -d':' -f2- | cut -d '(' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%x", itemp);
    }
    return ret;
}

int platform_hal_get_ploam_vendorid(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep 'sn' | cut -d'=' -f2- | cut -c 1-4", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_get_ploam_serialnumber(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep 'sn' | cut -d'=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_get_ploam_registrationstate(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_get_ploam_activationcounter(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    // ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-10", sv);
    ret = execute("cat /proc/trex/gpon/edr | grep 'O5.1' | awk '{print $5}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

char* platform_hal_get_ploam_txmessagecount()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_bst_prof' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_assign_onuid' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_ranging_time' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_deact_onuid'  | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_dis_sn' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_assign_allocid' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_sleep_allow' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_adjust_tx_wl' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_sys_prof' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_protec_ctl' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_pwr_cons_inq' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_proprietary' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_mic_err' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_req_reg' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_key_ctl' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_cali_req' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_tuning_ctl' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_ch_prof' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_change_pwrl' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_reboot' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamd event' -A 11 | grep 'msg_unknown' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, 32, "%lu", sumhecerr);
        return svValue;
    }
}
char* platform_hal_get_ploam_rxmessagecount()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_sn_onu' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_reg' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_ack' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_key_rpt' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_pwr_cons_rpt' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_reg_zseq' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_ack_zseq' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_tuning_resp' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/gpon/edr | grep -w 'ploamu event' -A 5 | grep 'msg_sleep_req' | awk '{print$5}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, 32, "%lu", sumhecerr);
        return svValue;
    }
}

int platform_hal_get_ploam_registrationtimers_TO1(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/mac | grep -w timer_to1_num | awk '{print $1}' | cut -d'=' -f2-", sv);
   if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

int platform_hal_get_ploam_registrationtimers_TO2(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/mac | grep -w timer_to2_num | awk '{print $1}' | cut -d'=' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        strlcpy(pValue, sv, strlen(sv) + 1);
    }
    return ret;
}

char* platform_hal_get_ploam_micerrors()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/gpon | grep -w ploam_mic_err | awk '{print $3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
	return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
	//return sv;
    }
}

char* platform_hal_get_tr69_url()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info wanif' | grep cwmp_enable | awk {'print $1'} | cut -d':' -f2-", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        if(strcmp(sv,"1") == 0)
	    execute("omci -c 'info wanif' | grep 'cwmp_acs_url' |  cut -d':' -f2-", sv);
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_tr69_associatedtag()
{
    char sv[64] = {'\0'};
    int val1, val2, val3;
    unsigned int associated_tag;
    int ret = RETURN_ERR;

    ret = execute("omci -c 'mib me 340' | grep -w Associated_tag | awk -F 'Associated_tag: ' '{print $2}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	sscanf(sv, "0x%x(%d), 0x%x(%d), 0x%x(%d)", &val1, &val1, &val2, &val2, &val3, &val3);
	associated_tag = (val1 << 13 | val2 << 12 | val3);
	snprintf(svValue, sizeof(svValue), "%u", associated_tag);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_tr69_meid()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'mib me 340' | grep -w meid | awk {'print $2'} | cut -d '(' -f2 | cut -d')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_veip_entrycount()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'info wanif' | grep -w 'veip ' -A 1 | grep -v 'veip ' | awk '{print $1}' | cut -d 'x' -f2 | cut -d ':' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_veip_meid()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'mib me 329' | grep -w meid | awk {'print $2'} | cut -d '(' -f2 | cut -d')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_veip_administrativestate()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    int res = RETURN_ERR;

    ret = execute("omci -c 'mib me 329' | grep -w 'Administrative_state:' | awk '{print $3}' | cut -d '(' -f2 | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	memset(svValue, 0, 256);
        res=strcmp(sv,"1");
        if(res==0)
           strlcpy(svValue, "Lock", strlen("Lock")+1);
        else
           strlcpy(svValue, "Unlock", strlen("Unlock")+1);
        return svValue;
        //return sv;
    }
}

char* platform_hal_get_veip_operationalstate()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, res=RETURN_ERR;

    ret = execute("omci -c 'mib me 329' | grep -w 'Operational_state' | awk '{print $3}' | cut -d '(' -f2 | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        res=strcmp(sv,"0");
        if(res==0)
           strlcpy(svValue, "Up", strlen("Up")+1);
        else
           strlcpy(svValue, "Unknown", strlen("Unknown")+1);
        return svValue;
        //return sv;
    }
}
char* platform_hal_get_veip_interfacename()
{
    char sv[256] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("omci -c 'cf' | grep ifname -A2 | awk {'print $6'} | tail -1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
	//return "xxx";
	
    }
}
char* platform_hal_get_veip_ethernetflow_egresstagged(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    
    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $2'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        if(strcmp(sv,"1") == 0)
           strlcpy(svValue, "Single", strlen("Single")+1);
        else if(strcmp(sv,"2") == 0)
           strlcpy(svValue, "Double", strlen("Double")+1);
        else
           strlcpy(svValue, "Single", strlen("Single")+1);
           // strlcpy(svValue, "Untagged", strlen("Untagged")+1);
	return svValue;
    }
}

char* platform_hal_get_veip_ethernetflow_egresscvlan(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $3'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_egresscslan(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $4'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_egress_qvlan_vid(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $5'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_egress_qvlan_pcp(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $6'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_egress_qvlan_dei(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $7'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_tagged(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $2'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        memset(svValue, 0, 256);
        if(strcmp(sv,"1") == 0)
           strlcpy(svValue, "Single", strlen("Single")+1);
        else if(strcmp(sv,"2") == 0)
           strlcpy(svValue, "Double", strlen("Double")+1);
        else
           // strlcpy(svValue, "Untagged", strlen("Untagged")+1);
           strlcpy(svValue, "Single", strlen("Single")+1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_cvlan(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $3'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_svlan(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $4'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_qvlan_vid(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $5'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_qvlan_pcp(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $6'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}
char* platform_hal_get_veip_ethernetflow_ingress_qvlan_dei(int index)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    snprintf (snbuf, 192, "omci -c 'cf ethflow veip_ingress' | sed -ne '/EthernetFlow.Ingress/,$ p' | awk {'print $7'} |  awk 'NR==%d' | tr -d ',' | awk '{sum += $1} END {print sum}'", index+3);
    ret = execute(snbuf, sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}

char* platform_hal_get_veip_interdomainname(int index)
{
    char sv[32] = {'\0'}, buffer[256]= {'\0'};
    int ret = RETURN_ERR;
    char buf1[32]= {'\0'}, buf2[32]= {'\0'} ;
    char buf3[32]= {'\0'}, buf4[32]= {'\0'} ;

    ret = execute("omci -c 'mib me 329' | grep -w 'Interdomain_name:' | awk '{print $3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	strlcat(buf1, platform_hal_get_veip_ethernetflow_egresstagged(index), sizeof(svValue));
	strlcat(buf2, platform_hal_get_veip_ethernetflow_egress_qvlan_vid(index), sizeof(svValue));
	strlcat(buf3, platform_hal_get_veip_ethernetflow_egress_qvlan_pcp(index), sizeof(svValue));
	strlcat(buf4, platform_hal_get_veip_ethernetflow_egress_qvlan_dei(index), sizeof(svValue));
	ret = strlen(sv);
	if (ret < 2)
	    snprintf(buffer, strlen(buf1)+strlen(buf2)+strlen(buf3)+strlen(buf4)+8,  "www#%s-%s-%s-%s",buf1, buf2, buf3, buf4);
	else
	    snprintf(buffer, strlen(buf1)+strlen(buf2)+strlen(buf3)+strlen(buf4)+strlen(sv)+5,"%s#%s-%s-%s-%s", sv, buf1, buf2, buf3, buf4);
        memset(svValue, 0, 256);
	strlcpy(svValue, buffer, strlen(buffer) + 1);
        return svValue;
    }
}

char* platform_hal_get_omci_rxbaselinemessagecountvalid()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 6 | grep -w 'dev_type_a' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci tx' -A 4 | grep -w 'dev_type_a' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	snprintf(svValue, 32, "%lu", sumhecerr);
        return svValue;
        //return sv;
    }
}

char* platform_hal_get_omci_rxextendedmessagecountvalid()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 6 | grep -w 'dev_type_b' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci tx' -A 4 | grep -w 'dev_type_b' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
	snprintf(svValue, 32, "%lu", sumhecerr);
        return svValue;
        //return sv;
    }
}

char* platform_hal_get_omci_micerrors()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/sys/omci | grep -w 'mic_error' | awk '{print$2}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
        //return sv;
    }
}

char* platform_hal_get_omci_messagecount()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 5 | grep -w 'dev_type_b' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 5 | grep -w 'dev_type_a' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 5 | grep -w 'dev_type_other' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 5 | grep -w 'mic_error' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci rx' -A 5 | grep -w 'dropped' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci tx' -A 3 | grep -w 'dev_type_a' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci tx' -A 3 | grep -w 'dev_type_b' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/sys/omci | grep -w 'omci tx' -A 3 | grep -w 'dev_type_other' | awk '{print$2}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, 32, "%lu", sumhecerr);
        //strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}

//LGI-ONT
int platform_hal_get_ont_encryptionstatus(CHAR* pValue)
{
   char us_sum_str[32] = {'\0'};
    char ds_sum_str[32] = {'\0'};
    int ret = RETURN_ERR;

    if(NULL == pValue)
    {
        return RETURN_ERR;
    }

    // Get count of lines with upstream encryption enabled (UsEnc=1)
    ret = execute("omci -c 'gpon gem' | grep ether | grep bi | awk '{if ($6 == 1) c++} END {print c+0}'", us_sum_str);
    if(RETURN_OK != ret)
    {
        printf("\nError getting upstream encryption count in %s\n", __func__);
        return RETURN_ERR;
    }

    // Get count of lines with downstream encryption enabled (DsEnc=1)
    ret = execute("omci -c 'gpon gem' | grep ether | grep bi | awk '{if ($9 == 1) c++} END {print c+0}'", ds_sum_str);
    if(RETURN_OK != ret)
    {
        printf("\nError getting downstream encryption count in %s\n", __func__);
        return RETURN_ERR;
    }

    int us_sum = atoi(us_sum_str);
    int ds_sum = atoi(ds_sum_str);

    if(us_sum != 0 && ds_sum != 0)
    {
        strlcpy(pValue, "Bidirectional", strlen("Bidirectional")+1);
    }
    else if(us_sum != 0 && ds_sum == 0)
    {
        strlcpy(pValue, "Upstream", strlen("Upstream")+1);
    }
    else if(us_sum == 0 && ds_sum != 0)
    {
        strlcpy(pValue, "Downstream", strlen("Downstream")+1);
    }
    else // us_sum == 0 && ds_sum == 0
    {
        strlcpy(pValue, "Off", strlen("Off")+1);
    }

    return RETURN_OK;
}

int platform_hal_get_ont_status(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        if(strcmp(sv,"OO") == 0)
           strlcpy(pValue, "Initial state", strlen("Initial state")+1);
        else if(strcmp(sv,"O1") == 0)
           strlcpy(pValue, "Initial state Off-Sync", strlen(" Initial state Off-Sync")+1);
        else if(strcmp(sv,"O2") == 0)
           strlcpy(pValue, " Initial state Profile learning", strlen(" Initial state Profile learning")+1);
        else if(strcmp(sv,"O3") == 0)
           strlcpy(pValue, "Serial Number state", strlen("Serial Number state")+1);
        else if(strcmp(sv,"O4") == 0)
           strlcpy(pValue, "Ranging state", strlen("Ranging state")+1);
        else if(strcmp(sv,"O5") == 0)
           strlcpy(pValue, "Operation state", strlen("Operation state")+1);
	else if(strcmp(sv,"O6") == 0)
           strlcpy(pValue, "Associated state", strlen("Associated state")+1);
	else if(strcmp(sv,"O7") == 0)
           strlcpy(pValue, "Intermittent LODS state", strlen("Intermittent LODS state")+1);
        else
           strlcpy(pValue, "Emergency Stop state", strlen("Emergency Stop state")+1);

    }
    return ret;
}

int platform_hal_Get_ont_standards(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/global | grep -w gpon_mode | awk '{print $2}' | cut -d '(' -f2- | cut -d ')' -f1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        if(strcmp(sv,"XGPON") == 0)
           strlcpy(svValue, "ITU-T G.987", strlen("ITU-T G.987")+1);
        else
           strlcpy(svValue, "ITU-T G.9807.1", strlen(" ITU-T G.9807.1")+1);
    }
    return ret;
}
// Device.Optical
char* platform_hal_get_opt_enable()
{
    memset(retValue, 0, 32);
    // Check if omcimain process is running
    if (system("pidof omcimain > /dev/null") == 0) {
        strlcpy(retValue, "TRUE", strlen("TRUE") + 1);
    } else {
        strlcpy(retValue, "FALSE", strlen("FALSE") + 1);
    }

    return retValue;

}

int platform_hal_get_opt_status(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("cat /proc/trex/gpon/onu | grep -w state | cut -c 7-8", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        if(strcmp(sv,"O1") == 0)
           strlcpy(pValue, "Down", strlen("Down")+1);
	else if(strcmp(sv,"O2") == 0)
	   strlcpy(pValue, "Unknown", strlen("Unknown")+1);
	else if(strcmp(sv,"O3") == 0)
	   strlcpy(pValue, "Dormant", strlen("Dormant")+1);
	else if(strcmp(sv,"O4") == 0)
	   strlcpy(pValue, "NotPresent", strlen("NotPresent")+1);
        else if(strcmp(sv,"O5") == 0)
           strlcpy(pValue, "Up", strlen("Up")+1);
	else if(strcmp(sv,"O6") == 0)
	   strlcpy(pValue, "Error", strlen("Error")+1);
        else
           strlcpy(pValue, "LowerLayerDown", strlen("LowerLayerDown")+1);

    }
    return ret;
}

char* platform_hal_get_opt_alias()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("cat /proc/omciibc | head -n 1 | cut -d '-' -f 1", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_get_opt_lastchange()
{
    char sv[256] = {'\0'};
    char *str = NULL;

    int ret = RETURN_ERR, itemp;

    ret = execute("cat /proc/trex/gpon/onu | grep state | awk '{print $2}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        memset(retValue, 0, 32);
        strlcpy(retValue, sv, strlen(sv) + 1);
        return retValue;
    }
    return "-1";
}

char* platform_hal_get_opt_statsbytes()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_byte_out | awk '{print$3}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}

char* platform_hal_get_opt_statsbytesreceived()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_byte_in | awk '{print$8}'", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    }
}

char* platform_hal_get_opt_statspackets()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_ucast | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_bcast | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_mcast | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_mem_ov | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_lkp_ov | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_treat | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_fcs_err | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_mac_err | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_pause | awk '{print$3}'", sv);
    sumhecerr-=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, sizeof(svValue), "%lu", sumhecerr);
        return svValue;
    }
}

char* platform_hal_get_opt_statspacketsreceived()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_ucast | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_bcast | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_mcast | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, sizeof(svValue), "%lu", sumhecerr);
        return svValue;
    }
}

char* platform_hal_get_opt_discard()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_mem_ov | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_lkp_ov | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_treat | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, sizeof(svValue), "%lu", sumhecerr);
        return svValue;
    }
}

char* platform_hal_get_opt_discardpackets()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_drop_mem_ov | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_drop_lkp_ov | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep ds_drop_treat | awk '{print$7}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, sizeof(svValue), "%lu", sumhecerr);
        return svValue;
    }
}

int platform_hal_get_optical_transmitlevel(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Transmit_optical_level | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}

int platform_hal_get_optical_signallevel(CHAR* pValue)
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR, itemp;
    if(NULL == pValue )
    {
        return RETURN_ERR;
    }
    ret = execute("omci -c 'mib me 263' | grep -w Optical_signal_level | cut -d':' -f3- | cut -d '(' -f1 | cut -d 'x' -f2", sv);
    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
    }
    else
    {
        sscanf(sv, "%x", &itemp );
        snprintf(pValue, 32, "%d", itemp);
    }
    return ret;
}

char* platform_hal_get_opt_statserrors()
{
    char sv[32] = {'\0'};
    int ret = RETURN_ERR;
    char *err;
    long sumhecerr=0;

    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_mem_ov | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_lkp_ov | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep us_drop_treat | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_mac_err | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_runt | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);
    ret = execute("cat /proc/trex/pmhd/l2dsrv | grep rx_fcs_err | awk '{print$3}'", sv);
    sumhecerr+=strtoul(sv,&err,10);

    if(RETURN_OK != ret)
    {
        printf("\nError %s\n", __func__);
        return "-1";
    }
    else
    {
        snprintf(svValue, sizeof(svValue), "%lu", sumhecerr);
        return svValue;
    }
}

// Device.DeviceInfo
char* platform_hal_get_onu_mac_address()
{
	char sv[32] = {'\0'};
        int ret = RETURN_ERR;
       
	// brlan0 or erouter0
	ret = execute("cat /sys/class/net/brlan0/address | tr -d '\\n'", sv); 

        if(RETURN_OK != ret)
    	{
        printf("\nError %s\n", __func__);
        return "-1";
   	}
    	else
   	{
        strlcpy(svValue, sv, strlen(sv) + 1);
        return svValue;
    	}
	
	return "00:00:00:00:00";
}

bool GponHal_X_RDK_ONT_PhysicalMedia(hal_param_t param_request, json_object *jreply)
{
	hal_param_t param_response;
	// Device_X_RDK_ONT_PhysicalMedia_getallparametrs();

	/*DML_PHY_MEDIA_LIST_T* gponPhyList = &(pGponDmlData->gpon.PhysicalMedia);
	DML_PHY_MEDIA_CTRL_T* gponPhyMediaData = gponPhyList->pdata[0];
	DML_PHY_MEDIA* gponPhyMedia = &(gponPhyMediaData->dml);
	if(gponPhyMedia != NULL)
	{
		printf("GponHal_X_RDK_ONT_PhysicalMedia:we are good to go");
	}
	*/
	// printf("\nGponHal_X_RDK_ONT_PhysicalMedia: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
	if( strstr(param_request.name, "Device.X_RDK_ONT.PhysicalMedia."))
	{
	        strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.ModuleVendor", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_modulevendor(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.ModuleName", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_modulename(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.ModuleVersion", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_moduleversion(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.ModuleFirmwareVersion", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_modulefirmwareversion(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		
		memset(paradata, 0, 256);
		platform_hal_Get_PM_ponmode(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.PonMode", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                
		strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Connector", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_connector(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_nominalbitratedownstream(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.NominalBitRateDownstream", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_nominalbitrateupstream(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.NominalBitRateUpstream", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_status(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Status", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.RedundancyState", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_Get_pm_redundancystate(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		
               /* strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.RDI", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, "INACTIVE", sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }*/
		memset(paradata, 0, 256);
                platform_hal_Get_PM_alam_rdi(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.RDI", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                /*strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.PEE", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, "INACTIVE", sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }*/
		memset(paradata, 0, 256);
                platform_hal_Get_PM_alam_pee(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.PEE", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_los(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LOS", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_lof(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LOF", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_dact(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.DACT", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_dis(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.DIS", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                /*strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.MIS", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, "INACTIVE", sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }*/
		memset(paradata, 0, 256);
                platform_hal_Get_PM_alam_mis(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.MIS", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_mem(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.MEM", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_suf(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SUF", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_sf(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SF", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_sd(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SD", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_lcdg(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LCDG", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		// platform_hal_Get_PM_alam_tf
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_tf(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.TF", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
	
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_lods(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LODS", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
	
		memset(paradata, 0, 256);
		platform_hal_Get_PM_alam_rogue(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alarm.ROGUE", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

 		memset(paradata, 0, 256);
		platform_hal_Get_PM_pt_signalfail(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.PerformanceThreshold.SignalFail", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_pt_signaldegrade(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.PerformanceThreshold.SignalDegrade", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_rxp_signalevel(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.RxPower.SignalLevel", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_rxp_signalevellt(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.RxPower.SignalLevelLowerThreshold", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_rxp_signalevelut(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.RxPower.SignalLevelUpperThreshold", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
		platform_hal_Get_PM_txp_signalevel(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.TxPower.SignalLevel", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_txp_signalevellt(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.TxPower.SignalLevelLowerThreshold", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_Get_PM_txp_signalevelut(paradata);
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.TxPower.SignalLevelUpperThreshold", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                } 
		strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Alias", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,platform_hal_get_opt_alias(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                } 
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.LastChange", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,platform_hal_get_opt_lastchange(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.LowerLayers", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, " ", sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Upstream", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_pm_upstream(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Bias.CurrentBias", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_pm_bais_currentbais(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Temperature.CurrentTemp", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_pm_temp_currentTemp(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Cage", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_Get_pm_cage(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Wavelength.Downstream", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_wavelength_downstream(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Wavelength.Upstream", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_wavelength_upstream(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Bias.HighBias", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_bais_highbais(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Temperature.MaxTemp", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_temp_maxTemp(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Temperature.MinTemp", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_temp_minTemp(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.OperationalState", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_operationalstate(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.ModuleFirmwareVersion", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_Get_pm_modulefirmwareversion(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Voltage.CurrentVoltage", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_Get_pm_voltage_currentvolage(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Voltage.VoltageLevel", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_Get_pm_voltage_currentvolage(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Voltage.MinVoltage", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_voltage_minvoltage(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.PhysicalMedia.1.Voltage.MaxVoltage", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  platform_hal_get_pm_voltage_maxvoltage(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

	}
    
return TRUE;
}


bool GponHal_X_RDK_ONT_Gtc(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        // printf("\nGponHal_X_RDK_ONT_Gtc: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
        if( strstr(param_request.name, "Device.X_RDK_ONT.Gtc."))
        {
 
		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.CorrectedFecBytes", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_correctedfecbytes(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.CorrectedFecCodeWords", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_correctedfeccodewords() , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.UnCorrectedFecCodeWords", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_uncorrectedfeccodewords() , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.GtcTotalFecCodeWords", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_totalfeccodewords(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.GtcHecErrorCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_hecerrorcount(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.PSBdHecErrors", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_psbdhecerrors(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.FrameHecErrors", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_framehecerrors(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Gtc.FramesLost", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gtc_framelost(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

	}
    	return TRUE;
}


bool GponHal_X_RDK_ONT_Ploam(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        // printf("\nGponHal_X_RDK_ONT_Ploam: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
	
	if( strstr(param_request.name, "Device.X_RDK_ONT.Ploam."))
        {
		// Ploam data models
		memset(paradata, 0, 256);
		platform_hal_get_ploam_onuid(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.OnuId", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_vendorid(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.VendorId", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_serialnumber(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.SerialNumber", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_registrationstate(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.RegistrationState", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_activationcounter(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.ActivationCounter", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.TxMessageCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_ploam_txmessagecount(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.RxMessageCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_ploam_rxmessagecount(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

#if !defined(WAN_MANAGER_UNIFICATION_ENABLED)
		memset(paradata, 0, 256);
		platform_hal_get_ploam_registrationtimers_TO1(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.RegistrationTimers.TO1", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_registrationtimers_TO2(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.RegistrationTimers.TO2", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
#endif

		memset(paradata, 0, 256);
		platform_hal_get_ploam_registrationtimers_TO1(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.TO1Timer", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_ploam_registrationtimers_TO2(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.TO2Timer", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		strlcpy(param_response.name, "Device.X_RDK_ONT.Ploam.MicErrors", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_ploam_micerrors(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

	}
    	return TRUE;
}


bool  GponHal_X_RDK_ONT_Omci(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        // printf("\nGponHal_X_RDK_ONT_Omci: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
        if( strstr(param_request.name, "Device.X_RDK_ONT.Omci."))
        {

		// omci data models
		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.RxBaseLineMessageCountValid", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_rxbaselinemessagecountvalid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.RxExtendedMessageCountValid", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_rxextendedmessagecountvalid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.MicErrors", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_micerrors(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.BaselineMessageCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_rxbaselinemessagecountvalid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.ExtendedMessageCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_rxextendedmessagecountvalid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		strlcpy(param_response.name, "Device.X_RDK_ONT.Omci.MessageCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_omci_messagecount(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
	}
	return TRUE;
}

// bool GponHal_X_RDK_ONT_PhysicalMedia(hal_param_t param_request, json_object *jreply)

bool GponHal_X_RDK_ONT_Gem(hal_param_t param_request, json_object *jreply)
{
	hal_param_t param_response;
    	char csv[32] = {'\0'};
    	int iret = RETURN_ERR, iterations=1, isum=0;
   	char snpbuf[64]; 

        // printf("\nGponHal_X_RDK_ONT_Gem: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
        if( strstr(param_request.name, "Device.X_RDK_ONT.Gem."))
        {
		memset(paradata, 0, 256);
		platform_hal_get_gem_entrycount(paradata);
		strlcpy(param_response.name, "Device.X_RDK_ONT.Gem.EntryCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		// iret=execute("omci -c 'cf ethflow gem' | sed -n '/EthernetFlow: (US)/,/EthernetFlow: (DS)/p' | grep 'veip' | awk 'END { print NR }'", csv);
		iret=execute("cat /proc/trex/gpon/xgem | sed -n '/us total:/q;p' | awk '{print $4}' | awk 'END { print NR }'", csv);
		if(RETURN_OK == iret)
		{
			sscanf(csv, "%d", &isum);
		}
		printf("do: gem isum=%d, iterations=%d\n", isum, iterations);

	do{
		snprintf(snpbuf, 32, "Device.X_RDK_ONT.Gem.%d", iterations);
	
		memset(paradata, 0, 256);
		platform_hal_get_gem_portid(paradata, iterations);	
		snprintf(param_response.name, sizeof(param_response.name), "%s.PortId", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_traffctype(paradata, iterations);	
		//strlcpy(param_response.name, "Device.X_RDK_ONT.Gem.1.TrafficType", sizeof(param_response.name));
		snprintf(param_response.name, sizeof(param_response.name), "%s.TrafficType", snpbuf);
		printf("param_response.name=%s\n", param_response.name);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_transmittedframes(paradata, iterations);
		snprintf(param_response.name, sizeof(param_response.name), "%s.TransmittedFrames", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_receivedframes(paradata, iterations);
		snprintf(param_response.name, sizeof(param_response.name), "%s.ReceivedFrames", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_allocid(paradata, iterations);
		snprintf(param_response.name, sizeof(param_response.name), "%s.Alloc-id", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_directions(paradata, iterations);	
		snprintf(param_response.name, sizeof(param_response.name), "%s.Direction", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_framehecerrors(paradata, iterations);	
		snprintf(param_response.name, sizeof(param_response.name), "%s.FrameHecErrors", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_frameslost(paradata, iterations);	
		snprintf(param_response.name, sizeof(param_response.name), "%s.FramesLost", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		memset(paradata, 0, 256);
		platform_hal_get_gem_ethernetflow_egress_tagged(paradata, iterations, isum);
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.Tagged", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value,  paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.C-VLAN.Vid", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_cvlan_vid(iterations, isum ) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.C-VLAN.Pcp", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_cvlan_pcp(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.C-VLAN.Dei", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_cvlan_dei(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.S-VLAN.Vid", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_svlan_vid(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.S-VLAN.Pcp", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_svlan_pcp(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.S-VLAN.Dei", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_egress_svlan_dei(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.Tagged", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_tagged(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.C-VLAN.Vid", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_cvlan_vid(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.C-VLAN.Pcp", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_cvlan_pcp(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.C-VLAN.Dei", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_cvlan_dei(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.S-VLAN.Vid", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_svlan_vid(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.S-VLAN.Pcp", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_svlan_pcp(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
    
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.S-VLAN.Dei", snpbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_gem_ethernetflow_ingress_svlan_dei(iterations, isum) , sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

	    if (isum <= 0) break;
	    iterations++;
	} while (iterations <= isum );

// LOGINFO("[%s] json reply msg = %s \n", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

	} 
    	return TRUE;
}


bool GponHal_X_RDK_ONT_Veip(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;
        char csv[32] = {'\0'};
        int iret = RETURN_ERR, iterations=1, isum=0;
        char veipbuf[64];

        // printf("\nGponHal_X_RDK_ONT_Veip: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);

	if( strstr(param_request.name, "Device.X_RDK_ONT.Veip."))
        {

		iret=execute("omci -c 'cf ethflow veip_egress' | sed -ne '/EthernetFlow.Egress/,$ p' | awk {'print $8'} | awk 'NF > 0' | awk 'END { print NR }'", csv);
                if(RETURN_OK == iret)
                {
                        sscanf(csv, "%d", &isum);
			isum-=2;
			//if(isum>2) isum=2;
                }
                printf("veip: do: isum=%d, iterations=%d\n", isum, iterations);

	do{
                snprintf(veipbuf, 32, "Device.X_RDK_ONT.Veip.%d", iterations);

		// Veip data models
		snprintf(param_response.name, sizeof(param_response.name), "%s.MeId", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_meid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.ManagedEntityId", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_meid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.AdministrativeState", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_administrativestate(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.OperationalState", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_operationalstate(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

		snprintf(param_response.name, sizeof(param_response.name), "%s.InterDomainName", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_interdomainname(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.InterfaceName", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_interfacename(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.Tagged", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egresstagged(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.C-VLAN", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egresscvlan(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.S-VLAN", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egresscslan(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.Q-VLAN.Vid", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egress_qvlan_vid(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.Q-VLAN.Pcp", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egress_qvlan_pcp(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Egress.Q-VLAN.Dei", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_egress_qvlan_dei(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.Tagged", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_tagged(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.C-VLAN", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_cvlan(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.S-VLAN", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_svlan(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.Q-VLAN.Vid", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_qvlan_vid(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.Q-VLAN.Pcp", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_qvlan_pcp(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		snprintf(param_response.name, sizeof(param_response.name), "%s.EthernetFlow.Ingress.Q-VLAN.Dei", veipbuf);
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_ethernetflow_ingress_qvlan_dei(iterations), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
		strlcpy(param_response.name, "Device.X_RDK_ONT.Veip.EntryCount", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_veip_entrycount(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
   
            if (isum <= 0) break;
            iterations++;
        } while (iterations <= isum );

// LOGINFO("[%s] json reply msg = %s \n", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));
	}
    	return TRUE;
}


bool GponHal_X_RDK_ONT_TR69(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        // printf("\nGponHal_X_RDK_ONT_TR069: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);
        if( strstr(param_request.name, "Device.X_RDK_ONT.TR69."))
        {
                strlcpy(param_response.name, "Device.X_RDK_ONT.TR69.url", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_tr69_url(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.TR69.AssociatedTag", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_tr69_associatedtag(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }

                strlcpy(param_response.name, "Device.X_RDK_ONT.TR69.MeId", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, platform_hal_get_tr69_meid(), sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
	}
    	return TRUE;
}

//LGI - ONT
bool GponHal_X_LGI_COM_ONT(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        if( strstr(param_request.name, "Device.X_LGI-COM_ONT."))
        {
		memset(paradata, 0, 256);
                platform_hal_get_ont_encryptionstatus(paradata);
                strlcpy(param_response.name, "Device.X_LGI-COM_ONT.EncryptionStatus", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                return RETURN_ERR;
                }
		memset(paradata, 0, 256);
                platform_hal_get_ont_status(paradata);
                strlcpy(param_response.name, "Device.X_LGI-COM_ONT.Status", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                return RETURN_ERR;
                }		
		memset(paradata, 0, 256);
                platform_hal_Get_PM_ponmode(paradata);
                strlcpy(param_response.name, "Device.X_LGI-COM_ONT.Mode", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
		memset(paradata, 0, 256);
                platform_hal_Get_ont_standards(paradata);
                strlcpy(param_response.name, "Device.X_LGI-COM_ONT.StandardCompliance", sizeof(param_response.name));
                param_response.type = PARAM_STRING;
                strlcpy(param_response.value, paradata, sizeof(param_response.value));
                if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
                {
                        return RETURN_ERR;
                }
        }
        return TRUE;
}

bool GponHal_Optical_Interface(hal_param_t param_request, json_object *jreply)
{
    hal_param_t param_response;

    if (strstr(param_request.name, "Device.Optical.Interface."))
    {
        strlcpy(param_response.name, "Device.Optical.Interface.1.Enable", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_enable(), sizeof(param_response.value));
        if (json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
            return RETURN_ERR;
        }
	memset(paradata, 0, 256);
        platform_hal_get_opt_status(paradata); 
        strlcpy(param_response.name, "Device.Optical.Interface.1.Status", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Alias", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, platform_hal_get_opt_alias(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Name", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, platform_hal_get_opt_alias(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }   
        strlcpy(param_response.name, "Device.Optical.Interface.1.LastChange", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, platform_hal_get_opt_lastchange(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.LowerLayers", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value," ", sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Upstream", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,"TRUE", sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        memset(paradata, 0, 256);
        platform_hal_Get_PM_rxp_signalevellt(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.LowerOpticalThreshold", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        memset(paradata, 0, 256);
        platform_hal_Get_PM_rxp_signalevelut(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.UpperOpticalThreshold", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        memset(paradata, 0, 256);
        platform_hal_Get_PM_txp_signalevellt(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.LowerTransmitPowerThreshold", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        memset(paradata, 0, 256);
        platform_hal_Get_PM_txp_signalevelut(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.UpperTransmitPowerThreshold", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.X_LGI-COM_TransceiverTemp", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value, platform_hal_get_pm_temp_currentTemp(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.X_LGI-COM_TransceiverVoltage", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_Get_pm_voltage_currentvolage(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.X_LGI-COM_LaserBiasCurrent", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_pm_bais_currentbais(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        memset(paradata, 0, 256);
        platform_hal_get_optical_transmitlevel(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.TransmitOpticalLevel", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {  
           return RETURN_ERR;
        }  
        memset(paradata, 0, 256);
        platform_hal_get_optical_signallevel(paradata);
        strlcpy(param_response.name, "Device.Optical.Interface.1.OpticalSignalLevel", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,paradata, sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.BytesSent", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_statsbytes() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.BytesReceived", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_statsbytesreceived() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.PacketsSent", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_statspackets() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.PacketsReceived", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_statspacketsreceived() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.ErrorsSent", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_statserrors() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.ErrorsReceived", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_discardpackets(), sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
           return RETURN_ERR;
        }
        strlcpy(param_response.name, "Device.Optical.Interface.1.Stats.DiscardPacketsSent", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_discard() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
        strlcpy(param_response.name, " Device.Optical.Interface.1.Stats.DiscardPacketsReceived", sizeof(param_response.name));
        param_response.type = PARAM_STRING;
        strlcpy(param_response.value,platform_hal_get_opt_discardpackets() , sizeof(param_response.value));
        if( json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
        {
          return RETURN_ERR;
        }
}
    return TRUE;
}

bool GponHal_DeviceInfo_OnuMac(hal_param_t param_request, json_object *jreply)
{

    hal_param_t param_response;

    if (strcmp(param_request.name, "Device.DeviceInfo.X_LGI-COM_ONU_MAC") == 0) {
    strlcpy(param_response.name, "Device.DeviceInfo.X_LGI-COM_ONU_MAC", sizeof(param_response.name));
    param_response.type = PARAM_STRING;
    strlcpy(param_response.value, platform_hal_get_onu_mac_address(), sizeof(param_response.value));
    if (json_hal_add_param(jreply, GET_RESPONSE_MESSAGE, &param_response) != RETURN_OK)
    {
        return RETURN_ERR;
    }
    }

    return TRUE;
}

int GponHal_getparam_lowerlayer( hal_param_t paramdata, json_object *jreply)
{
	if(strstr(paramdata.name, "Device.X_RDK_ONT.PhysicalMedia")!= NULL)
	{
		GponHal_X_RDK_ONT_PhysicalMedia(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.Gtc")!= NULL)
	{
		GponHal_X_RDK_ONT_Gtc(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.Ploam")!= NULL)
	{
		GponHal_X_RDK_ONT_Ploam(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.Omci")!= NULL)
	{
		GponHal_X_RDK_ONT_Omci(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.Gem")!= NULL)
	{
		GponHal_X_RDK_ONT_Gem(paramdata, jreply);
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.Veip")!= NULL)
	{
		GponHal_X_RDK_ONT_Veip(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_RDK_ONT.TR69")!= NULL)
	{
		GponHal_X_RDK_ONT_TR69(paramdata, jreply);	
	}
	else if(strstr(paramdata.name, "Device.X_LGI-COM_ONT")!= NULL)
        {
                GponHal_X_LGI_COM_ONT(paramdata, jreply);
        }
	else if(strstr(paramdata.name, "Device.Optical")!= NULL)
        {
                GponHal_Optical_Interface(paramdata, jreply);
        }
	else if(strstr(paramdata.name, "Device.DeviceInfo.X_LGI-COM_ONU_MAC")!= NULL)
        {
                GponHal_DeviceInfo_OnuMac(paramdata, jreply);
        }
	else 
	{
		printf("\nElse: Displaying information\n");
        	printf("Name: %s", paramdata.name);
        	printf("\nValue: %d", paramdata.value);
	        printf("\ntype: %d", paramdata.type);	
	}
}

bool GponHal_X_RDK_ONT_SetParamPhysicalMedia(hal_param_t param_request, json_object *jreply)
{
        hal_param_t param_response;

        printf("\nGponHal_X_RDK_ONT_SetParamPhysicalMedia: param_request.name=%s, param_request.value=%s, param_request.type=%s\n", param_request.name, param_request.value, param_request.type);


}

int GponHal_setparam_lowerlayer( hal_param_t paramdata, json_object *jreply)
{
        if(strstr(paramdata.name, "Device.X_RDK_ONT.PhysicalMedia")!= NULL)
        {
                GponHal_X_RDK_ONT_SetParamPhysicalMedia(paramdata, jreply);
        }
        else
        {
                printf("\nsetparam: Displaying information\n");
                printf("Name: %s", paramdata.name);
                printf("\nValue: %d", paramdata.value);
                printf("\ntype: %d", paramdata.type);
        }
}
