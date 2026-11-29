#include <string.h>
#include "include/badge/face_pack.h"

static uint16_t word(const uint8_t *p)
{ return (uint16_t)p[0]|(uint16_t)p[1]<<8; }
static bool string(const uint8_t *p,size_t cap,bool required)
{
    size_t n=0;
    while(n<cap && p[n]) {
        if(p[n]<32 || p[n]>126)return false;
        n++;
    }
    if(n==cap || (required && !n))return false;
    for(;n<cap;n++)if(p[n])return false;
    return true;
}
static bool identifier(const char *s)
{
    if(strncmp(s,"custom-",7) || !s[7])return false;
    for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='_'||*s=='-'))return false;
    return true;
}
static bool rectangle(const badge_face_command_t *c)
{
    return c->w && c->h && (uint32_t)c->x+c->w<=BADGE_FACE_WIDTH &&
        (uint32_t)c->y+c->h<=BADGE_FACE_HEIGHT;
}
static bool command(const uint8_t *p,badge_face_command_t *out)
{
    badge_face_command_t c={p[0],p[1],p[2],p[3],word(p+4),word(p+6),word(p+8),word(p+10),(const char *)p+12};
    if(c.ink>1 || c.x>=BADGE_FACE_WIDTH || c.y>=BADGE_FACE_HEIGHT || !string(p+12,28,false))return false;
    if(c.op==BADGE_FACE_TEXT) {
        if(!c.scale || c.scale>16 || c.binding>BADGE_FACE_MINUTE || c.w || c.h ||
           (c.binding!=BADGE_FACE_LITERAL && c.text[0]))return false;
        static const uint8_t lengths[]={0,5,10,9,2,2,2};
        size_t n=c.binding?lengths[c.binding]:strlen(c.text);
        if(!n || (uint32_t)c.x+n*8*c.scale>BADGE_FACE_WIDTH ||
           (uint32_t)c.y+8*c.scale>BADGE_FACE_HEIGHT)return false;
    } else {
        if(c.text[0])return false;
        switch(c.op) {
        case BADGE_FACE_RECT:
            if(c.scale || c.binding || !rectangle(&c))return false;
            break;
        case BADGE_FACE_LINE:
            if(!c.scale || c.scale>8 || c.binding || (uint32_t)c.x+c.scale>BADGE_FACE_WIDTH ||
               (uint32_t)c.y+c.scale>BADGE_FACE_HEIGHT || (uint32_t)c.w+c.scale>BADGE_FACE_WIDTH ||
               (uint32_t)c.h+c.scale>BADGE_FACE_HEIGHT)return false;
            break;
        case BADGE_FACE_CIRCLE:
            if(!c.w || c.h || !c.scale || c.scale>8 || c.scale>c.w || c.binding ||
               c.x<c.w || c.y<c.w || (uint32_t)c.x+c.w>=BADGE_FACE_WIDTH ||
               (uint32_t)c.y+c.w>=BADGE_FACE_HEIGHT)return false;
            break;
        case BADGE_FACE_PROGRESS:
            if(c.scale || c.binding<BADGE_FACE_DAY_PROGRESS || c.binding>BADGE_FACE_HOUR_PROGRESS ||
               !rectangle(&c))return false;
            break;
        default:return false;
        }
    }
    if(out)*out=c;
    return true;
}
bool badge_face_pack_decode(const uint8_t *data,size_t size,badge_face_pack_t *out)
{
    if(out)memset(out,0,sizeof *out);
    if(!data || size<BADGE_FACE_PACK_HEADER_BYTES || size>BADGE_FACE_PACK_MAX_BYTES ||
       memcmp(data,"BCF1",4) || !data[4] || data[4]>BADGE_FACE_PACK_MAX_FACES ||
       (data[5]!=BADGE_FACE_DEFAULT_NONE && data[5]>=data[4]) || word(data+6))return false;
    badge_face_pack_t pack={.data=data,.size=size,.count=data[4],.default_face=data[5]};
    size_t pos=BADGE_FACE_PACK_HEADER_BYTES;
    for(unsigned i=0;i<pack.count;i++) {
        if(size-pos<BADGE_FACE_HEADER_BYTES)return false;
        const uint8_t *p=data+pos;
        if(!string(p,16,true) || !identifier((const char *)p) || !string(p+16,32,true) ||
           !string(p+48,24,true) || !string(p+72,16,true) || !p[88] || p[88]>BADGE_FACE_MAX_COMMANDS ||
           p[89] || word(p+90))return false;
        for(unsigned j=0;j<i;j++)if(!strcmp(pack.faces[j].id,(const char *)p))return false;
        for(const uint8_t *v=p+72;*v;v++)
            if(!((*v>='0'&&*v<='9')||(*v>='a'&&*v<='z')||(*v>='A'&&*v<='Z')||*v=='.'||*v=='_'||*v=='-'))return false;
        pos+=BADGE_FACE_HEADER_BYTES;
        pack.faces[i]=(badge_face_t){(const char *)p,(const char *)p+16,(const char *)p+48,
            (const char *)p+72,(uint16_t)pos,p[88],p[89]};
        size_t bytes=(size_t)p[88]*BADGE_FACE_COMMAND_BYTES;
        if(bytes>size-pos)return false;
        for(unsigned j=0;j<p[88];j++)if(!command(data+pos+j*BADGE_FACE_COMMAND_BYTES,NULL))return false;
        pos+=bytes;
    }
    if(pos!=size)return false;
    if(out)*out=pack;
    return true;
}
bool badge_face_pack_command(const badge_face_pack_t *pack,unsigned face,unsigned index,badge_face_command_t *out)
{
    if(!pack || !out || !pack->data || face>=pack->count || face>=BADGE_FACE_PACK_MAX_FACES ||
       index>=pack->faces[face].command_count)return false;
    size_t pos=pack->faces[face].commands_offset+(size_t)index*BADGE_FACE_COMMAND_BYTES;
    return pos<=pack->size && BADGE_FACE_COMMAND_BYTES<=pack->size-pos && command(pack->data+pos,out);
}
