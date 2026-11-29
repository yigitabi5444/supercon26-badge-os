#define AM_HOME_DRIVER_NO_MAIN
#include "home_apps_driver.c"
#include "../include/badge/face_pack.h"
#include "../include/badge/face_store.h"

int main(int argc,char **argv)
{
    assert(argc==5);volume=argv[1];assert(am_openssl_crypto(argv[2],&real_crypto)==AM_OK);
    reset();mount_result=ESP_OK;
    if(!strcmp(argv[3],"decoder")) {
        uint8_t bytes[BADGE_FACE_PACK_MAX_BYTES+1],saved[BADGE_FACE_PACK_MAX_BYTES];
        char path[512];snprintf(path,sizeof path,"%s/payload.bin",argv[4]);FILE *f=fopen(path,"rb");assert(f);
        size_t n=fread(bytes,1,sizeof bytes,f);assert(feof(f) && !fclose(f) && n<=BADGE_FACE_PACK_MAX_BYTES);
        badge_face_pack_t pack;assert(badge_face_pack_decode(bytes,n,&pack));memcpy(saved,bytes,n);
        for(size_t i=0;i<n;i++){assert(!badge_face_pack_decode(bytes,i,&pack));assert(!pack.count);}
        bytes[n]=0;assert(!badge_face_pack_decode(bytes,n+1,&pack));
        for(size_t i=0;i<n;i++) {
            bytes[i]^=0x80;
            if(badge_face_pack_decode(bytes,n,&pack))for(unsigned a=0;a<pack.count;a++)for(unsigned b=0;b<pack.faces[a].command_count;b++) {
                badge_face_command_t c;assert(badge_face_pack_command(&pack,a,b,&c));
            }
            bytes[i]=saved[i];
        }
        if(bytes[4]==1 && 2*n-8<=sizeof bytes) {
            memcpy(bytes+n,bytes+8,n-8);bytes[4]=2;assert(!badge_face_pack_decode(bytes,2*n-8,&pack));
        }
        puts("{\"decoder\":true}");
    } else if(!strcmp(argv[3],"read")) {
        uint8_t bytes[BADGE_FACE_PACK_MAX_BYTES+1];size_t size=123;scanning=true;
        bool loaded=app_manager_clock_faces_load(bytes+1,sizeof bytes-1,&size);scanning=false;
        assert(!filesystem_writes && !network_calls && allocs==frees && !launches && !deferred);
        const app_t *out[AM_NATIVE_COUNT];assert(inventory(out)==0);
        badge_face_pack_t pack;memset(&pack,0,sizeof pack);
        if(loaded)assert(size && badge_face_pack_decode(bytes+1,size,&pack));else assert(!size);
        printf("{\"loaded\":%s,\"size\":%zu,\"version\":\"%s\",\"allocs\":%u,\"writes\":%u}\n",
            loaded?"true":"false",size,loaded?pack.faces[0].version:"",allocs,filesystem_writes);
    } else if(!strcmp(argv[3],"actions") || !strcmp(argv[3],"remove")) {
        am_controller_t c;assert(am_target_start(&c)==AM_OK);
        unsigned id=7;assert(!strcmp(am_catalogue[id].id,"clock_faces"));
        am_action_t actions[4];size_t n=am_actions(id,&c.local[id],true,actions);
        assert(c.local[id].installed && n==3);
        for(size_t i=0;i<n;i++)assert(actions[i].kind!=AM_OPEN);
        assert(am_controller_action(&c,id,AM_OPEN)==AM_DISABLED && !launches && !host_live && !resolver_live);
        if(!strcmp(argv[3],"remove"))assert(am_controller_action(&c,id,AM_UNINSTALL)==AM_OK);
        assert(am_controller_shutdown(&c)==AM_OK && allocs==frees && !network_calls);
        puts("{\"actions\":3,\"opens\":0}");
    } else {
        am_workspace_t *work=calloc(1,sizeof *work);assert(work);am_host_t host;
        am_store_t s={.app_id="clock_faces",.runtime={"esp32s3","6.0.2","2.1.0",2},.work=work,.crypto=real_crypto};
        char root[AM_VFS_PATH_MAX];snprintf(root,sizeof root,"%s/clock_faces",volume);
        assert(am_host_io(&host,root,!strcmp(argv[3],"full")?64:0x100000,&s.io)==AM_OK);
        uint8_t manifest[4096],sig[128],payload[BADGE_FACE_PACK_MAX_BYTES];
        uint8_t *buffers[]={manifest,sig,payload};const size_t caps[]={sizeof manifest,sizeof sig,sizeof payload};size_t sizes[3];
        const char *names[]={"manifest.json","manifest.sig","payload.bin"};
        for(unsigned i=0;i<3;i++) {
            char path[512];snprintf(path,sizeof path,"%s/%s",argv[4],names[i]);FILE *f=fopen(path,"rb");assert(f);
            sizes[i]=fread(buffers[i],1,caps[i],f);assert(feof(f) && !fclose(f));
        }
        am_result_t r=am_store_install(&s,(am_package_t){{manifest,sizes[0]},{sig,sizes[1]},{payload,sizes[2]}});
        printf("{\"result\":%d}\n",r);free(work);
    }
    am_openssl_close(&real_crypto);return 0;
}
