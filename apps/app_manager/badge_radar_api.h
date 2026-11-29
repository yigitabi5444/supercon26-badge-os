#pragma once
#include <stddef.h>
#include "badge_native_api.h"

enum { BADGE_RADAR_RANGES=1024, BADGE_RADAR_NAME=13, BADGE_RADAR_EXIT=-2 };
typedef struct {
    uint8_t a[6],b[6];
    int16_t cm;
    uint32_t age_ms;
} badge_radar_range_t;
// Radar only; copied bounded data, the same ABI2 prefix and sole resolver.
typedef struct {
    badge_native_api_t base;
    int32_t (*ranges)(void *,badge_radar_range_t *,uint32_t);
    int32_t (*identity)(void *,uint8_t *,char *); // exactly6 MAC bytes and13 name bytes
    int32_t (*name)(void *,const uint8_t *,char *); // copied6-byte identity,13-byte result
    int32_t (*always_on)(void *);
    int32_t (*set_always_on)(void *,uint32_t); // only0/1, checked persistent Save
    void (*keys)(void *,const char *,const char *,const char *,const char *);
    int32_t (*button)(void *,uint32_t,uint32_t); // <=100ms; last argument enables normal B/Home exit
} badge_radar_api_t;
_Static_assert(sizeof(badge_radar_range_t)==20,"Radar copied range layout");
_Static_assert(offsetof(badge_radar_api_t,ranges)==sizeof(badge_native_api_t),"Native prefix unchanged");
#if UINTPTR_MAX==UINT32_MAX
_Static_assert(sizeof(badge_radar_api_t)==100,"ESP32-S3 Radar extension");
#endif
