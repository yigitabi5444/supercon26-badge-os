#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#endif
#define main unused_transaction_vectors
#include "native_controller_driver.c"
#undef main
#include <pthread.h>
#if defined(__APPLE__)
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#endif
#include "badge/badge.h"
#include "native_radar.h"
#include "badge/ranging.h"
#include "../../..//components/os/ranging_private.h"
#include "native_video.h"
#include "native_host_double.h"

#include "esp_elf.h"
static const char *test_action;
static unsigned radio_mask,cfg_writes;
static bool save_ok=true,radio_pref[2];
int cfg_get(const char *key,char *out,int cap)
{
    if(!strcmp(key,"name"))return snprintf(out,cap,"DEMO");
    unsigned i=!strcmp(key,"message_mode");if(!radio_pref[i]){out[0]=0;return -1;}
    return snprintf(out,cap,"always");
}
bool cfg_set(const char *key,const char *value)
{cfg_writes++;if(!save_ok)return false;radio_pref[!strcmp(key,"message_mode")]=!strcmp(value,"always");return true;}
void ranging_radio_set(unsigned mask){radio_mask=mask;}
void ranging_radio_stop(void){radio_mask=0;}
bool ranging_running(void){return (radio_mask&RNG_RADAR)!=0;}
void ranging_me(uint8_t mac[6]){memset(mac,1,6);}
int ranging_get(range_t *out,int cap){(void)out;(void)cap;return 0;}
bool ranging_name(const uint8_t *mac,char *name){(void)mac;name[0]=0;return false;}
static fixture_t *running;
static unsigned loader_inits,loader_deinits;
static uintptr_t (*resolver)(const char *);
const app_t *const apps[]={NULL};const int napps=0;
void icon_base(int x,int y){(void)x;(void)y;}
void app_manager_ui(void){assert(0);}
int radar_test_main(int,char **);
void radar_test_memory(void);
am_result_t am_video_asset_read(const am_video_asset_t *a,uint32_t o,uint8_t *p,size_t n)
{(void)a;(void)o;(void)p;(void)n;assert(0);return AM_DISABLED;}
bool am_video_asset_live(const am_video_asset_t *a){(void)a;assert(0);return false;}
void elf_set_symbol_resolver(uintptr_t (*fn)(const char *))
{assert(!resolver);resolver=fn;assert(resolver("badge_app_get_api")==((uintptr_t)badge_app_get_api));assert(!resolver("messaging_snapshot"));}
void elf_reset_symbol_resolver(void){assert(resolver);resolver=NULL;}
int esp_elf_init(esp_elf_t *elf){assert(resolver);elf->initialized=1;loader_inits++;return 0;}
int esp_elf_relocate(esp_elf_t *elf,const uint8_t *data,size_t size)
{assert(elf->initialized && data && size>1000 && size<=65536);return 0;}
int esp_elf_request(esp_elf_t *elf,int mode,int argc,char **argv)
{assert(elf->initialized && !mode && !argc && !argv);if(!strcmp(test_action,"open-save")){nh_press(BTN_MINUS);nh_press(BTN_PLUS);nh_press(BTN_B);nh_press(BTN_B);}
    else if(!strcmp(test_action,"open-cancel")){nh_press(BTN_MINUS);nh_press(BTN_PLUS);nh_press(BTN_MINUS);nh_press(BTN_B);}
    else if(!strcmp(test_action,"open-fail")){save_ok=false;nh_press(BTN_MINUS);nh_press(BTN_PLUS);nh_press(BTN_B);nh_press(BTN_MINUS);nh_press(BTN_B);}
    else nh_press(BTN_B);
    assert(radar_test_main(0,NULL)==0);return 0;}
void esp_elf_deinit(esp_elf_t *elf){assert(elf->initialized);elf->initialized=0;loader_deinits++;}
static void register_memory(void)
{
#if defined(__APPLE__)
    size_t n=pthread_get_stacksize_np(pthread_self());uintptr_t high=(uintptr_t)pthread_get_stackaddr_np(pthread_self());
    nh_memory((void *)(high-n),n,NH_DRAM,true);
    const char *segments[]={"__TEXT","__TEXT","__TEXT","__DATA","__DATA_CONST"};
    const char *sections[]={"__cstring","__asan_cstring","__const","__const","__const"};
    for(unsigned i=0;i<5;i++){unsigned long size=0;const uint8_t *p=getsectiondata(&_mh_execute_header,segments[i],sections[i],&size);
        if(p && size)nh_memory(p,size,NH_DROM,false);}
#else
    uintptr_t here=(uintptr_t)&here;nh_memory((void *)(here-65536),131072,NH_DRAM,true);
    extern char __executable_start,etext;nh_memory(&__executable_start,(size_t)(&etext-&__executable_start),NH_DROM,false);
#endif
    radar_test_memory();memset(fb,0xa5,TOP*(W/8));
}
static am_result_t launch_radar(void *ctx,const uint8_t *copy,size_t size,const am_metadata_t *meta)
{
    fixture_t *f=ctx;assert(!f->deferred && f->controller->lease.owner && f->host.lock_fd>=0 && !strcmp(meta->id,"radar"));
    nh_reset();register_memory();running=f;
    am_result_t r=app_manager_launch_radar_snapshot(copy,size,meta,&am_native_radar_target);
    assert(r==AM_OK && am_native_host_good_return() && !nh_resident_tasks);
    if(!strcmp(test_action,"open-save"))assert(radio_mask==RNG_RADAR && cfg_writes==1);
    else assert(!radio_mask && cfg_writes==(!strcmp(test_action,"open-fail")));
    f->launched++;return r;
}
static am_result_t stop_host(void *ctx){(void)ctx;return app_manager_quiesce_snapshot();}
int main(int argc,char **argv)
{
    assert(argc==6); // root public raw-key assets action mode resident-message-store.dat ID
    test_action=argv[5];
    if(!strcmp(test_action,"uninstall"))radio_pref[0]=true;
    ranging_start();
    fixture_t f={.root=argv[1],.key=argv[2],.folder=argv[4],.multiple=true};am_controller_t c;f.controller=&c;
    uint8_t key[65];FILE *file=fopen(argv[3],"rb");assert(file && fread(key,1,65,file)==65 && fgetc(file)==EOF);fclose(file);
    const am_source_config_t config={.public_key=key,.key_size=65,
        .manifest_url="https://packages.example/manifest.json",.signature_url="https://packages.example/manifest.sig",
        .payload_url="https://packages.example/module.elf"};
    f.online=!strcmp(argv[5],"install") || !strcmp(argv[5],"update");
    f.source.config=&config;f.source.bytes=calloc(1,sizeof *f.source.bytes);assert(f.source.bytes);
    f.input=calloc(1,sizeof *f.input);assert(f.input);
    const am_platform_t p={.context=&f,.assigned=true,.open=open_store,.close=close_store,.select=select_app,
        .incoming=incoming,.fetch=fetch,.allocate=allocate,.free=release,.home_mode=mode,.home_request=requested,
        .home_end=end,.launch=launch_radar,.quiesce=stop_host};
    am_result_t r=am_controller_init(&c,p,(am_runtime_t){"esp32s3","6.0.2","2.1.0",2});
    unsigned id=0;for(;id<AM_COUNT;id++)if(!strcmp(am_catalogue[id].id,"radar"))break;assert(id<AM_COUNT);
    if(r==AM_OK)r=am_controller_action(&c,id,!strcmp(argv[5],"open") || !strncmp(argv[5],"open-",5)?AM_OPEN:
        !strcmp(argv[5],"update")?AM_UPDATE:!strcmp(argv[5],"uninstall")?AM_UNINSTALL:AM_INSTALL);
    bool installed=c.local[id].installed;
    if(!strcmp(test_action,"uninstall"))assert(radio_pref[0] && !cfg_writes && radio_mask==RNG_RADAR);
    assert(am_controller_shutdown(&c)==AM_OK && !c.execution_copy && !c.lease.owner && !f.deferred);
    assert(f.allocated==f.freed && !resolver && loader_inits==loader_deinits);
    assert(atomic_load(&nh_tasks_created)==atomic_load(&nh_tasks_deleted));
    printf("{\"result\":%d,\"installed\":%s,\"launched\":%u,\"reset\":false}\n",r,installed?"true":"false",f.launched);
    free(f.input);free(f.source.bytes);return 0;
}

int esp_elf_relocate_source(esp_elf_t *e,const elf_source_t *s) {(void)e;(void)s;assert(0);return -1;}

size_t am_home_apps_inventory(const app_t **out,size_t capacity)
{(void)out;(void)capacity;assert(!"Home provider is outside this sealed app fixture");return 0;}
