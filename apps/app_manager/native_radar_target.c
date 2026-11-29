#include <stdio.h>
#include <string.h>
#include "badge/badge.h"
#include "badge/ranging.h"
#include "native_radar.h"

_Static_assert(sizeof(range_t)==sizeof(badge_radar_range_t),"Copied Radar range size");
static uint8_t own_mac[6];
static char own_name[13];
static am_result_t begin(void *ctx)
{
    (void)ctx;ranging_radar(true);
    if(!ranging_running())return AM_IO;
    ranging_me(own_mac);
    if(cfg_get("name",own_name,sizeof own_name)<=0)snprintf(own_name,sizeof own_name,"%02X%02X",own_mac[4],own_mac[5]);
    return AM_OK;
}
static int32_t ranges(void *ctx,badge_radar_range_t *out,uint32_t count)
{
    (void)ctx;
    // memcpy in ranging_get writes bytes; the public value layouts are identical and checked above.
    return ranging_get((range_t *)(void *)out,(int)count);
}
static int32_t identity(void *ctx,uint8_t *mac,char *name)
{(void)ctx;memcpy(mac,own_mac,6);memcpy(name,own_name,13);return 1;}
static int32_t name(void *ctx,const uint8_t *mac,char *out)
{
    (void)ctx;
    if(!memcmp(mac,own_mac,6))memcpy(out,own_name,13);
    else if(!ranging_name(mac,out))snprintf(out,13,"%02X%02X",mac[4],mac[5]);
    return 1;
}
static int32_t always_on(void *ctx){(void)ctx;return ranging_always_on();}
static int32_t set_always_on(void *ctx,uint32_t enabled){(void)ctx;return ranging_set_always_on(enabled!=0);}
static void finish(void *ctx){(void)ctx;ranging_radar(false);}
const am_native_radar_t am_native_radar_target={.begin=begin,.ranges=ranges,.identity=identity,.name=name,
    .always_on=always_on,.set_always_on=set_always_on,.finish=finish};
