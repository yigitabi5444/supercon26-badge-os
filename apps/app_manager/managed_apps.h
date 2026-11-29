#pragma once
#include <stdbool.h>
#include <string.h>
#include "txn.h"
#include "include/badge/face_pack.h"

static inline bool am_data_id(const char *id)
{ return id && !strcmp(id,"clock_faces"); }
static inline size_t am_payload_limit(const char *id)
{ return am_data_id(id)?BADGE_FACE_PACK_MAX_BYTES:id && !strcmp(id,"doom")?AM_DOOM_PAYLOAD_MAX:AM_PAYLOAD_MAX; }

// Curated identities only. Namespace strings are never derived from package input.
static inline const char *am_managed_namespace(const char *id)
{
    if(id && !strcmp(id,"aliens"))return "/appstore/aliens";
    if(id && !strcmp(id,"rocks"))return "/appstore/rocks";
    if(id && !strcmp(id,"video"))return "/appstore/video";
    if(id && !strcmp(id,"codex_board"))return "/appstore/codex_board";
    if(id && !strcmp(id,"hackaday"))return "/appstore/hackaday";
    if(id && !strcmp(id,"messaging"))return "/appstore/messaging";
    if(id && !strcmp(id,"doom"))return "/appstore/doom";
    if(id && !strcmp(id,"radar"))return "/appstore/radar";
    if(am_data_id(id))return "/appstore/clock_faces";
    return NULL;
}
static inline bool am_managed_id(const char *id)
{ return am_managed_namespace(id)!=NULL; }
