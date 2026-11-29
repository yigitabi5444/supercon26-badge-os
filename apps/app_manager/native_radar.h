#pragma once
#include "native_host.h"
#include "badge_radar_api.h"

typedef struct {
    void *context;
    am_result_t (*begin)(void *);
    int32_t (*ranges)(void *,badge_radar_range_t *,uint32_t);
    int32_t (*identity)(void *,uint8_t *,char *);
    int32_t (*name)(void *,const uint8_t *,char *);
    int32_t (*always_on)(void *);
    int32_t (*set_always_on)(void *,uint32_t);
    void (*finish)(void *);
} am_native_radar_t;
extern const am_native_radar_t am_native_radar_target;
am_result_t am_native_host_start_radar(const am_native_radar_t *);
am_result_t app_manager_launch_radar_snapshot(const uint8_t *,size_t,const am_metadata_t *,const am_native_radar_t *);
