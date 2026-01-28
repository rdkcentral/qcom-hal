/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2020 RDK Management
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
   Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.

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

/**
 * Json RPC test server application.
 */

#include <stdio.h>
#include "json_hal_server.h"
#include <pthread.h>
#include <sys/time.h>
#include <sys/select.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include "json_rpc_common.h"
#include "gpon_json_hal_server.h"

#define DSL_LINK_EVENT "Device.DSL.Line.1.LinkStatus"
#define ETH_LINK_EVENT "Device.Ethernet.Interface.1.LinkStatus"
#define LINK_UP "Up"
#define LINK_DOWN "Down"

bool evt_thread_started = FALSE;
int evt_subs_index = -1;
char schemaPath[256] = {'\0'};
char halparadata[256] = {'\0'};
char *halparadata_ptr;
// int rxpwr_sllt=0;
// int rxpwr_slut=0;

//static DML_PHY_MEDIA* gponPhyMedia = NULL;
/**
 * @brief global list to store event susbscriptions.
 */
static hal_subscribe_event_request_t gsubs_event_list[64];

/**
 * Thread - Simulate event dispatch in specific intervals.
 */
static void *rpc_event_dispatch_thread(void *paramPtr);

/**
 * RPC callback handler - RPC method registered with Server for `setParameters` action.
 */
static int setparam_rpc_cb(const json_object *inJson, int param_count, json_object *jreply);

/**
 * RPC callback handler - RPC method registered with Server for `getParameters` action.
 */
static int getparam_rpc_cb(const json_object *inJson, int param_count, json_object *jreply);

/**
 * RPC callback handler - Event subsctiption.
 */
static int subs_event_cb(const json_object *inJson, int param_count, json_object *jreply);

/**
 * RPC callback handler - RPC method registered with Server for `deleteObject` action.
 */
static int deleteobj_rpc_cb(const json_object *inJson, int param_count, json_object *jreply);


/**
 * Signal handler.
 * Do cleanup and exit.
 */
static void sig_handler(int signo)
{
    if (signo == SIGUSR1 || signo == SIGKILL || signo == SIGINT)
    {
        int rc = RETURN_OK;
        rc = json_hal_server_terminate();
        assert(rc == RETURN_OK);
        LOGINFO("Cleanup done, exiting \n");
        exit(0);
    }
}

void hal_get_pm_index(char* ParamName, int* index, char* ptrval)
{
    sscanf(ParamName,"Device.X_RDK_ONT.PhysicalMedia.%d.%s", index, ptrval);
}

void hal_get_gem_index(char* ParamName, int* index, char* ptrval)
{
#if defined(WAN_MANAGER_UNIFICATION_ENABLED)
    sscanf(ParamName,"Device.X_RDK_ONT.Gem.%d.%s", index, ptrval);
#else
    sscanf(ParamName,"Device.X_RDK_ONT.Gem.%d.%s", index, ptrval);
#endif
}

void hal_get_veip_index(char* ParamName, int* index, char* ptrval)
{
    sscanf(ParamName,"Device.X_RDK_ONT.Veip.%d.%s", index, ptrval);
}


/**
 * Start event dispatch thread.
 */
static int start_event_dispatch_thread()
{
    int rc;
    pthread_t socket_thread;
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
    rc = pthread_create(&socket_thread, &attributes, rpc_event_dispatch_thread, NULL);
    pthread_attr_destroy(&attributes);
    evt_thread_started = TRUE;
    return rc;
}

/**
 * Event Dispatching thread,
 * Thread creates an event message and sending every 30 seconds
 */
static void *rpc_event_dispatch_thread(void *paramPtr)
{
    int hal_index = 0;
    char dmname[64];

    pthread_detach(pthread_self());
    while (1)
    {
        /**
         * Here we are demonstrating multiple events simultaneously to client.
         * Client should able to get both pf these link events.
         */
        for (int i = 0; i < evt_subs_index; ++i)
        {
            if (strcmp(gsubs_event_list[i].name, DSL_LINK_EVENT) == 0)
            {
                json_hal_server_publish_event(DSL_LINK_EVENT, LINK_UP);
            }
            else if (strcmp(gsubs_event_list[i].name, ETH_LINK_EVENT) == 0)
            {
                json_hal_server_publish_event(ETH_LINK_EVENT, LINK_DOWN);
            }
            else if( strstr(gsubs_event_list[i].name, "Device.X_RDK_ONT.PhysicalMedia"))
            {
                hal_get_pm_index(gsubs_event_list[i].name, &hal_index, dmname);
                printf("rpc_event_dispatch_thread: hal_get_pm_index: dmname=%s, hal_index=%d\n", dmname, hal_index);
                if (strcmp(dmname, "Status") == 0)
                {
                    platform_hal_Get_PM_status(halparadata);
                    json_hal_server_publish_event(gsubs_event_list[i].name, halparadata);
                }
                else if (strcmp(dmname, "Alarm") == 0)
                {
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.RDI", "INACTIVE");
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.PEE", "INACTIVE");
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.MIS", "INACTIVE");
                    platform_hal_Get_PM_alam_los(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LOS", halparadata);
                    platform_hal_Get_PM_alam_lof(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LOF", halparadata);
                    platform_hal_Get_PM_alam_dact(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.DACT", halparadata);
                    platform_hal_Get_PM_alam_dis(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.DIS", halparadata);
                    platform_hal_Get_PM_alam_mem(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.MEM", halparadata);
                    platform_hal_Get_PM_alam_suf(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SUF", halparadata);
                    platform_hal_Get_PM_alam_sf(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SF", halparadata);
                    platform_hal_Get_PM_alam_sd(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.SD", halparadata);
                    platform_hal_Get_PM_alam_lcdg(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LCDG", halparadata);
                    platform_hal_Get_PM_alam_tf(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.TF", halparadata);
                    platform_hal_Get_PM_alam_lods(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.LODS", halparadata);
                    platform_hal_Get_PM_alam_rogue(halparadata);
                    json_hal_server_publish_event("Device.X_RDK_ONT.PhysicalMedia.1.Alarm.ROGUE", halparadata);
                }
            }
            else if( strstr(gsubs_event_list[i].name, "Device.X_RDK_ONT.Ploam"))
            {
                printf("thread ploam: Device.X_RDK_ONT.Ploam: \n");
                if (strcmp(gsubs_event_list[i].name, "Device.X_RDK_ONT.Ploam.RegistrationState") == 0)
                {
                    platform_hal_get_ploam_registrationstate(halparadata);
                    json_hal_server_publish_event(gsubs_event_list[i].name, halparadata);
                }
            }
            else if( strstr(gsubs_event_list[i].name, "Device.X_RDK_ONT.Veip."))
            {
                hal_get_veip_index(gsubs_event_list[i].name, &hal_index, dmname);
                printf("rpc_event_dispatch_thread: hal_get_veip_index: dmname=%s, hal_index=%d\n", dmname, hal_index);
                if (strcmp(dmname, "AdministrativeState") == 0)
                {
                    halparadata_ptr=platform_hal_get_veip_administrativestate();
                    json_hal_server_publish_event(gsubs_event_list[i].name, halparadata_ptr);
                }
                else if (strcmp(dmname, "OperationalState") == 0)
                {
                    halparadata_ptr=platform_hal_get_veip_operationalstate();
                    json_hal_server_publish_event(gsubs_event_list[i].name, halparadata_ptr);
                }
            }
        } // for loop
        /** Wait for sometime for sending the next set of events. */
        sleep(30);
    }

    return NULL;
}

int main(int argc, char **argv)
{

    if (argc != 2)
    {
        LOGINFO("Usage: test_json_rpc_srv <configuration file> \n");
        exit(0);
    }
    int rc = RETURN_ERR;
    int returnStatus  = RETURN_ERR;
    /**
     * RPC Server Initialisation.
     * Entry point for the server. Initialise the server software.
     */
    rc = json_hal_server_init(argv[1]);
    assert(rc == RETURN_OK);
    LOGINFO("Test case - Server init successful  \n");

    /**
     *  Register RPC methods and its callback function.
     *  Register all the supported methods and its action callback with rpc server library.
     */
    json_hal_server_register_action_callback("setParameters", setparam_rpc_cb);
    json_hal_server_register_action_callback("getParameters", getparam_rpc_cb);
    json_hal_server_register_action_callback("deleteObject", deleteobj_rpc_cb);
    json_hal_server_register_action_callback("subscribeEvent", subs_event_cb);

    /**
     *  Started the server socket.
     *  Server socket created and listen for the client connections at this point.
     **/
    returnStatus = gponmgrdml_datainit();
    	
    rc = json_hal_server_run();
    assert(rc == RETURN_OK);

    /* Signal Handling. */
    signal(SIGINT, sig_handler);
    signal(SIGKILL, sig_handler);
    signal(SIGUSR1, sig_handler);
    while (1)
    {
        sleep(1);
    }
    return 0;
}

/**
 * RPC callback function. setParameters()
 * This callback invoked when a client request received and it has the action name matched with registered methods.
 **/
static int setparam_rpc_cb(const json_object *jmsg, int param_count, json_object *jreply)
{
    int index = 0;
    char *err;
    char buffer[50]= {'\0'};
    hal_param_t param_request;

    LOGINFO("json_hal_server_test:Rx: [%s] param_count = %d \n", __FUNCTION__, param_count);
    if (jmsg == NULL || jreply == NULL)
    {
        LOGINFO("Invalid memory \n");
        return RETURN_ERR;
    }

    for(index = 0; index <param_count; index++)
    {
        /* Unpack the JSON and polulate the data into request_param object */
        if( json_hal_get_param(jmsg, index, SET_REQUEST_MESSAGE, &param_request) != RETURN_OK)
        {
            return RETURN_ERR;
        }
    	LOGINFO("json_hal_server_test:Rx: [%s] json received request msg:- param.name= %s, param.value=%s, param.type=%d \n", __FUNCTION__, param_request.name, param_request.value, param_request.type);
    
    	/**
         * The param object can be parsed to get the datamodel name, its type and
         * the value to be set.
         */

        /**
         * Once unpacking done, do the platform side actions.
         * Do all the lower layer driver calls.
         */
        // GponHal_setparam_lowerlayer(param_request, jreply);
        if( strstr(param_request.name, "Device.X_RDK_ONT.PhysicalMedia.1."))
        {
	    if( strstr(param_request.name, "Device.X_RDK_ONT.PhysicalMedia.1.RxPower.SignalLevelLowerThreshold"))
            {
        	rxpwr_sllt=strtoul(param_request.value,&err,10);
		snprintf(buffer, 32, "echo %lu > /rxpwr_sllt", rxpwr_sllt);
		system(buffer);
    		LOGINFO("json_hal_server_test:Rx: SignalLevelLowerThreshold: name= %s, param.value=%s, param.type=%d rxpwr_sllt=%d rxpwr_sllt_sting=%s\n", param_request.name, param_request.value, param_request.type, rxpwr_sllt, buffer);
            }
	    else if( strstr(param_request.name, "Device.X_RDK_ONT.PhysicalMedia.1.RxPower.SignalLevelUpperThreshold"))
            {
        	rxpwr_slut=strtoul(param_request.value,&err,10);
		snprintf(buffer, 32, "echo %lu > /rxpwr_slut", rxpwr_slut);
		system(buffer);
    		LOGINFO("json_hal_server_test:Rx: SignalLevelUpperThreshold: name= %s, param.value=%s, param.type=%d rxpwr_slut=%d, rxpwr_slutstring=%s\n", param_request.name, param_request.value, param_request.type, rxpwr_slut, buffer);
            }
        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.Veip.1."))
        {
            LOGINFO("json_hal_server_test:Rx:6 [%s] param_count = %d \n", __FUNCTION__, param_count);
		
        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.Gem.1."))
        {
            LOGINFO("json_hal_server_test:Rx:7 [%s] param_count = %d \n", __FUNCTION__, param_count);

        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.Gtc."))
        {
            LOGINFO("json_hal_server_test:Rx:8 [%s] param_count = %d \n", __FUNCTION__, param_count);

        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.Ploam."))
        {
            LOGINFO("json_hal_server_test:Rx:9 [%s] param_count = %d \n", __FUNCTION__, param_count);

        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.Omci."))
        {
            LOGINFO("json_hal_server_test:Rx:10 [%s] param_count = %d \n", __FUNCTION__, param_count);

        }
        else if( strstr(param_request.name, "Device.X_RDK_ONT.TR69."))
        {
            LOGINFO("json_hal_server_test:Rx:11 [%s] param_count = %d \n", __FUNCTION__, param_count);

        } 

        /*
         * Response back with success/failure.
         * Pack the json response and reply back.
         */
        if (json_hal_add_result_status(jreply, RESULT_SUCCESS) != RETURN_OK)
        {
             return RETURN_ERR;
        }
    }

    LOGINFO("json_hal_server_test:[%s] json reply msg = %s \n", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));
    return RETURN_OK;
}

static int getparam_rpc_cb(const json_object *jmsg, int param_count, json_object *jreply)
{
    int index = 0;
    hal_param_t param_request;
    hal_param_t param_response;

    if (jmsg == NULL || jreply == NULL)
    {
        LOGINFO("Invalid memory \n");
        return RETURN_ERR;
    }
    
    for(index = 0; index <param_count; index++)
    {
        /* Unpack the JSON and polulate the data into request_param object */
      if( json_hal_get_param(jmsg, index, GET_REQUEST_MESSAGE, &param_request) != RETURN_OK)
        {
            return RETURN_ERR;
        }
        /**
         * Once unpacking done, do the platform side actions.
         * Do all the lower layer driver calls.
        */
	GponHal_getparam_lowerlayer(param_request, jreply);

    }

    // LOGINFO("[%s] json reply msg = %s \n", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));
    return RETURN_OK;
}


/**
 * RPC callback function. deleteObj callback method.
 * This callback invoked when a client request received and it has the action name matched with registered methods.
 **/
static int deleteobj_rpc_cb(const json_object *jmsg, int param_count, json_object *jreply)
{
    int index = 0;
    hal_param_t param;

    if (jmsg == NULL || jreply == NULL)
    {
        LOGINFO("Invalid memory \n");
        return RETURN_ERR;
    }

    for(index = 0; index <param_count; index++)
    {
        /* Unpack the JSON and polulate the data into request_param object */
        if( json_hal_get_param(jmsg, index, DELETE_REQUEST_MESSAGE, &param) != RETURN_OK)
        {
            return RETURN_ERR;
        }

        /**
         * Once unpacking done, do the platform side actions.
         * Do all the lower layer driver calls. The param object 
         * can be parsed to get the name of the object to be deleted
        */

        /*
         * Response back with success/failure.
         * Pack the json response and reply back.
         */
        if (json_hal_add_result_status(jreply, RESULT_SUCCESS) != RETURN_OK)
        {
            return RETURN_ERR;
        }
    }

    LOGINFO("json_hal_server_test:[%s] json reply msg = %s \n", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));
    return RETURN_OK;
}

static int subs_event_cb(const json_object *jmsg, int param_count, json_object *jreply)
{
    if (jmsg == NULL || jreply == NULL)
    {
        LOGINFO("Invalid memory");
        return RETURN_ERR;
    }

    int ret = RETURN_OK;
    int param_index = 0;
    hal_subscribe_event_request_t param_request;

    memset(&param_request, 0, sizeof(param_request));

    for (param_index = 0; param_index < param_count; param_index++)
    {
        /**
         * Unpack the request parameter and store it into param_request structure.
         */
        if (json_hal_get_subscribe_event_request(jmsg, param_index, &param_request) != RETURN_OK)
        {
            LOGINFO("Failed to get subscription data from the server");
            return RETURN_ERR;
        }

        /**
         * Store subscription data into global list.
         */
        evt_subs_index += 1;
        strlcpy(gsubs_event_list[evt_subs_index].name, param_request.name, sizeof(gsubs_event_list[evt_subs_index].name));
        gsubs_event_list[evt_subs_index].type = param_request.type;
        LOGINFO("Subscribed [%s][%d]", gsubs_event_list[evt_subs_index].name, gsubs_event_list[evt_subs_index].type);
    }

    ret = json_hal_add_result_status(jreply, RESULT_SUCCESS);

    LOGINFO("json_hal_server_test: [%s] Replly msg = %s", __FUNCTION__, json_object_to_json_string_ext(jreply, JSON_C_TO_STRING_PRETTY));

    /** 
     * Start a thread to simulate link events to client.
     * Thread needs to start only once.
     */
    if (!evt_thread_started) {
        start_event_dispatch_thread();
    }

    return ret;
}
