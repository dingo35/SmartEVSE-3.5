// netwatchdog.h — one link watchdog, one recovery.
//
// Layered probes every 20 s (2 consecutive failures = dead path):
//   - TCP connect to our own station IP (lwIP loopback, no radio): catches
//     lwIP/PCB/listener wedges and socket exhaustion.
//   - Radio path to the gateway: skipped while an MQTT session is connected
//     (its 15 s keepalive already proves bidirectional radio reachability);
//     otherwise verified via lwIP ARP (etharp_find_addr / etharp_request).
//     Unlike TCP port 80, ARP is Layer 2 and cannot be dropped by router/IoT
//     VLAN firewalls. Cached ARP entries bound RX/full radio wedge detection
//     to lwIP's ARP_MAXAGE (~5.5 min worst case).
// A recovery is reported to the caller (netwatchdog_tick returns 2), which
// performs the single shared wifiDriverReload(). The WiFi-stall detector in
// network_common.cpp owns the "no IP at all" state; this watchdog only runs
// while the station is connected.
#ifndef NETWATCHDOG_H
#define NETWATCHDOG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Call from network_loop() once per second. Returns 2 when a recovery was
// triggered this call (for logging).
int netwatchdog_tick(void);
unsigned long netwatchdog_ticks(void);
void netwatchdog_selftest_counters(uint32_t *ok, uint32_t *fails, uint32_t *recoveries);
#ifdef __cplusplus
}
#endif
#endif // NETWATCHDOG_H
