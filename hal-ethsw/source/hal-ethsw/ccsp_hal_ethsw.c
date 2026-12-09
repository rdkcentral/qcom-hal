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
#include <linux/ethtool.h>
/**********************************************************************
                    DEFINITIONS
**********************************************************************/

#define CcspHalEthSwTrace(msg)                     printf("%s - ", __FUNCTION__); printf msg;

/* Board name sysinfo file */
#define BOARD_NAME_FILE     "/tmp/sysinfo/board_name"
#define MAX_BOARD_NAME_LEN  256
#define MAX_IFACE_CMD_LEN   128

/*
 * Fields:
 *   board_pattern   - substring to match inside /tmp/sysinfo/board_name
 *   src_prefix      - current interface name prefix  (e.g. "lan")
 *   dst_prefix      - target interface name prefix   (e.g. "eth")
 *   num_ports       - number of consecutive ports to rename
 *   src_start_index - first source port index  (e.g. 1  → "lan1")
 *   dst_start_index - first destination port index (e.g. 0 → "erouter0")
 */
typedef struct {
    const char *board_pattern;
    const char *src_prefix;
    const char *dst_prefix;
    int         num_ports;
    int         src_start_index;
    int         dst_start_index;
} board_iface_map_t;

static const board_iface_map_t g_board_iface_maps[] = {
    /*
     * qcom,ipq5332-ap-mi01.2-qce2204  (Miami + HTT variant):
     *   lan1        ->  erouter0   (WAN — internet uplink)
     *   lan2..lan4  ->  eth2..eth4 (LAN ports added to brlan0)
     *
     * eth0 is the master/uplink port — do NOT rename it.
     * The existing ethagent code that renames eth0->erouter0 is skipped for
     * this board via CcspHalEthSwSkipEth0Rename().
     */
    { "ap-mi01.2-qce2204", "lan", "eth",     4, 1, 1 },  /* lan1..lan4 -> eth1..eth4 */

    /*
     * qcom,ipq5424-rdp464-qce2204 (Marina + HTT variant):
     *   eth1        -> master/uplink netdev, keep as-is
     *   eth0        -> erouter0 by existing IPQ54xx WAN rename flow
     *   lan1..lan4 -> eth2..eth5
     */
    { "ipq5424-rdp464-qce2204", "lan", "eth", 5, 1, 2 },

    /* Sentinel – must be last */
    { NULL, NULL, NULL, 0, 0, 0 }
};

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
#elif (defined(_PLATFORM_IPQ95xx) || defined(_PLATFORM_IPQ96xx)) && !defined(OFW_RDKB)
#define ETH_WAN_IFNAME   "eth5"
#else
#define ETH_WAN_IFNAME   "eth0"
#endif
#if defined(ETH_5_PORTS)
#define EROUTER_INDEX "6"
#else
#define EROUTER_INDEX "5"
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
#if defined(_PLATFORM_IPQ54xx)
#define SWITCH_PORT_INDEX_1 2
#define SWITCH_PORT_INDEX_2 3
#define SWITCH_PORT_INDEX_3 4
#define SWITCH_PORT_INDEX_4 5
#elif defined(_PLATFORM_IPQ53xx)
#define SWITCH_PORT_INDEX_1 1
#define SWITCH_PORT_INDEX_2 2
#define SWITCH_PORT_INDEX_3 3
#define SWITCH_PORT_INDEX_4 4
#endif

static bool ethwan_enabled = 1;

int is_interface_exists(const char *fname);

/**********************************************************************
  BOARD-NAME BASED INTERFACE RENAME
 **********************************************************************/

/**
 * interface_rename - Rename a network interface using SIOCSIFNAME ioctl
 *
 * This is the same mechanism used internally by "ip link set <old> name <new>"
 * but avoids spawning a shell process.  The required headers (sys/ioctl.h,
 * net/if.h) are already included at the top of this file.
 *
 * The interface must be DOWN before it can be renamed.  If it is UP the ioctl
 * returns EBUSY; the caller is responsible for bringing it down first if
 * needed (for LAN ports that are not yet UP at boot time this is not an issue).
 *
 * @old_name : current interface name (e.g. "lan1")
 * @new_name : desired interface name (e.g. "eth1")
 *
 * Returns  0 on success,
 *         -1 on error (errno is set by the failing syscall).
 */
static int interface_rename(const char *old_name, const char *new_name)
{
    struct ifreq ifr;
    int          sock;
    int          ret;
    int          was_up = 0;

    if (!old_name || !new_name) {
        errno = EINVAL;
        return -1;
    }

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        CcspHalEthSwTrace(("interface_rename: socket() failed: %s\n", strerror(errno)));
        return -1;
    }

    /*
     * SIOCSIFNAME requires the interface to be DOWN.
     * Check the current flags and bring it down if needed.
     */
    memset(&ifr, 0, sizeof(ifr));
    strlcpy(ifr.ifr_name, old_name, IFNAMSIZ - 1);
    if (ioctl(sock, SIOCGIFFLAGS, &ifr) == 0 && (ifr.ifr_flags & IFF_UP)) {
        was_up = 1;
        ifr.ifr_flags &= ~IFF_UP;
        if (ioctl(sock, SIOCSIFFLAGS, &ifr) < 0) {
            CcspHalEthSwTrace(("interface_rename: failed to bring %s down: %s\n",
                        old_name, strerror(errno)));
        }
    }

    memset(&ifr, 0, sizeof(ifr));
    strlcpy(ifr.ifr_name,    old_name, IFNAMSIZ - 1);
    strlcpy(ifr.ifr_newname, new_name, IFNAMSIZ - 1);

    ret = ioctl(sock, SIOCSIFNAME, &ifr);
    if (ret < 0) {
        /* ENODEV  – interface does not exist (already renamed or absent) */
        CcspHalEthSwTrace(("interface_rename: ioctl(SIOCSIFNAME, %s -> %s) failed: %s\n",
                    old_name, new_name, strerror(errno)));
        /* Restore UP state on the original name if rename failed */
        if (was_up) {
            memset(&ifr, 0, sizeof(ifr));
            strlcpy(ifr.ifr_name, old_name, IFNAMSIZ - 1);
            ioctl(sock, SIOCGIFFLAGS, &ifr);
            ifr.ifr_flags |= IFF_UP;
            ioctl(sock, SIOCSIFFLAGS, &ifr);
        }
    } else if (was_up) {
        /* Rename succeeded – bring the new interface name back UP */
        memset(&ifr, 0, sizeof(ifr));
        strlcpy(ifr.ifr_name, new_name, IFNAMSIZ - 1);
        ioctl(sock, SIOCGIFFLAGS, &ifr);
        ifr.ifr_flags |= IFF_UP;
        ioctl(sock, SIOCSIFFLAGS, &ifr);
        CcspHalEthSwTrace(("interface_rename: brought %s (was %s) back UP\n",
                    new_name, old_name));
    }

    close(sock);
    return ret;
}

/**
 * CcspHalEthSwGetBoardName - Read the board name from /tmp/sysinfo/board_name
 *
 * @board_name : caller-supplied buffer to receive the null-terminated name
 * @len        : size of @board_name in bytes
 *
 * Returns RETURN_OK on success, RETURN_ERR on failure.
 */
INT CcspHalEthSwGetBoardName(char *board_name, int len)
{
    FILE *fp;
    char *p;

    if (!board_name || len <= 0) {
        CcspHalEthSwTrace(("Invalid arguments\n"));
        return RETURN_ERR;
    }

    fp = fopen(BOARD_NAME_FILE, "r");
    if (!fp) {
        CcspHalEthSwTrace(("Failed to open %s: %s\n", BOARD_NAME_FILE, strerror(errno)));
        return RETURN_ERR;
    }

    memset(board_name, 0, len);
    if (!fgets(board_name, len, fp)) {
        CcspHalEthSwTrace(("Failed to read board name from %s\n", BOARD_NAME_FILE));
        fclose(fp);
        return RETURN_ERR;
    }
    fclose(fp);

    /* Strip trailing newline / carriage-return / spaces */
    p = board_name + strlen(board_name) - 1;
    while (p >= board_name && (*p == '\n' || *p == '\r' || *p == ' '))
        *p-- = '\0';

    CcspHalEthSwTrace(("Board name: %s\n", board_name));
    return RETURN_OK;
}

/**
 * CcspHalEthSwConfigureQce2204LanPorts - Ensure qce2204 LAN netdevs are
 *                                        usable after late rename.
 *
 * On Miami + HTT the lan2..lan4 DSA ports are renamed to eth2..eth4 by this
 * HAL.  During reboot, utopia/service_lan can run before those renamed netdevs
 * exist and logs "interface eth2 does not exist", so the ports are left DOWN
 * and are not enslaved to brlan0.  Repair that here after rename.
 */
static void CcspHalEthSwConfigureQce2204LanPorts(const char *board_name)
{
#if defined(_PLATFORM_IPQ53xx)
    const char *lan_ports[] = { "eth2", "eth3", "eth4" };
    char path[ETHSW_PATHSIZE] = {0};
    char command[ETHSW_BUF_SIZE] = {0};
    int i;

    if ((board_name == NULL) || !strstr(board_name, "qce2204"))
        return;

    for (i = 0; !is_interface_exists("/sys/class/net/brlan0") && (i < 10); i++)
    {
        CcspHalEthSwTrace(("qce2204: waiting for brlan0 before LAN bridge repair\n"));
        sleep(1);
    }

    if (!is_interface_exists("/sys/class/net/brlan0"))
    {
        CcspHalEthSwTrace(("qce2204: brlan0 not ready, skipping LAN bridge repair\n"));
        return;
    }

    for (i = 0; i < (int)(sizeof(lan_ports) / sizeof(lan_ports[0])); i++)
    {
        snprintf(path, sizeof(path), "/sys/class/net/%s", lan_ports[i]);
        if (!is_interface_exists(path))
        {
            CcspHalEthSwTrace(("qce2204: %s not present, cannot add to brlan0\n", lan_ports[i]));
            continue;
        }

        /*
         * Prefer iproute2 bridge enslaving. Keep brctl fallback for images
         * where bridge-utils is still used by platform scripts.
         */
        snprintf(command, sizeof(command),
                "ip link set %s down 2>/dev/null; "
                "ip link set %s master brlan0 2>/dev/null || brctl addif brlan0 %s 2>/dev/null; "
                "ip link set %s up 2>/dev/null",
                lan_ports[i], lan_ports[i], lan_ports[i], lan_ports[i]);
        system(command);

        CcspHalEthSwTrace(("qce2204: ensured %s is UP and attached to brlan0\n", lan_ports[i]));
    }
#else
    (void)board_name;
#endif
}

/**
 * CcspHalEthSwRenameInterfaces - Rename Ethernet interfaces based on board name
 *
 * Reads /tmp/sysinfo/board_name and applies every matching entry in
 * g_board_iface_maps[] using interface_rename() (ioctl SIOCSIFNAME).
 * Multiple entries with the same board_pattern are all applied, which
 * allows the WAN port and LAN ports to be renamed independently.
 *
 * This function is idempotent: if the source interface does not exist
 * (already renamed or absent) interface_rename() returns ENODEV and the
 * loop continues; the function still returns RETURN_OK.
 *
 * Returns RETURN_OK always (rename failures are non-fatal and logged only).
 */
INT CcspHalEthSwRenameInterfaces(void)
{
    char board_name[MAX_BOARD_NAME_LEN] = {0};
    char src_ifname[IFNAMSIZ]           = {0};
    char dst_ifname[IFNAMSIZ]           = {0};
    int  i, j;
    int  matched = 0;

    if (CcspHalEthSwGetBoardName(board_name, sizeof(board_name)) != RETURN_OK) {
        /*
         * During early boot /tmp/sysinfo/board_name may not be ready yet.
         * qce2204 exposes lanX netdevs before rename, so use lan1..lan4
         * as a safe runtime fallback and still apply the qce2204 rename map.
         */
        if (is_interface_exists("/sys/class/net/lan1") ||
                is_interface_exists("/sys/class/net/lan2") ||
                is_interface_exists("/sys/class/net/lan3") ||
                is_interface_exists("/sys/class/net/lan4")) {
#if defined(_PLATFORM_IPQ54xx)
            snprintf(board_name, sizeof(board_name), "%s", "ipq5424-rdp464-qce2204-runtime-fallback");
#else
            snprintf(board_name, sizeof(board_name), "%s", "ap-mi01.2-qce2204-runtime-fallback");
#endif
            CcspHalEthSwTrace(("Board name unavailable, using qce2204 runtime fallback for interface rename\n"));
        } else {
            CcspHalEthSwTrace(("Failed to get board name – skipping interface rename\n"));
            return RETURN_OK;   /* non-fatal */
        }
    }

    CcspHalEthSwTrace(("Checking interface rename for board: %s\n", board_name));

    for (i = 0; g_board_iface_maps[i].board_pattern != NULL; i++) {
        if (!strstr(board_name, g_board_iface_maps[i].board_pattern))
            continue;

        matched++;
        CcspHalEthSwTrace(("Matched board pattern '%s': renaming %s[%d..%d] -> %s[%d..%d]\n",
                    g_board_iface_maps[i].board_pattern,
                    g_board_iface_maps[i].src_prefix,
                    g_board_iface_maps[i].src_start_index,
                    g_board_iface_maps[i].src_start_index + g_board_iface_maps[i].num_ports - 1,
                    g_board_iface_maps[i].dst_prefix,
                    g_board_iface_maps[i].dst_start_index,
                    g_board_iface_maps[i].dst_start_index + g_board_iface_maps[i].num_ports - 1));

        for (j = 0; j < g_board_iface_maps[i].num_ports; j++) {
            snprintf(src_ifname, sizeof(src_ifname), "%s%d",
                    g_board_iface_maps[i].src_prefix,
                    g_board_iface_maps[i].src_start_index + j);
            snprintf(dst_ifname, sizeof(dst_ifname), "%s%d",
                    g_board_iface_maps[i].dst_prefix,
                    g_board_iface_maps[i].dst_start_index + j);

            CcspHalEthSwTrace(("Renaming interface: %s -> %s\n",
                        src_ifname, dst_ifname));

            /*
             * On qce2204, lan1 may be available before lan2..lan4 during boot.
             * If we try the rename only once, we can end up with only
             * erouter0 and eth0 visible, while eth2..eth4 are never created.
             * Wait briefly for each source netdev unless the destination name
             * already exists, keeping the function idempotent across reboot.
             */
            {
                int retry = 0;
                char src_path[MAX_IFACE_CMD_LEN] = {0};
                char dst_path[MAX_IFACE_CMD_LEN] = {0};

                snprintf(src_path, sizeof(src_path), "/sys/class/net/%s", src_ifname);
                snprintf(dst_path, sizeof(dst_path), "/sys/class/net/%s", dst_ifname);

                while (!is_interface_exists(src_path) &&
                        !is_interface_exists(dst_path) &&
                        retry < 10) {
                    CcspHalEthSwTrace(("Waiting for interface %s before rename to %s\n",
                                src_ifname, dst_ifname));
                    sleep(1);
                    retry++;
                }
            }

            if (interface_rename(src_ifname, dst_ifname) < 0) {
                /* ENODEV: already renamed or absent – not an error */
                if (errno != ENODEV) {
                    CcspHalEthSwTrace(("Warning: rename %s -> %s failed: %s\n",
                                src_ifname, dst_ifname, strerror(errno)));
                }
            } else {
                CcspHalEthSwTrace(("Renamed %s -> %s successfully\n",
                            src_ifname, dst_ifname));
            }
        }
    }

    if (!matched) {
        CcspHalEthSwTrace(("No interface renaming needed for board: %s\n", board_name));
    }

    CcspHalEthSwConfigureQce2204LanPorts(board_name);
    return RETURN_OK;
}

/**
 * CcspHalEthSwUpdatePsmForVariant - Update PSM records for board-specific
 *                                   Ethernet configuration at runtime.
 *
 * Called from CosaDmlEthInit() after the PSM component is available.
 * Reads /tmp/sysinfo/board_name and, for boards that require non-default
 * PSM values, overwrites the relevant records using psmcli.
 *
 * qce2204 (qcom,ipq5332-ap-mi01.2-qce2204) — Miami + HTT variant:
 *   The build-time default for ipq53xx is ETH_MEMBERS = "eth1".
 *   After CcspHalEthSwRenameInterfaces() runs:
 *     lan1 -> erouter0  (WAN — internet uplink, NOT a brlan0 member)
 *     lan2 -> eth2  \
 *     lan3 -> eth3   > brlan0 LAN members
 *     lan4 -> eth4  /
 *   So dmsb.l2net.1.Members.Eth must be updated to "eth2 eth3 eth4".
 *   dmsb.wanmanager.if.1.Name must be updated to "erouter0".
 *
 * Returns RETURN_OK always (PSM update failures are non-fatal).
 */
INT CcspHalEthSwUpdatePsmForVariant(void)
{
    char board_name[MAX_BOARD_NAME_LEN] = {0};

    if (CcspHalEthSwGetBoardName(board_name, sizeof(board_name)) != RETURN_OK) {
        /*
         * Do not skip qce2204 PSM updates only because /tmp/sysinfo/board_name
         * is not ready yet. If lanX/ethX per-port netdevs are visible, treat
         * this boot as Miami + HTT and seed PSM before eth-agent caches names.
         */
        if (is_interface_exists("/sys/class/net/lan1") ||
                is_interface_exists("/sys/class/net/lan2") ||
                is_interface_exists("/sys/class/net/lan3") ||
                is_interface_exists("/sys/class/net/lan4") ||
                is_interface_exists("/sys/class/net/eth2") ||
                is_interface_exists("/sys/class/net/eth3") ||
                is_interface_exists("/sys/class/net/eth4")) {
            snprintf(board_name, sizeof(board_name), "%s", "qce2204-runtime-fallback");
            CcspHalEthSwTrace(("CcspHalEthSwUpdatePsmForVariant: using qce2204 runtime fallback\n"));
        } else {
            CcspHalEthSwTrace(("CcspHalEthSwUpdatePsmForVariant: failed to read board name\n"));
            return RETURN_OK;   /* non-fatal */
        }
    }

    if (strstr(board_name, "qce2204")) {
        /*
         * qce2204 (Miami + HTT) interface layout after rename:
         *   eth0      – master/uplink port (NOT renamed)
         *   erouter0  – WAN  (renamed from lan1)
         *   eth2..eth4 – LAN (renamed from lan2..lan4)
         *
         * Update all PSM records that reference the old ipq53xx defaults
         * so that the eth-agent and WAN manager use the correct names.
         * These writes must complete BEFORE CosaDmlEthPortInit() reads them.
         */

        /* brlan0 LAN members */
        CcspHalEthSwTrace(("qce2204: PSM dmsb.l2net.1.Members.Eth = eth2 eth3 eth4\n"));
        system("psmcli set dmsb.l2net.1.Members.Eth \"eth2 eth3 eth4\" 2>/dev/null");

        /* WAN manager interface name */
        CcspHalEthSwTrace(("qce2204: PSM dmsb.wanmanager.if.1.Name = erouter0\n"));
        system("psmcli set dmsb.wanmanager.if.1.Name \"erouter0\" 2>/dev/null");

        /*
         * Several WAN/EthWAN HAL paths read syscfg wan_physical_ifname
         * directly instead of the PSM WAN manager record. Keep syscfg aligned
         * with the qce2204 direct-WAN layout, otherwise WAN manager can keep
         * driving eth0 while erouter0 is the real WAN netdev.
         */
        CcspHalEthSwTrace(("qce2204: syscfg wan_physical_ifname/eth_wan_iface_name = erouter0\n"));
        system("syscfg set wan_physical_ifname \"eth1\" 2>/dev/null");
        system("syscfg set eth_wan_iface_name \"erouter0\" 2>/dev/null");
        system("syscfg commit 2>/dev/null");

        /*
         * eth-agent per-port interface names
         * (Device.Ethernet.Interface.N.Name / Device.Ethernet.X_RDK_Interface.N.Name)
         *
         * Build-time default for ipq53xx: all 4 ports → "eth1" (switch device).
         * On qce2204 eth1 no longer exists; the ports are individually named.
         *
         *   Interface.1 → eth0      (master interface)
         *   Interface.2 → erouter0  (WAN, renamed from lan1)
         *   Interface.3 → eth2      (LAN, renamed from lan2)
         *   Interface.4 → eth3      (LAN, renamed from lan3)
         *   Interface.5 → eth4      (LAN, renamed from lan4)
         */
        CcspHalEthSwTrace(("qce2204: PSM dmsb.ethagent.if.1.Name = eth0\n"));
        system("psmcli set dmsb.ethagent.if.1.Name \"eth0\" 2>/dev/null");

        CcspHalEthSwTrace(("qce2204: PSM dmsb.ethagent.if.2.Name = erouter0\n"));
        system("psmcli set dmsb.ethagent.if.2.Name \"erouter0\" 2>/dev/null");

        CcspHalEthSwTrace(("qce2204: PSM dmsb.ethagent.if.3.Name = eth2\n"));
        system("psmcli set dmsb.ethagent.if.3.Name \"eth2\" 2>/dev/null");

        CcspHalEthSwTrace(("qce2204: PSM dmsb.ethagent.if.4.Name = eth3\n"));
        system("psmcli set dmsb.ethagent.if.4.Name \"eth3\" 2>/dev/null");

        CcspHalEthSwTrace(("qce2204: PSM dmsb.ethagent.if.5.Name = eth4\n"));
        system("psmcli set dmsb.ethagent.if.5.Name \"eth4\" 2>/dev/null");
    }
    return RETURN_OK;
}

/**
 * CcspHalEthSwSkipEth0Rename - Check whether the eth0->erouter0 rename
 *                               should be skipped for this board.
 *
 * The standard ethagent initialisation renames eth0 to erouter0 for all
 * ipq53xx boards.  For qce2204 (Miami + HTT) eth0 is the master/uplink
 * port and must NOT be renamed; erouter0 is created from lan1 instead.
 *
 * Returns 1 if the eth0->erouter0 rename should be skipped, 0 otherwise.
 */
INT CcspHalEthSwSkipEth0Rename(void)
{
    char board_name[MAX_BOARD_NAME_LEN] = {0};

    /*
     * During early boot /tmp/sysinfo/board_name may not be readable yet.
     * Do not return "regular board" purely because the board-name file is
     * temporarily unavailable; qce2204 also has lan1 in the kernel netdev
     * namespace before rename, so use that as a runtime fallback.
     */
    if (CcspHalEthSwGetBoardName(board_name, sizeof(board_name)) != RETURN_OK)
    {
        if (is_interface_exists("/sys/class/net/lan1") ||
                is_interface_exists("/sys/class/net/lan2") ||
                is_interface_exists("/sys/class/net/lan3") ||
                is_interface_exists("/sys/class/net/lan4") ||
                is_interface_exists("/sys/class/net/eth2") ||
                is_interface_exists("/sys/class/net/eth3") ||
                is_interface_exists("/sys/class/net/eth4"))
        {
            return 1;
        }
        return 0;   /* unknown board and no qce2204 netdev evidence */
    }

    if (strstr(board_name, "qce2204"))
        return 1;   /* skip eth0->erouter0 for Miami + HTT variant */

    return 0;
}

/**
 * CcspHalEthSwGetEthInterfaceNameForInstance - Return board-specific TR-181
 *                                              Ethernet interface name.
 *
 * This keeps board/variant checks inside the HAL layer.  Consumers such as
 * ccsp-eth-agent should call this API instead of reading /tmp/sysinfo directly.
 *
 * Returns RETURN_OK when a board-specific name was written to ifname,
 * RETURN_ERR when the platform should use the default eth-agent mapping.
 */
INT CcspHalEthSwGetEthInterfaceNameForInstance(ULONG instance, char *ifname, ULONG len)
{
    const char *mapped_ifname = NULL;
    char board_name[MAX_BOARD_NAME_LEN] = {0};
    char tmp_ifname[IFNAMSIZ] = {0};

    if ((ifname == NULL) || (len == 0))
        return RETURN_ERR;

#if defined(_PLATFORM_IPQ54xx)
    /*
     * Marina + HTT exposes individual LAN netdevs while preserving the
     * standard IPQ54xx TR-181 instance ordering:
     *   Interface.1 -> eth1      (master/uplink netdev)
     *   Interface.2 -> eth2      (renamed from lan1)
     *   Interface.3 -> eth3      (renamed from lan2)
     *   Interface.4 -> eth4      (renamed from lan3)
     *   Interface.5 -> eth5      (renamed from lan4)
     *   Interface.6 -> erouter0  (eth0 renamed by existing WAN flow)
     */
    if ((CcspHalEthSwGetBoardName(board_name, sizeof(board_name)) == RETURN_OK) &&
            strstr(board_name, "ipq5424-rdp464-qce2204"))
    {
        if (instance == 1)
        {
            mapped_ifname = "eth1";
        }
        else if ((instance >= 2) && (instance <= 5))
        {
            snprintf(tmp_ifname, sizeof(tmp_ifname), "eth%lu", instance);
            mapped_ifname = tmp_ifname;
        }
        else if (instance == 6)
        {
            mapped_ifname = ETH_WAN_INTERFACE;
        }
        else
        {
            return RETURN_ERR;
        }
    }
#elif defined(_PLATFORM_IPQ53xx)
    if (!CcspHalEthSwSkipEth0Rename())
        return RETURN_ERR;

    switch (instance)
    {
        case 1:
            mapped_ifname = "eth0";
            break;
        case 2:
            mapped_ifname = "erouter0";
            break;
        case 3:
            mapped_ifname = "eth2";
            break;
        case 4:
            mapped_ifname = "eth3";
            break;
        case 5:
            mapped_ifname = "eth4";
            break;
        default:
            return RETURN_ERR;
    }
#else
    return RETURN_ERR;
#endif

        if (mapped_ifname == NULL)
            return RETURN_ERR;
    if (len < (strlen(mapped_ifname) + 1))
        return RETURN_ERR;

    snprintf(ifname, len, "%s", mapped_ifname);
    return RETURN_OK;
}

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
    /* Add logic to get the erouter0 interface mapping
     * For IPQ95xx, Ethernet.Interface.6 should be mapped to erouter0
     * For IPQ54xx, Ethernet.Interface.6 should be mapped to erouter0
     * For IPQ53xx, Ethernet.Interface.5 should be mapped to erouter0
     */

    int interface_index = atoi(EROUTER_INDEX);  // convert string to integer
    int flag=0;

    CcspHalEthSwTrace(("EROUTER INDEX and port number are %d, %d\n", interface_index, portnumber));

    // For LAN ports
    if (portnumber < interface_index)
   {
#if defined(_PLATFORM_IPQ54xx)
       /*
        * Standard IPQ54xx:
        *   Interface.1 -> eth1
        *   Interface.2..5 -> eth2 switch netdev
        *   Interface.6 -> erouter0
        *
        * Marina + HTT / ipq5424-rdp464-qce2204 exposes individual Linux
        * netdevs after CcspHalEthSwRenameInterfaces():
        *   Interface.1 -> eth1
        *   Interface.2 -> eth2  (renamed from lan1)
        *   Interface.3 -> eth3  (renamed from lan2)
        *   Interface.4 -> eth4  (renamed from lan3)
        *   Interface.5 -> eth5  (renamed from lan4)
        *   Interface.6 -> erouter0  (eth0 renamed by existing IPQ54xx flow)
        */
       {
           char board_name[MAX_BOARD_NAME_LEN] = {0};
           int marina_htt = 0;

           if ((CcspHalEthSwGetBoardName(board_name, sizeof(board_name)) == RETURN_OK) &&
                   strstr(board_name, "ipq5424-rdp464-qce2204"))
           {
               marina_htt = 1;
           }
           else if (is_interface_exists("/sys/class/net/eth3") ||
                   is_interface_exists("/sys/class/net/eth4") ||
                   is_interface_exists("/sys/class/net/eth5"))
           {
               /*
                * Runtime fallback for late /tmp/sysinfo/board_name availability.
                * Standard IPQ54xx switch layout exposes eth2 only; Marina + HTT
                * exposes eth3/eth4/eth5 as individual renamed LAN netdevs.
                */
               marina_htt = 1;
           }

           if (marina_htt && (portnumber >= 1) && (portnumber <= 5))
           {
               snprintf(buffer, 5, "eth%d", portnumber);
               flag = 1;
           }
           else if ((portnumber == 2) || (portnumber == 3) || (portnumber == 4) || (portnumber == 5))
           {
               snprintf(buffer, 5, "eth2");
               flag = 1;
           }
       }
#elif defined(_PLATFORM_IPQ53xx)
	if ((portnumber == 1) || (portnumber == 2) || (portnumber == 3) || (portnumber == 4))
    {
        /*
         * For standard ipq53xx all LAN ports share the eth1 switch
         * device (always UP).
         *
         * For qce2204 (Miami + HTT) the TR-181/HAL port mapping is:
         *   Port 1 -> eth0      (master/uplink)
         *   Port 2 -> erouter0  (WAN, renamed from lan1)
         *   Port 3 -> eth2      (LAN, renamed from lan2)
         *   Port 4 -> eth3      (LAN, renamed from lan3)
         *   Port 5 -> eth4      (LAN, renamed from lan4; handled below)
         *
         * Do not cache the board check here. During early reboot the board
         * sysinfo file may not be readable yet; caching that transient failure
         * would permanently select the regular ipq53xx mapping and can make
         * WAN Manager use eth0 instead of erouter0.
         */
        if (CcspHalEthSwSkipEth0Rename()) {
            switch (portnumber) {
                case 1:
                    /* Interface/Port 1 = eth0 master/uplink */
                    snprintf(buffer, 5, "eth0");
                    break;
                case 2:
                    /* Interface/Port 2 = erouter0 (WAN, renamed from lan1) */
                    snprintf(buffer, 9, "erouter0");
                    *buflen = 9;
                    break;
                case 3:
                case 4:
                    /* Interface/Port 3-4 = eth2..eth3 (LAN) */
                    snprintf(buffer, 5, "eth%d", portnumber - 1);
                    break;
                default:
                    snprintf(buffer, 5, "eth1");
                    break;
            }
        } else {
            /* Standard ipq53xx: all ports 1-4 on eth1 switch device */
            snprintf(buffer, 5, "eth1");
        }
        flag = 1;
    }
#elif defined(_PLATFORM_IPQ95xx) && !defined(OFW_RDKB)
    /* For openRDK the Ethernet port starts from eth0 for Alder
     * For LGI it starts from eth1
     */
	if ((portnumber == 1) || (portnumber == 2) || (portnumber == 3) || (portnumber == 4) || (portnumber == 5))
	{
		snprintf(buffer, 5, "eth%d", (portnumber-1));
		flag = 1;
	}
#endif
	if(flag == 0)
	{
		snprintf(buffer, 5, "eth%d", portnumber);
	}
	CcspHalEthSwTrace(("Interface is %s\n", buffer));
	*buflen = strlen(buffer) + 1;;
    }
    // For WAN port
    else if (portnumber == interface_index)
    {
#if defined(_PLATFORM_IPQ53xx)
        if (CcspHalEthSwSkipEth0Rename()) {
            /* Interface/Port 5 = eth4 (LAN, renamed from lan4); erouter0 is Interface/Port 2 */
            snprintf(buffer, 5, "eth4");
            CcspHalEthSwTrace(("Interface is %s\n", buffer));
            *buflen = 5;
            return;
        }
#endif
        snprintf(buffer, 9, "%s", ETH_WAN_INTERFACE);
        CcspHalEthSwTrace(("Interface is %s\n", buffer));
        *buflen = 9;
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
                if(len > 0 && result[len - 1] == '\n')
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
#if defined(_PLATFORM_IPQ54xx) || defined(_PLATFORM_IPQ53xx)
 static int get_ssdk_port_num(int instance, int *portnum)
 {
    if (portnum == NULL)
    {
        return -1;
    }

    switch (instance)
    {
        case SWITCH_PORT_INDEX_1: *portnum = 1; break;
        case SWITCH_PORT_INDEX_2: *portnum = 2; break;
        case SWITCH_PORT_INDEX_3: *portnum = 3; break;
        case SWITCH_PORT_INDEX_4: *portnum = 4; break;
        default:
            return -1;
    }

    return 0;
 }
#endif

int EthHal_GetAdvertisedModes(int instance, char *ifName, char *pValue, ULONG *pULSize)
{
    FILE *fp = NULL;
    char cmd[512] = {0};
    char linkmode[256] = {0};
    ULONG len = 0;

    memset(pValue, 0, *pULSize);

    #if defined(_PLATFORM_IPQ54xx)
        if(instance == 1 || strcmp(ifName, "erouter0") == 0)
    #elif defined(_PLATFORM_IPQ53xx)
        if(strcmp(ifName, "erouter0") == 0)
    #else
        if(instance >= 1)
    #endif

    {
        snprintf(cmd, sizeof(cmd), "ethtool %s | awk '/Advertised link modes:/{flag=1; sub(/.*Advertised link modes:[[:space:]]*/,\"\"); if($0) print; next} /Advertised pause frame use:/{flag=0} flag'", ifName);
        fp = popen(cmd, "r");
        if(fp == NULL)
        {
            return -1;
        }

        while(fgets(linkmode, sizeof(linkmode), fp) != NULL)
        {
            linkmode[strcspn(linkmode, "\n")] = '\0';
            len = strlen(pValue);
            char *trimmed = linkmode;
            while(*trimmed == ' ' || *trimmed == '\t') trimmed++;
            if((len + strlen(trimmed) + 2) < *pULSize)
            {
                if(len > 0)
                {
                    strcat(pValue, ",");
                }
                strcat(pValue, trimmed);
            }
        }
        pclose(fp);
       }
     #if defined(_PLATFORM_IPQ54xx) || defined(_PLATFORM_IPQ53xx)
      else if (instance >= SWITCH_PORT_INDEX_1 && instance <= SWITCH_PORT_INDEX_4)
      {
        int portnum =0;
        get_ssdk_port_num(instance,&portnum);
        system("echo 1 >> /sys/ssdk/dev_id");
        snprintf(cmd, sizeof(cmd), "ssdk_sh port autoAdv get %d", portnum);
        fp = popen(cmd, "r");
        if (fp == NULL)
        {
            return -1;
        }

        while (fgets(linkmode, sizeof(linkmode), fp) != NULL)
        {
            linkmode[strcspn(linkmode, "\n")] = '\0';
            /* Parse tokens after "[autoneg]:" prefix */
            char *start = strstr(linkmode, "[autoneg]:");
            if (start != NULL)
            {
                start += strlen("[autoneg]:");
                char *token = NULL;
                char *saveptr = NULL;
                char temp[256] = {0};
                strncpy(temp, start, sizeof(temp) - 1);
                token = strtok_r(temp, "|", &saveptr);
                while (token != NULL)
                {
                    /* Skip empty/whitespace tokens */
                    if (strlen(token) > 0 && token[0] != '\n' && token[0] != '\r')
                    {
                        len = strlen(pValue);
                        if ((len + strlen(token) + 2) < *pULSize)
                        {
                            if (len > 0)
                                strcat(pValue, ",");
                            strcat(pValue, token);
                        }
                    }
                    token = strtok_r(NULL, "|", &saveptr);
                }
            }
        }
        pclose(fp);
        system("echo 0 >> /sys/ssdk/dev_id");
      }
     #endif

    return 0;
}

static unsigned int get_fal_phy_adv_bit(const char *token)
{
    if(strcasecmp(token, "10T_HD") == 0) return 0x0001;
    else if (strcasecmp(token, "10T_FD")     == 0) return 0x0002;
    else if (strcasecmp(token, "100TX_HD")   == 0) return 0x0004;
    else if (strcasecmp(token, "100TX_FD")   == 0) return 0x0008;
    else if (strcasecmp(token, "PAUSE")      == 0) return 0x0010;
    else if (strcasecmp(token, "ASY_PAUSE")  == 0) return 0x0020;
    else if (strcasecmp(token, "AUTONEG")    == 0) return 0x0040;
    else if (strcasecmp(token, "1000T_FD")   == 0) return 0x0200;
    else if (strcasecmp(token, "1000BX_HD")  == 0) return 0x0400;
    else if (strcasecmp(token, "1000BX_FD")  == 0) return 0x0800;
    else if (strcasecmp(token, "2500TX_FD")  == 0) return 0x1000;
    else if (strcasecmp(token, "5000TX_FD")  == 0) return 0x2000;
    else if (strcasecmp(token, "10000TX_FD") == 0) return 0x4000;
    else if (strcasecmp(token, "10G_R_FD")   == 0) return 0x8000;
    return 0;
}
int EthHal_SetAdvertisedModes(int instance, char *ifName, char *pValue)
{
        char cmd[128]={0};
        char buff[256]={0};
        strncpy(buff,pValue,sizeof(buff)-1);
        buff[sizeof(buff)-1]='\0';

        char *saveptr,*token;
        token=strtok_r(buff,",",&saveptr);
        #if defined(_PLATFORM_IPQ54xx)
             if(instance == 1 || strcmp(ifName, "erouter0") == 0)
        #elif defined(_PLATFORM_IPQ53xx)
             if(strcmp(ifName, "erouter0") == 0)
        #else
             if(instance >= 1)
        #endif
           {
               ULLONG mask=0;
               while(token)
               {
                     while(*token == ' ' || *token == '\t')
                                    token++;
                     if(strcasecmp(token, "10baseT/Half")  == 0)
                            mask |= (1ULL << ETHTOOL_LINK_MODE_10baseT_Half_BIT);
                     else if (strcasecmp(token, "10baseT/Full") == 0)
                            mask |= (1ULL << ETHTOOL_LINK_MODE_10baseT_Full_BIT);

                           /* ── 100 Mbps ── */
                     else if (strcasecmp(token, "100baseT/Half") == 0)
                           mask |= (1ULL << ETHTOOL_LINK_MODE_100baseT_Half_BIT);
                     else if (strcasecmp(token, "100baseT/Full") == 0)
                           mask |= (1ULL << ETHTOOL_LINK_MODE_100baseT_Full_BIT);

                           /* ── 1 Gbps ── */
                     else if (strcasecmp(token, "1000baseT/Half") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_1000baseT_Half_BIT);
                     else if (strcasecmp(token, "1000baseT/Full") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_1000baseT_Full_BIT);
                     else if (strcasecmp(token, "1000baseX/Full") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_1000baseX_Full_BIT);
                     else if (strcasecmp(token, "1000baseKX/Full")== 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_1000baseKX_Full_BIT);

                           /* ── 2.5 Gbps ── */
                     else if (strcasecmp(token, "2500baseT/Full") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_2500baseT_Full_BIT);
                     else if (strcasecmp(token, "2500baseX/Full") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_2500baseX_Full_BIT);

                            /* ── 5 Gbps ── */
                     else if (strcasecmp(token, "5000baseT/Full") == 0)
                          mask |= (1ULL << ETHTOOL_LINK_MODE_5000baseT_Full_BIT);

                            /* ── 10 Gbps ── */
                     else if (strcasecmp(token, "10000baseT/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseT_Full_BIT);
                     else if (strcasecmp(token, "10000baseKX4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseKX4_Full_BIT);
                     else if (strcasecmp(token, "10000baseKR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseKR_Full_BIT);
                     else if (strcasecmp(token, "10000baseR/FEC")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseR_FEC_BIT);
                     else if (strcasecmp(token, "10000baseCR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseCR_Full_BIT);
                     else if (strcasecmp(token, "10000baseSR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseSR_Full_BIT);
                     else if (strcasecmp(token, "10000baseLR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseLR_Full_BIT);
                     else if (strcasecmp(token, "10000baseLRM/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseLRM_Full_BIT);
                     else if (strcasecmp(token, "10000baseER/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_10000baseER_Full_BIT);

                          /* ── 20 Gbps ── */
                     else if (strcasecmp(token, "20000baseMLD2/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_20000baseMLD2_Full_BIT);
                     else if (strcasecmp(token, "20000baseKR2/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_20000baseKR2_Full_BIT);

                          /* ── 25 Gbps ── */
                     else if (strcasecmp(token, "25000baseCR/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_25000baseCR_Full_BIT);
                     else if (strcasecmp(token, "25000baseKR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_25000baseKR_Full_BIT);
                     else if (strcasecmp(token, "25000baseSR/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_25000baseSR_Full_BIT);

                          /* ── 40 Gbps ── */
                     else if (strcasecmp(token, "40000baseKR4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_40000baseKR4_Full_BIT);
                     else if (strcasecmp(token, "40000baseCR4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_40000baseCR4_Full_BIT);
                     else if (strcasecmp(token, "40000baseSR4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_40000baseSR4_Full_BIT);
                     else if (strcasecmp(token, "40000baseLR4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_40000baseLR4_Full_BIT);
                     else if (strcasecmp(token, "50000baseCR2/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_50000baseCR2_Full_BIT);
                     else if (strcasecmp(token, "50000baseKR2/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_50000baseKR2_Full_BIT);
                     else if (strcasecmp(token, "50000baseSR2/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_50000baseSR2_Full_BIT);

                          /* ── 56 Gbps ── */
                     else if (strcasecmp(token, "56000baseKR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_56000baseKR4_Full_BIT);
                     else if (strcasecmp(token, "56000baseCR4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_56000baseCR4_Full_BIT);
                     else if (strcasecmp(token, "56000baseSR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_56000baseSR4_Full_BIT);
                     else if (strcasecmp(token, "56000baseLR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_56000baseLR4_Full_BIT);

                          /* ── 100 Gbps ── */
                     else if (strcasecmp(token, "100000baseKR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_100000baseKR4_Full_BIT);
                     else if (strcasecmp(token, "100000baseSR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_100000baseSR4_Full_BIT);
                     else if (strcasecmp(token, "100000baseCR4/Full")  == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_100000baseCR4_Full_BIT);
                     else if (strcasecmp(token, "100000baseLR4_ER4/Full") == 0)
                         mask |= (1ULL << ETHTOOL_LINK_MODE_100000baseLR4_ER4_Full_BIT);

                     token=strtok_r(NULL,",",&saveptr);
                }
                if (mask == 0)
                      return -1;
                snprintf(cmd, sizeof(cmd),"ethtool -s %s autoneg on advertise 0x%lX",ifName, mask);
                int ret = system(cmd);
                if (ret != 0)
                {
                    return -1;
                }
     }
     #if defined(_PLATFORM_IPQ54xx) || defined(_PLATFORM_IPQ53xx)
     else if (instance >= SWITCH_PORT_INDEX_1 && instance <= SWITCH_PORT_INDEX_4)
        {
              int portnum =0;
              get_ssdk_port_num(instance,&portnum);
              system("echo 1 >> /sys/ssdk/dev_id");
              /* Build FAL bitmask from pipe-separated token string in pValue */
              unsigned int bitmask = 0;
              while (token)
              {
                     /* Strip leading/trailing whitespace */
                     while(*token == ' ' || *token == '\t')
                               token++;
                     unsigned int bit = get_fal_phy_adv_bit(token);
                     bitmask |= bit;
                     token = strtok_r(NULL, ",", &saveptr);
               }

              snprintf(cmd, sizeof(cmd), "ssdk_sh port autoAdv set %d 0x%x", portnum, bitmask);
              int ret = system(cmd);
              if (ret != 0)
              {
                  return -1;
              }
              system("echo 0 >> /sys/ssdk/dev_id");
        }
        #endif
        return 0;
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
        char rx_mcpkts[15];
        char tx_mcpkts[15];
        char rx_bcpkts[15];
        char tx_bcpkts[15];
	char rx_ucpkts[15];
	char tx_ucpkts[15];
    };
    struct PortStats portstats;
    char path[100] = {0};
    char cmdbuf[50] = {0};
    int eth_if = 0, size = 0, rt2 = 0;
    char out_value[ETHSW_OUTSIZE] = {0};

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

    /* Implement fetching the below statistics per interface using ethtool
     * UnicastPacketsSent
     * UnicastPacketsReceived
     * MulticastPacketsSent
     * MulticastPacketsReceived
     * BroadcastPacketsSent
     * BroadcastPacketsReceived
     */

    snprintf(path, sizeof(path), "ethtool -S %s | grep rx_unicast", out_value);
    execute(path, portstats.rx_ucpkts, sizeof(portstats.rx_ucpkts));
    snprintf(path, sizeof(path), "ethtool -S %s | grep tx_unicast", out_value);
    execute(path, portstats.tx_ucpkts, sizeof(portstats.tx_ucpkts));
    snprintf(path, sizeof(path), "ethtool -S %s | grep rx_broadcast:", out_value);
    execute(path, portstats.rx_bcpkts, sizeof(portstats.rx_bcpkts));
    snprintf(path, sizeof(path), "ethtool -S %s | grep tx_broadcast:", out_value);
    execute(path, portstats.tx_bcpkts, sizeof(portstats.tx_bcpkts));
    snprintf(path, sizeof(path), "ethtool -S %s | grep rx_multicast:", out_value);
    execute(path, portstats.rx_mcpkts, sizeof(portstats.rx_mcpkts));
    snprintf(path, sizeof(path), "ethtool -S %s | grep tx_multicast:", out_value);
    execute(path, portstats.tx_mcpkts, sizeof(portstats.tx_mcpkts));

    pStats->UnicastPacketsSent = atoi(portstats.tx_ucpkts);
    pStats->UnicastPacketsReceived = atoi(portstats.rx_ucpkts);
    pStats->MulticastPacketsReceived = atoi(portstats.rx_mcpkts);
    pStats->MulticastPacketsSent = atoi(portstats.tx_mcpkts);
    pStats->BroadcastPacketsReceived = atoi(portstats.rx_bcpkts);
    pStats->BroadcastPacketsSent = atoi(portstats.tx_bcpkts);
    pStats->UnknownProtoPacketsReceived = 0;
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
    const char *wan_ifname = ETH_WAN_IFNAME;

#if defined(_PLATFORM_IPQ53xx)
    /*
     * Do not cache this decision. On reboot this API can be called before
     * /tmp/sysinfo/board_name is ready; caching that temporary failure would
     * make WAN Manager use ETH_WAN_IFNAME/eth0 instead of erouter0.
     */
    if (CcspHalEthSwSkipEth0Rename()) {
        /*
         * Miami + HTT keeps eth0 as the master/uplink interface and renames
         * lan1 to erouter0.  WAN manager/eth-agent must therefore use
         * erouter0 as the WANoE interface name.
         */
        wan_ifname = ETH_WAN_INTERFACE;
    }
#endif

    if ((Interface == NULL) || (maxSize < (strlen(wan_ifname) + 1)))
    {
        printf("ERROR: Invalid argument. \n");
        return RETURN_ERR;
    }
    snprintf(Interface, maxSize, "%s", wan_ifname);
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
    char *command = (char*)malloc(ETHSW_PATHSIZE);
    int port_num = 0;
    int use_ssdk = 0;
    int eth_if = 0, size = 0, sp = 0;

    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
    case CCSP_HAL_ETHSW_EthPort6:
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

#if defined(_PLATFORM_IPQ54xx) || defined(_PLATFORM_IPQ53xx)
    /* Get the link status and link speed (CurrentBitRate) using the port values
     * For IPQ95XX - 5 LAN + 1 WAN
     * For OFW
     *  Interface.1 is eth1
     *  Interface.2 is eth2
     *  Interface.3 is eth3
     *  Interface.4 is eth4
     *  Interface.5 is eth5
     *  Interface.6 is erouter0
     *
     *  For OpenRDK
     *  Interface.1 is eth0
     *  Interface.2 is eth1
     *  Interface.3 is eth2
     *  Interface.4 is eth3
     *  Interface.5 is eth4
     *  Interface.6 is erouter0
     *
     * For IPQ54XX and IPQ53XX - due to switch implementation in eth1
     * IPQ54XX - 5 LAN + 1 WAN - eth2 is the switch device
     *  Interface.1 is eth1
     *  Interface.2 is eth2-port1
     *  Interface.3 is eth2-port2
     *  Interface.4 is eth2-port3
     *  Interface.5 is eth2-port4
     *  Interface.6 is erouter0
     *
     *  IPQ53XX - 4 LAN + 1 WAN - eth1 is the switch device
     *  Interface.1 is eth1-port1
     *  Interface.2 is eth1-port2
     *  Interface.3 is eth1-port3
     *  Interface.4 is eth1-port4
     *  Interface.5 is erouter0
     */

    // For switch interfaces, get status, duplex mode and current link speed using ssdk ports
#if defined(_PLATFORM_IPQ53xx)
    if (CcspHalEthSwSkipEth0Rename())
    {
        /*
         * Miami + HTT / qce2204 exposes the TR-181 entries as real Linux
         * netdevs:
         *   Interface.1 -> eth0
         *   Interface.2 -> erouter0
         *   Interface.3 -> eth2
         *   Interface.4 -> eth3
         *   Interface.5 -> eth4
         *
         * Do not use the standard ipq53xx SSDK switch path for this variant.
         * WAN Manager queries Device.Ethernet.X_RDK_Interface.2.Status, which
         * is erouter0. If this is evaluated via the regular ipq53xx SSDK
         * mapping, it can be checked against the wrong switch port and WAN
         * remains in PHY DOWN after reboot.
         */
    }
    else
#endif
        if(PortId >= SWITCH_PORT_INDEX_1 && PortId <= SWITCH_PORT_INDEX_4)
        {
            switch(PortId) {
                case SWITCH_PORT_INDEX_1: port_num = 1;
                                          break;
                case SWITCH_PORT_INDEX_2: port_num = 2;
                                          break;
                case SWITCH_PORT_INDEX_3: port_num = 3;
                                          break;
                case SWITCH_PORT_INDEX_4: port_num = 4;
                                          break;
            }
            use_ssdk = 1;
        }

    if (use_ssdk)
    {

	system("echo 1 >> /sys/ssdk/dev_id");

	// Get link status
	memset(command, 0, ETHSW_PATHSIZE);
	snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port linkstatus get %d", port_num);
	if(ssdk_execute(command, "[Status]:", oper, ETHSW_OPSIZE) == 0)
	{
	    if(oper != NULL)
	    {
		*pStatus = strstr(oper, "ENABLE") ? CCSP_HAL_ETHSW_LINK_Up : CCSP_HAL_ETHSW_LINK_Down;
	    }
	}

	// Get duplex mode
	memset(command, 0, ETHSW_PATHSIZE);
        snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port duplex get %d", port_num);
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

	// Get link status
	memset(command, 0, ETHSW_PATHSIZE);
	snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port speed get %d",port_num);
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
	free(path);
	free(oper);
	free(dup);
	free(spd);
	free(out_value);
	return RETURN_OK;
    }
#endif
    // For other interfaces in IPQ54xx and IPQ53xx and other platforms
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
    free(command);
    free(path);
    free(oper);
    free(dup);
    free(out_value);
    free(spd);
    return RETURN_OK;

ethsw_err:
    free(command);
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
    char *oper = (char*)malloc(ETHSW_OPSIZE);
    int size = 0, eth_if = 0, sp = 0;
    int port_num = 0;
    int use_ssdk = 0;
    int duplex_set_flag = 0;
    FILE *fp;
    char buffer[256];
    char interface[ETHSW_OUTSIZE] = {0};
    char *maxbitratecommand = (char*)calloc(512, sizeof(char));


    switch (PortId) {
    case CCSP_HAL_ETHSW_EthPort1:
    case CCSP_HAL_ETHSW_EthPort2:
    case CCSP_HAL_ETHSW_EthPort3:
    case CCSP_HAL_ETHSW_EthPort4:
    case CCSP_HAL_ETHSW_EthPort5:
        fp = fopen("/tmp/sysinfo/model", "r");
        if (fp == NULL) {
            CcspHalEthSwTrace(("Unable to open the file /tmp/sysinfo/model"));
            goto ethsw_err;
        }

        while (fgets(buffer, sizeof(buffer), fp) != NULL) {
            if (strstr(buffer, "IPQ9574") != NULL) {
                if (strstr(buffer, "AP.AL02-C10") != NULL) {
                    system("echo 1 >> /sys/ssdk/dev_id");
                } else {
                    system("echo 0 >> /sys/ssdk/dev_id");
                }
                break;
            } else {
                system("echo 1 >> /sys/ssdk/dev_id");
                break;
            }
        }
        fclose(fp);
        break;
    case CCSP_HAL_ETHSW_EthPort6: break;
    default:
        CcspHalEthSwTrace(("Unsupported port id %d\n", PortId));
        goto ethsw_err;
    }

    // Get interface name
    get_ifname_for_port(PortId, interface, &size);

#if defined(_PLATFORM_IPQ54xx) || defined(_PLATFORM_IPQ53xx)
    /* Get the DuplexMode using the port values
     * For IPQ95XX - 5 LAN + 1 WAN
     * For OFW
     *  Interface.1 is eth1
     *  Interface.2 is eth2
     *  Interface.3 is eth3
     *  Interface.4 is eth4
     *  Interface.5 is eth5
     *  Interface.6 is erouter0
     *
     *  For OpenRDK
     *  Interface.1 is eth0
     *  Interface.2 is eth1
     *  Interface.3 is eth2
     *  Interface.4 is eth3
     *  Interface.5 is eth4
     *  Interface.6 is erouter0
     *
     * For IPQ54XX and IPQ53XX - due to switch implementation in eth1
     * IPQ54XX - 5 LAN + 1 WAN - eth2 is the switch device
     *  Interface.1 is eth1
     *  Interface.2 is eth2-port1
     *  Interface.3 is eth2-port2
     *  Interface.4 is eth2-port3
     *  Interface.5 is eth2-port4
     *  Interface.6 is erouter0
     *
     *  IPQ53XX - 4 LAN + 1 WAN - eth1 is the switch device
     *  Interface.1 is eth1-port1
     *  Interface.2 is eth1-port2
     *  Interface.3 is eth1-port3
     *  Interface.4 is eth1-port4
     *  Interface.5 is erouter0
     */

    // For switch interfaces, get duplex mode using ssdk ports
#if defined(_PLATFORM_IPQ53xx)
    if (CcspHalEthSwSkipEth0Rename())
    {
        /*
         * Miami + HTT / qce2204 ports are real Linux netdevs. Keep config
         * queries aligned with get_ifname_for_port() and avoid the regular
         * ipq53xx SSDK switch-port mapping for this variant.
         */
    }
    else
#endif
        if(PortId >= SWITCH_PORT_INDEX_1 && PortId <= SWITCH_PORT_INDEX_4)
        {
            switch(PortId) {
                case SWITCH_PORT_INDEX_1: port_num = 1;
                                          break;
                case SWITCH_PORT_INDEX_2: port_num = 2;
                                          break;
                case SWITCH_PORT_INDEX_3: port_num = 3;
                                          break;
                case SWITCH_PORT_INDEX_4: port_num = 4;
                                          break;
            }
            use_ssdk = 1;
        }

    if (use_ssdk)
    {
	system("echo 1 >> /sys/ssdk/dev_id");
	// Get DuplexMode
        memset(command, 0, ETHSW_PATHSIZE);
        snprintf(command, ETHSW_PATHSIZE, "ssdk_sh port duplex get %d", port_num);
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
		duplex_set_flag = 1;
	    }
	}
    }
#endif
    // For other interfaces in IPQ54xx and IPQ53xx and other platforms
    // Get Duplex mode
    if (duplex_set_flag == 0)
    {
        memset(command, 0, ETHSW_PATHSIZE);
        snprintf(command, ETHSW_PATHSIZE, "cat /sys/class/net/%s/duplex", interface);
        CcspHalEthSwTrace(("\nGetting Duplex mode values for interface %s using %s", interface, command));
        if(execute(command, dup, ETHSW_OPSIZE) == 0)
        {
	    if(dup != NULL)
	    {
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
		CcspHalEthSwTrace(("\n Duplex mode value for %s is %s", interface, dup));
	    }
	}
    }
    // Get MaxBitRate
    snprintf(maxbitratecommand, 512, "ethtool %s | awk '/Supported link modes:/,/^$/' |  grep -o '[0-9]\\+baseT' |  sed 's/baseT//'  | sort -n | tail -1", interface);
    CcspHalEthSwTrace(("\nGetting MaxBitRate for interface %s using %s", interface ,maxbitratecommand));
    if(execute(maxbitratecommand, spd, ETHSW_OPSIZE) == 0)
    {
        if(spd != NULL)
        {
            sp = atoi(spd);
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
    free(oper);
    free(maxbitratecommand);
    return RETURN_OK;

ethsw_err:
    system("echo 0 >> /sys/ssdk/dev_id");
    free(command);
    free(dup);
    free(spd);
    free(oper);
    free(maxbitratecommand);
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
    memset(out_value, 0, ETHSW_OUTSIZE);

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
    memset(out_value, 0, ETHSW_OUTSIZE);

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
    case CCSP_HAL_ETHSW_EthPort6:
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
    memset(out_value, 0, ETHSW_OUTSIZE);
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
    int outbufsz = ETHSW_OUTSIZE;
    int eth_if = 0;
    memset(out_value, 0, ETHSW_OUTSIZE);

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
    memset(out_value, 0, ETHSW_OUTSIZE);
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
INT GetInterfaceName(char *interface_name, char *conf_file)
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
    memset(out_value, 0, ETHSW_OUTSIZE);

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

    if (CcspHalExtSw_getAssociatedDevice(&ulTotalEthDeviceCount, &pstRecvEthDevice) != RETURN_OK)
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
    memset(out_value, 0, ETHSW_OUTSIZE);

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
    memset(out_value, 0, ETHSW_OUTSIZE);

    fp = popen("syscfg get wan_physical_ifname", "r");
    if (fp == NULL)
    {
         goto ethsw_err;
    }
    fgets(out_value, ETHSW_OUTSIZE, fp);
    pclose(fp);
    strtok_r(out_value, "\n", &context);
#if defined(_PLATFORM_IPQ53xx)
    /*
     * Miami + HTT already creates WAN as erouter0 by renaming lan1.
     * Do not run the legacy "eth%d -> erouter0" flow; it can conflict with
     * the existing erouter0 netdev and break WAN initialization.
     */
    if (CcspHalEthSwSkipEth0Rename())
    {
        system("syscfg set wan_physical_ifname \"erouter0\" 2>/dev/null");
        system("syscfg set eth_wan_iface_name \"erouter0\" 2>/dev/null");
        system("syscfg commit 2>/dev/null");
        snprintf(path, ETHSW_PATHSIZE, "ifconfig %s up", ETH_WAN_INTERFACE);
        system(path);
        free(out_value);
        free(path);
        return RETURN_OK;
    }
#endif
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
    memset(out_value, 0, ETHSW_OUTSIZE);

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

// LGI specific functions
#ifdef OFW_RDKB

int CcspHalEthSwGetEEEPortEnable (CCSP_HAL_ETHSW_PORT PortId, BOOLEAN *enable)
{
    *enable = FALSE;
    return RETURN_OK;
}

int CcspHalEthSwSetEEEPortEnable (CCSP_HAL_ETHSW_PORT PortId, BOOLEAN enable)
{
    return RETURN_OK;
}

CCSP_HAL_ETHSW_LINK_STATUS CcspHalExtSw_GetLinkStatus (char *pMacAddr)
{
    char *connectedmac = "00:11:22:33:44:55";

    if (strcasecmp(pMacAddr, connectedmac) == 0)
        return CCSP_HAL_ETHSW_LINK_Up;

    return CCSP_HAL_ETHSW_LINK_Disconnected;
}

int CcspHalEthSwGetPortEntry (CCSP_HAL_ETHSW_PORT PortId, PCCSP_HAL_ETH_FULL_CFG pEthCfg)
{
    CCSP_HAL_ETHSW_ADMIN_STATUS adminStatus;
    CCSP_HAL_ETHSW_DUPLEX_MODE duplexMode;
    CCSP_HAL_ETHSW_LINK_RATE maxBitRate;
    CCSP_HAL_ETHSW_LINK_STATUS linkStatus;
    CCSP_HAL_ETHSW_LINK_RATE currLinkRate;
    BOOLEAN bEEEPortEnable;
    int retVal;

    retVal = CcspHalEthSwGetPortCfg(PortId, &maxBitRate, &duplexMode);
    if (retVal != RETURN_OK) {
            CcspHalEthSwTrace(("Error: CcspHalEthSwGetPortCfg, PortId %d, retVal %d", PortId, retVal));
            return RETURN_ERR;
    }

    retVal = CcspHalEthSwGetPortStatus(PortId, &currLinkRate, &duplexMode, &linkStatus);
    if (retVal != RETURN_OK) {
            CcspHalEthSwTrace(("Error: CcspHalEthSwGetPortStatus, PortId %d, retVal %d", PortId, retVal));
            return RETURN_ERR;
    }

    retVal = CcspHalEthSwGetPortAdminStatus(PortId, &adminStatus);
    if (retVal != RETURN_OK) {
            CcspHalEthSwTrace(("Error: CcspHalEthSwGetPortAdminStatus, PortId %d, retVal %d", PortId, retVal));
            return RETURN_ERR;
    }

    retVal = CcspHalEthSwGetEEEPortEnable (PortId, &bEEEPortEnable);
    if (retVal != RETURN_OK) {
            CcspHalEthSwTrace(("Error: CcspHalEthSwGetEEEPortEnable, PortId %d, retVal %d", PortId, retVal));
            return RETURN_ERR;
    }

    pEthCfg->adminStatus = adminStatus;
    pEthCfg->duplexMode = duplexMode;
    pEthCfg->maxBitRate = maxBitRate;
    pEthCfg->linkStatus = linkStatus;
    pEthCfg->currLinkRate = currLinkRate;
    pEthCfg->bEEEPortEnable = bEEEPortEnable;

    return RETURN_OK;
}

#endif
