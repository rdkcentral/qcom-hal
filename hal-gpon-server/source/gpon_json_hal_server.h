/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * Licensed under the Apache License, Version 2.0
 */

#ifndef _JSON_HAL_SRV_LLGPON_H
#define _JSON_HAL_SRV_LLGPON_H

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "json_hal_common.h"

#define CHAR char

long rxpwr_sllt=0;
long rxpwr_slut=0;
int gpon_pm_enable=0;

char retValue[32] = {'\0'};
char paradata[256] = {'\0'};
char svValue[256] = {'\0'};
char snbuf[256];

bool GponHal_X_RDK_ONT_PhysicalMedia(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_Gtc(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_Ploam(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_Omci(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_Gem(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_Veip(hal_param_t param_request, json_object *jreply);
bool GponHal_X_RDK_ONT_TR69(hal_param_t param_request, json_object *jreply);
int GponHal_getparam_lowerlayer( hal_param_t paramdata, json_object *jreply );
int gponmgrdml_datainit(void);

#endif
