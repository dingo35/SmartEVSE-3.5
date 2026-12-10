// netwatchdog.cpp — see netwatchdog.h
#include "netwatchdog.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_netif.h>
#include <errno.h>
#include <fcntl.h>
#include "network_common.h"

#if SMARTEVSE_VERSION >= 30

#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/sockets.h>

static uint32_t nw_recoveries = 0;
static uint32_t nw_last_recovery = 0;
static uint32_t nw_ticks = 0;

static uint32_t nw_tcp_fails = 0;
static uint32_t nw_tcp_ok = 0;
static uint32_t nw_last_tcp = 0;

static bool nw_arp_pending = false;
static bool nw_arp_retried = false;
static uint32_t nw_arp_sent_ms = 0;

void netwatchdog_selftest_counters(uint32_t *ok, uint32_t *fails, uint32_t *recoveries) {
    if (ok) *ok = nw_tcp_ok;
    if (fails) *fails = nw_tcp_fails;
    if (recoveries) *recoveries = nw_recoveries;
}

unsigned long netwatchdog_ticks(void) { return nw_ticks; }

// Loopback TCP probe to our own station IP. Non-blocking; a wedged lwIP/PCB/
// listener path times out in the select window. Both connect and RST prove
// the local TCP stack is responsive.
static bool nw_tcp_test(uint32_t dst_ip) {
    int s = lwip_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s < 0) return false;
    // MUST be non-blocking: a blocking connect to a wedged listen queue would
    // stall the whole network loop for the TCP retry period.
    int fl = lwip_fcntl(s, F_GETFL, 0);
    lwip_fcntl(s, F_SETFL, fl | O_NONBLOCK);
    struct sockaddr_in dst = {};
    dst.sin_family = AF_INET;
    dst.sin_port = lwip_htons(80);
    dst.sin_addr.s_addr = dst_ip;
    int r = lwip_connect(s, (struct sockaddr *)&dst, sizeof(dst));
    if (r != 0 && errno == EINPROGRESS) {
        fd_set wfds;
        FD_ZERO(&wfds);
        FD_SET(s, &wfds);
        struct timeval tv = { 1, 500000 };  // 1.5s
        r = lwip_select(s + 1, NULL, &wfds, NULL, &tv);
        if (r <= 0) { lwip_close(s); return false; }
        int err = 0; socklen_t el = sizeof(err);
        lwip_getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &el);
        // connected or refused both prove the local stack is alive
        if (err != 0 && err != ECONNREFUSED) { lwip_close(s); return false; }
    } else if (r != 0 && errno != ECONNREFUSED) {
        lwip_close(s);
        return false;
    }
    lwip_close(s);
    return true;
}

// Active MQTT sessions run a 15 s keepalive, which already proves the full
// bidirectional WiFi path. Disconnected MQTT is never treated as a dead link
// (the broker may simply be down or unconfigured); it only falls back to ARP.
static bool nw_mqtt_connected(void) {
#if MQTT
    if (__atomic_load_n(&MQTTclient.connected, __ATOMIC_RELAXED)) return true;
#ifndef SENSORBOX_VERSION
    if (__atomic_load_n(&MQTTclientSmartEVSE.connected, __ATOMIC_RELAXED)) return true;
#endif
#endif
    return false;
}

struct nw_arp_ctx {
    esp_netif_t *esp_netif;
    ip4_addr_t gw;
    bool send_request;
    bool found;
};

static esp_err_t nw_arp_cb(void *arg) {
    nw_arp_ctx *ctx = static_cast<nw_arp_ctx *>(arg);
    struct netif *lwip_netif = static_cast<struct netif *>(esp_netif_get_netif_impl(ctx->esp_netif));
    if (!lwip_netif) {
        // Interface disappeared mid-call; don't false-trigger.
        ctx->found = true;
        return ESP_OK;
    }
    struct eth_addr *eth_ret = nullptr;
    const ip4_addr_t *ip_ret = nullptr;
    if (etharp_find_addr(lwip_netif, &ctx->gw, &eth_ret, &ip_ret) >= 0) {
        ctx->found = true;
    } else {
        ctx->found = false;
        if (ctx->send_request) {
            etharp_request(lwip_netif, &ctx->gw);
        }
    }
    return ESP_OK;
}

// Check whether the gateway has a stable lwIP ARP entry (executed safely on
// the tcpip_thread). Optionally triggers an ARP request on cache miss.
static bool nw_arp_check(esp_netif_t *netif, uint32_t gw_addr, bool send_request) {
    nw_arp_ctx ctx = {};
    ctx.esp_netif = netif;
    ctx.gw.addr = gw_addr;
    ctx.send_request = send_request;
    ctx.found = false;
    if (esp_netif_tcpip_exec(nw_arp_cb, &ctx) != ESP_OK) {
        return false;
    }
    return ctx.found;
}

static int nw_record_result(bool ok) {
    if (!ok) {
        nw_tcp_fails++;
        if (nw_tcp_fails >= 2) {
            uint32_t now = millis();
            // rate limit: at most one recovery per 60 s; keep nw_tcp_fails
            // armed while rate-limited so recovery fires promptly once the
            // cooldown expires if probes are still failing.
            if (nw_recoveries == 0 || (now - nw_last_recovery) > 60000) {
                nw_tcp_fails = 0;
                nw_recoveries++;
                nw_last_recovery = now;
                return 2;
            }
        }
    } else {
        nw_tcp_fails = 0;
        nw_tcp_ok++;
    }
    return 0;
}

int netwatchdog_tick(void) {
    nw_ticks++;
    if (WIFImode != 1 || !WiFi.isConnected()) {
        // not our watch; reset counters and wait a full interval after reconnect
        nw_tcp_fails = 0;
        nw_arp_pending = false;
        nw_arp_retried = false;
        nw_last_tcp = millis();
        return 0;
    }

    uint32_t now2 = millis();

    // Complete a deferred gateway ARP check after etharp_request() was sent
    // (non-blocking, and avoids false fails when an idle LAN's ARP entry ages out).
    if (nw_arp_pending) {
        if (nw_mqtt_connected()) {
            nw_arp_pending = false;
            nw_last_tcp = now2;
            return nw_record_result(true);
        }
        esp_netif_ip_info_t info;
        esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (!netif || esp_netif_get_ip_info(netif, &info) != ESP_OK || info.ip.addr == 0) {
            nw_arp_pending = false;
            nw_tcp_fails = 0;
            nw_last_tcp = now2;
            return 0;
        }
        if (info.gw.addr == 0 || info.gw.addr == info.ip.addr) {
            nw_arp_pending = false;
            nw_last_tcp = now2;
            return nw_record_result(true);
        }

        uint32_t elapsed = now2 - nw_arp_sent_ms;
        if (elapsed < 2000) {
            // Intermediate (~1 s) tick: finish early if the reply arrived, or
            // transmit one retry ARP request in case the initial frame was lost.
            bool send_retry = (!nw_arp_retried && elapsed >= 900);
            if (nw_arp_check(netif, info.gw.addr, send_retry)) {
                nw_arp_pending = false;
                nw_last_tcp = now2;
                return nw_record_result(true);
            }
            if (send_retry) {
                nw_arp_retried = true;
            }
            return 0;
        }

        nw_arp_pending = false;
        nw_last_tcp = now2;
        return nw_record_result(nw_arp_check(netif, info.gw.addr, false));
    }

    // Layered link probes every 20 s, one shared fail counter, 2 consecutive
    // failures = dead path:
    //   own station IP — loopback, no radio: catches lwIP/PCB/listener wedges
    //   gateway        — MQTT keepalive fast-path, else Layer-2 ARP check
    // No IP: not an error here — the WiFi-stall detector owns that state.
    if (now2 - nw_last_tcp >= 20000) {
        nw_last_tcp = now2;
        esp_netif_ip_info_t info;
        esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (!netif || esp_netif_get_ip_info(netif, &info) != ESP_OK || info.ip.addr == 0) {
            nw_tcp_fails = 0;
            return 0;
        }

        if (!nw_tcp_test(info.ip.addr)) {
            return nw_record_result(false);
        }

        if (!nw_mqtt_connected() && info.gw.addr != 0 && info.gw.addr != info.ip.addr) {
            if (!nw_arp_check(netif, info.gw.addr, true)) {
                nw_arp_pending = true;
                nw_arp_retried = false;
                nw_arp_sent_ms = millis();
                return 0;
            }
        }

        return nw_record_result(true);
    }

    return 0;
}
#endif // SMARTEVSE_VERSION
