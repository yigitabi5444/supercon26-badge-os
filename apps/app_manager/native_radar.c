// Radar-only bounded copies. No module pointers survive a callback or host teardown.
#include <string.h>
#include "esp_memory_utils.h"
#include "badge/badge.h"
#include "native_radar_private.h"
#include "native_host_private.h"

static struct { am_native_radar_t io;badge_radar_api_t api;bool bound;char labels[4][21]; } radar;
static bool access(void *ctx,bool frame)
{return radar.bound && am_native_access(ctx,AM_NATIVE_RADAR,frame);}
static bool writable(const void *p,size_t n)
{
    uintptr_t first=(uintptr_t)p;if(!first || !n || first>UINTPTR_MAX-(n-1))return false;
    const void *last=(const void *)(first+n-1);
    return esp_ptr_byte_accessible(p) && esp_ptr_byte_accessible(last) &&
        ((esp_ptr_in_dram(p)&&esp_ptr_in_dram(last))||(esp_ptr_external_ram(p)&&esp_ptr_external_ram(last)));
}
static bool readable(const void *p,size_t n)
{
    uintptr_t first=(uintptr_t)p;if(!first || !n || first>UINTPTR_MAX-(n-1))return false;
    const void *last=(const void *)(first+n-1);
    return writable(p,n)||(esp_ptr_in_drom(p)&&esp_ptr_in_drom(last));
}
static int32_t ranges(void *ctx,badge_radar_range_t *out,uint32_t count)
{
    if(!access(ctx,false))return -1;
    if(!count || count>BADGE_RADAR_RANGES || (uintptr_t)out%_Alignof(badge_radar_range_t) ||
       !writable(out,count*sizeof *out)){am_native_fault();return -1;}
    int32_t n=radar.io.ranges(radar.io.context,out,count);
    if(n<0 || (uint32_t)n>count){am_native_fault();return -1;}return n;
}
static int32_t identity(void *ctx,uint8_t *mac,char *name)
{
    if(!access(ctx,false))return 0;
    if(!writable(mac,6)||!writable(name,13)){am_native_fault();return 0;}
    int32_t result=radar.io.identity(radar.io.context,mac,name);name[12]=0;return result==1;
}
static int32_t name(void *ctx,const uint8_t *mac,char *out)
{
    if(!access(ctx,false))return 0;
    if(!readable(mac,6)||!writable(out,13)){am_native_fault();return 0;}
    uint8_t copy[6];memcpy(copy,mac,6);int32_t result=radar.io.name(radar.io.context,copy,out);out[12]=0;return result==1;
}
static int32_t always_on(void *ctx){return access(ctx,false)?radar.io.always_on(radar.io.context):0;}
static int32_t set_always_on(void *ctx,uint32_t enabled)
{
    if(!access(ctx,false))return 0;
    if(enabled>1){am_native_fault();return 0;}
    return radar.io.set_always_on(radar.io.context,enabled)==1;
}
static void keys(void *ctx,const char *a,const char *b,const char *c,const char *d)
{
    if(!access(ctx,true))return;
    const char *values[]={a,b,c,d};char copied[4][21]={{0}};
    for(unsigned i=0;i<4;i++)if(values[i]) {
        unsigned n=0;
        for(;n<=20;n++) {
            uintptr_t start=(uintptr_t)values[i];
            if(start>UINTPTR_MAX-n || !readable((const void *)(start+n),1)){am_native_fault();return;}
            copied[i][n]=values[i][n];if(!copied[i][n])break;
        }
        if(n>20){am_native_fault();return;}
    }
    memcpy(radar.labels,copied,sizeof copied);
    ui_keys(radar.labels[0],radar.labels[1],radar.labels[2],radar.labels[3]);
}
static int32_t button(void *ctx,uint32_t timeout,uint32_t home_on_b)
{
    if(!access(ctx,false))return BADGE_RADAR_EXIT;
    if(timeout>100 || home_on_b>1){am_native_fault();return BADGE_RADAR_EXIT;}
    int key=am_native_key(ctx,timeout,false,false);
    if(home_on_b && key==BTN_B)am_native_exit();
    return key<-1?BADGE_RADAR_EXIT:key;
}
am_result_t am_radar_bind(const am_native_radar_t *io,const badge_native_api_t *base)
{
    if(!io||!base||!io->begin||!io->ranges||!io->identity||!io->name||!io->always_on||!io->set_always_on||!io->finish)return AM_DISABLED;
    if(radar.bound)return AM_BUSY;
    am_result_t result=io->begin(io->context);if(result!=AM_OK){io->finish(io->context);return result;}
    radar.io=*io;radar.bound=true;
    radar.api=(badge_radar_api_t){.base=*base,.ranges=ranges,.identity=identity,.name=name,
        .always_on=always_on,.set_always_on=set_always_on,.keys=keys,.button=button};
    radar.api.base.struct_size=sizeof radar.api;return AM_OK;
}
const badge_native_api_t *am_radar_get(uint32_t minimum)
{return radar.bound && (minimum<=sizeof(badge_native_api_t)||minimum==sizeof radar.api)?&radar.api.base:NULL;}
void am_radar_end(void)
{
    if(radar.bound)radar.io.finish(radar.io.context);
    radar.io=(am_native_radar_t){0};radar.bound=false;ui_keys(NULL,NULL,NULL,NULL);
}
