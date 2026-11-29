#pragma once
#include <stdarg.h>
#ifdef __XTENSA__
static int math_errno;
int *__errno(void){return &math_errno;}
void *memset(void *out,int value,size_t n){volatile uint8_t *p=out;while(n--)*p++=(uint8_t)value;return out;}
void *memcpy(void *out,const void *in,size_t n){volatile uint8_t *p=out;const volatile uint8_t *q=in;while(n--)*p++=*q++;return out;}
int memcmp(const void *a,const void *b,size_t n){const uint8_t *p=a,*q=b;while(n--){if(*p!=*q)return *p-*q;p++;q++;}return 0;}
#else
#include <string.h>
#endif
static void append(char *out,size_t cap,size_t *at,char c){if(*at+1<cap)out[*at]=c;(*at)++;}
static void number(char *out,size_t cap,size_t *at,unsigned value)
{char digits[12];unsigned n=0;do{digits[n++]=(char)('0'+value%10);value/=10;}while(value);while(n)append(out,cap,at,digits[--n]);}
// Only the original Radar's bounded names, one-decimal metres and fixed ring labels.
static int radar_format(char *out,size_t cap,const char *format,...)
{
    va_list args;va_start(args,format);size_t at=0;
    for(;*format;format++) {
        if(*format!='%'){append(out,cap,&at,*format);continue;}
        format++;bool left=*format=='-';if(left)format++;
        unsigned width=0;while(*format>='0'&&*format<='9')width=width*10+(unsigned)(*format++-'0');
        if(*format=='.'){format++;while(*format>='0'&&*format<='9')format++;}
        if(*format=='s') {
            const char *s=va_arg(args,const char *);size_t n=0;while(s[n]&&n<64)n++;
            if(!left)for(size_t k=n;k<width;k++)append(out,cap,&at,' ');
            for(size_t k=0;k<n;k++)append(out,cap,&at,s[k]);
            if(left)for(size_t k=n;k<width;k++)append(out,cap,&at,' ');
        } else if(*format=='f'||*format=='g') {
            double value=va_arg(args,double);unsigned tenths=(unsigned)(value*10+0.5),whole=tenths/10;
            unsigned digits=1;for(unsigned v=whole;v>=10;v/=10)digits++;
            bool decimal=*format=='f'||tenths%10;
            for(unsigned k=digits+(decimal?2u:0u);k<width;k++)append(out,cap,&at,' ');
            number(out,cap,&at,whole);if(decimal){append(out,cap,&at,'.');append(out,cap,&at,(char)('0'+tenths%10));}
        }
    }
    va_end(args);if(cap)out[at<cap?at:cap-1]=0;return (int)at;
}
static const char *labels[4];
static void ui_keys(const char *a,const char *b,const char *c,const char *d)
{labels[0]=a;labels[1]=b;labels[2]=c;labels[3]=d;}
static void apply_keys(void){api->keys(api->base.context,labels[0],labels[1],labels[2],labels[3]);}
static void box(int x,int y,int w,int h,bool ink){api->base.box(api->base.context,x,y,w,h,ink);}
static void outline(int x,int y,int w,int h,int t){api->base.outline(api->base.context,x,y,w,h,t,1);}
static void text(int x,int y,int scale,const char *s,bool ink){api->base.text(api->base.context,x,y,scale,s,ink);}
static void ui_frame(int n){(void)n;api->base.submit_frame(api->base.context);}
static void ui_close(void){api->base.frame_idle(api->base.context);}
static void ui_wipe(void){api->base.wipe(api->base.context);}
static bool modal_begin(void)
{
    ui_close();
    while(!api->base.begin_frame(api->base.context)) {
        if(api->button(api->base.context,20,0)==BADGE_RADAR_EXIT)return false;
    }
    api->base.clear(api->base.context);apply_keys();return true;
}
static void ui_info(void)
{
    ui_keys(NULL,NULL,NULL,"Back");if(!modal_begin())return;
    text(32,TOP+40,4,"Radar",true);
    text(32,TOP+112,2,"Find nearby badge os badges using Wi-Fi FTM.",true);
    text(32,TOP+152,2,"Distances are approximate; a map needs 3+ badges.",true);
    text(32,TOP+216,2,"Badge OS; apps/radar/radar.c (GPL-2.0)",true);
    ui_frame(1);ui_close();
    int key;do{key=api->button(api->base.context,100,0);}while(key==-1);
}
static void radar_options(void)
{
    bool staged=api->always_on(api->base.context)!=0;const char *status=NULL;
    for(;;) {
        ui_keys("Previous","Cancel","Next","Save and Exit");if(!modal_begin())return;
        text(32,TOP+32,4,"Radar activity",true);
        const char *choices[]={"Always on","Only in Radar"};
        for(int i=0;i<2;i++) {
            int y=TOP+112+i*112;outline(32,y,W-64,88,staged==(i==0)?4:1);
            text(64,y+28,4,choices[i],true);
        }
        text(32,TOP+376,2,"Always on continues even if Radar is removed.",true);
        text(32,TOP+408,2,"Only in Radar stops it outside the app.",true);
        if(status)text(32,H-72,2,status,true);
        ui_frame(1);ui_close();
        int button;do{button=api->button(api->base.context,100,0);}while(button==-1);
        if(button==BTN_MINUS||button==BADGE_RADAR_EXIT)return;
        if(button==BTN_PLUS||button==BTN_A){staged=!staged;status=NULL;}
        else if(button==BTN_B){if(api->set_always_on(api->base.context,staged))return;status="Could not save. Try again or Cancel.";}
    }
}

#define snprintf radar_format
