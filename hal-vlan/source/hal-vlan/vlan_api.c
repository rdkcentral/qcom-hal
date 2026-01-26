/*
 * Copyright (c) 2023, 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * Licensed under the Apache License, Version 2.0
 */

#include <assert.h>
#include <time.h>
#include <stdarg.h>
#include <sys/stat.h>
//#include <wifi_hal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <err.h>
//#include <stdarg.h>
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
#include "vlan_hal.h"
#include "safec_lib.h"

//#include <wifi_hal.h>


typedef enum {
    t_UCHAR_PTR = 0,
    t_UINT_PTR,
    t_UINT,
    t_UCHAR,
    t_INT_PTR,
    t_INT,
    t_BOOL_PTR,
    t_BOOL,
    t_CHAR_PTR,
    t_U_LONG,
    t_U_LONG_PTR,
} output_type;


typedef struct {
    char *name;
    void (*func)();
    char *usage;
    int args;
    output_type data_type;
    char *func_type;
} api_table;

int (*func_int) ();
char (*func_char) ();
void (*func_void) ();

int add_primary_interfaces(const char *groupName,  const char *ifName,  const char *vlanID);

uint16_t qca_MapBSSType_check (const uint16_t apIndex);

api_table g_table [] = {
    {"qca_MapBSSType_check",qca_MapBSSType_check, "<apindex>", 1, t_UINT, "get"},
    {"vlan_hal_addGroup",vlan_hal_addGroup, "<bridge_name> <vlan_id>", 2, t_CHAR_PTR, "set"},
    {"vlan_hal_delGroup",vlan_hal_delGroup, "<bridge_name>", 1, t_CHAR_PTR, "set"},
    {"vlan_hal_addInterface",vlan_hal_addInterface, "<bridge_name> <ifname> <vlan_id>", 3, t_CHAR_PTR, "set" },
    {"vlan_hal_delInterface",vlan_hal_delInterface, "<bridge_name> <ifname> <vlan_id>", 3, t_CHAR_PTR, "set" },
    {"vlan_hal_printGroup",vlan_hal_printGroup, "<bridge_name>", 1, t_CHAR_PTR, "get"},
    {"vlan_hal_printAllGroup",vlan_hal_printAllGroup, "<null>", 0, t_CHAR_PTR, "get"},
    {"vlan_hal_delete_all_Interfaces",vlan_hal_delete_all_Interfaces, "<bridge_name>", 1, t_CHAR_PTR, "set"},
    {"_is_this_group_available_in_linux_bridge",_is_this_group_available_in_linux_bridge, "<bridge_name>", 1, t_CHAR_PTR, "get" },
    {"_is_this_interface_available_in_given_linux_bridge",_is_this_interface_available_in_given_linux_bridge, "<ifname> <bridge_name> <vlanid>", 3, t_CHAR_PTR, "get"},
    {"add_primary_interfaces",add_primary_interfaces, "<bridge_name> <ifname> <vlan_id>", 3, t_CHAR_PTR, "get"},
};

void usage()
{
    printf("usage : vlan_api <func> <args> \n");
    int i = 0;
    for (i =0; i <  sizeof(g_table)/sizeof(g_table[0]); i++)
        printf("\t%s\t%s\t%d\ttype:%s\n", g_table[i].name, g_table[i].usage, g_table[i].args, g_table[i].func_type);
}

int main(int argc, char *argv[])
{
	char arr[50] = {0};

	if (argc <2) {
		usage();
		return -1;
	}

	printf("argv[0]:%s argv[1]:%s argv[2]:%s argv[3]:%s\n", argv[0], argv[1], argv[2], argv[3]);

	int i =0;
	for (i = 0; i < sizeof(g_table)/sizeof(g_table[0]); i++)
	{
		if (strcmp(argv[1], g_table[i].name) == 0)
		{
			char char_buff[128] = {0};
			unsigned char uchar_buff[128] = {0};
			int apindex = -1;

			api_table *ptr = &g_table[i];
			//printf("func name : %s \n", ptr->name);

			int ret = -1;
				if (strcmp(ptr->func_type, "get") == 0) {
					switch (ptr->args) {
						case 0:
					                switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									ret = func_int();
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
						case 1:
							switch (ptr->data_type) {
								case t_UINT:
									func_int = (int (*)())ptr->func;
									apindex = atoi(argv[2]);
									ret = func_int(apindex);
									printf("return : %d\n", ret);
									break;
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									//atoi(argv[2]);
									ret = func_int(argv[2]);
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
						case 2:
							switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									//rindex = atoi(argv[2]);
									ret = func_int(argv[2], argv[3]);
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
						case 3:
							switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									ret = func_int(argv[2], argv[3], argv[4]);
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
					}

					break;
				}
				else if (strcmp(ptr->func_type, "set") == 0) {
					switch (ptr->args) {
						case 1:
							switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									ret = func_int(argv[2]);
									printf("return : %d\n", ret);
									break;
								default:
									break;
							}
							break;
						case 2:
							switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									//rindex = atoi(argv[2]);
									ret = func_int(argv[2], argv[3]);
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
						case 3:
							switch (ptr->data_type) {
								case t_CHAR_PTR:
									func_int = (int (*)())ptr->func;
									//rindex = atoi(argv[2]);
									ret = func_int(argv[2], argv[3], argv[4]);
									printf("return : %d\n", ret);
									break;
								default :
									break;
							}
							break;
					}
					break;
				}
		}
	}

	return 0;
}


