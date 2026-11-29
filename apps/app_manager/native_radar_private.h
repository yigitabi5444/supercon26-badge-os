#pragma once
#include "native_radar.h"
am_result_t am_radar_bind(const am_native_radar_t *,const badge_native_api_t *);
const badge_native_api_t *am_radar_get(uint32_t);
void am_radar_end(void);
