#pragma once
#include "badge_messages_api.h"
// Append-only extension. The installed 116-byte Messages API and its header stay frozen.
typedef struct {
    badge_messages_api_t messages;
    int32_t (*activity_get)(void *);
    int32_t (*activity_save)(void *,uint32_t); //0 app-only,1 Always on; checked Save, no arbitrary key
} badge_messages_options_api_t;
_Static_assert(offsetof(badge_messages_options_api_t,activity_get)==sizeof(badge_messages_api_t),"Frozen Messages prefix");
#if UINTPTR_MAX==UINT32_MAX
_Static_assert(sizeof(badge_messages_options_api_t)==124,"Messages activity extension");
#endif
