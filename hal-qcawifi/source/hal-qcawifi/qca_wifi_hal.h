/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * Licensed under the Apache License, Version 2.0
 */

#ifndef _QCAHAL_H
#define _QCAHAL_H

#define MAX_MLD_LINK 3
#define MAX_MLD_COUNT 40
#define MAX_SLO_VAP_IDX 24
#define MAC_ADDR_LEN 18
#define MAX_SSID_LEN 64
#define MLO_INVALID_LINK_ID 255

// Callback to move from 11AX to 11BE
typedef int (*wifi_singleWiPhyEn_initialize_t)();
typedef int (*wifi_singleWiPhyEn_destroy_t)(int radioIndex);
typedef int (*wifi_singleWiPhyEn_create_t)(int radioIndex);
typedef int (*wifi_singleWiPhyEn_configure_t)(int radioIndex);

// Callback to move from 11BE to 11AX
typedef int (*wifi_singleWiPhyDis_destroy_t)(int radioIndex);
typedef int (*wifi_singleWiPhyDis_create_t)(int radioIndex);
typedef int (*wifi_singleWiPhyDis_configure_t)(int radioIndex);

// Active MLD link interface
typedef struct {
    int mld_devIdx;
    char mld_mac[MAC_ADDR_LEN];
    char mld_ssid[MAX_SSID_LEN];
    int vapIndex[MAX_MLD_LINK];
} _mld_info_t;

// Default operations
typedef struct {
    wifi_singleWiPhyEn_initialize_t initializeHandle_EN;
    wifi_singleWiPhyEn_destroy_t destroyHandle_EN;
    wifi_singleWiPhyEn_create_t createHandle_EN;
    wifi_singleWiPhyEn_configure_t configureHandle_EN;
} _wifi_singlewiPhy_Handles_enable_t;

typedef struct {
    wifi_singleWiPhyDis_destroy_t destroyHandle_Dis;
    wifi_singleWiPhyDis_create_t createHandle_Dis;
    wifi_singleWiPhyDis_configure_t configureHandle_Dis;
} _wifi_singlewiPhy_Handles_disable_t;

typedef struct {
    _wifi_singlewiPhy_Handles_enable_t handleEn;
    _wifi_singlewiPhy_Handles_disable_t handleDis;
    _mld_info_t mldInfo[MAX_MLD_COUNT];
} _wifi_singleWiPhy_t;

extern _wifi_singleWiPhy_t g_wifi_singleWiPhy;

// Declarations of callback functions
int _singleWiPhyEn_initializeCallback();
int _singleWiPhyEn_destroyCallback(int radioIndex);
int _singleWiPhyEn_createCallback(int radioIndex);
int _singleWiPhyEn_configureCallback(int radioIndex);

int _singleWiPhyDis_destroyCallback(int radioIndex);
int _singleWiPhyDis_createCallback(int radioIndex);
int _singleWiPhyDis_configureCallback(int radioIndex);

extern _wifi_singlewiPhy_Handles_enable_t g_singleWiPhyEndata_t;
extern _wifi_singlewiPhy_Handles_disable_t g_singleWiPhyDisdata_t;

// Helper APIs
int qca_GetMldLink(int apIndex);

#endif
