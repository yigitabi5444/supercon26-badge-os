// Ranging (Radar and any app): badges running badge os find each other (ESP-NOW beacons, channel 1) and measure
// their distance with Wi-Fi FTM (802.11mc round-trip time); each badge shares its own ranges, so you also get the
// distances between others. Each feature defaults to app-only; its Options can enable Always on. Every ranging_start
// resume respects that saved policy (APSTA, hidden SoftAP as the FTM responder, ESP-NOW on channel 1).
// Don't use ESP-NOW yourself while it runs; wifi_on/wifi_connect stop it first. Background: apps/radar/RADAR_RESEARCH.md.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t a[6], b[6]; // a measured b; a = ranging_me() for this badge's own ranges
    int16_t cm;         // distance, -1 = b heard but not measured yet; FTM: ~1-2 m typical error, 5-10 m outliers
    uint32_t age_ms;    // age of cm (or of the last beacon while cm is -1)
} range_t;

void ranging_start(void);
void ranging_stop(void);
bool ranging_running(void); // actual service state, including temporary Wi-Fi/Pong takeovers
bool ranging_always_on(void); // Radar preference; unset/unknown means app-only
bool ranging_set_always_on(bool enabled); // explicit Save only; false leaves the active preference unchanged
void ranging_radar(bool active); // Radar lifetime; leaving closes app-only ranging without touching another radio owner
int ranging_get(range_t *out, int max); // pairs heard of in the last 30 s; returns how many it wrote
void ranging_me(uint8_t mac[6]);        // this badge's id: its Wi-Fi station MAC (what other badges list it as)
bool ranging_name(const uint8_t mac[6], char name[13]); // that badge's username from Settings, false if none (yet)
void badge_id(char id[5]); // this badge's 4-hex-digit id, e.g. "9FCC": the last two bytes of ranging_me()

// Messages has its own preference and trusted foreground permission; sharing/relay is independent.
bool ranging_messages_always_on(void);
bool ranging_set_messages_always_on(bool enabled);
void ranging_messages(bool active);
