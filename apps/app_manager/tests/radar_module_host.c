#define RADAR_HOST_TEST 1
#define main radar_test_main
#include "../modules/radar/radar.c"
#undef main
#include "native_host_double.h"
void radar_test_memory(void)
{
    nh_memory(rg,sizeof rg,NH_PSRAM,true);nh_memory(nd,sizeof nd,NH_PSRAM,true);
}
