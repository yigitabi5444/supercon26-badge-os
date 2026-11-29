#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    BADGE_FACE_PACK_MAX_BYTES=8192, BADGE_FACE_PACK_MAX_FACES=4,
    BADGE_FACE_MAX_COMMANDS=32, BADGE_FACE_WIDTH=960, BADGE_FACE_HEIGHT=672,
    BADGE_FACE_PACK_HEADER_BYTES=8, BADGE_FACE_HEADER_BYTES=92, BADGE_FACE_COMMAND_BYTES=40,
    BADGE_FACE_DEFAULT_NONE=255
};
enum badge_face_op { BADGE_FACE_RECT=1, BADGE_FACE_LINE, BADGE_FACE_CIRCLE, BADGE_FACE_TEXT, BADGE_FACE_PROGRESS };
enum badge_face_binding {
    BADGE_FACE_LITERAL, BADGE_FACE_TIME, BADGE_FACE_DATE, BADGE_FACE_WEEKDAY,
    BADGE_FACE_HOUR, BADGE_FACE_MINUTE, BADGE_FACE_SECOND, // SECOND reserved in V1.
    BADGE_FACE_DAY_PROGRESS, BADGE_FACE_HOUR_PROGRESS, BADGE_FACE_MINUTE_PROGRESS // MINUTE_PROGRESS reserved in V1.
};
typedef struct {
    const char *id,*name,*author,*version;
    uint16_t commands_offset;
    uint8_t command_count,preset;
} badge_face_t;
typedef struct {
    const uint8_t *data;size_t size;
    uint8_t count,default_face;
    badge_face_t faces[BADGE_FACE_PACK_MAX_FACES];
} badge_face_pack_t;
typedef struct {
    uint8_t op,ink,scale,binding;
    uint16_t x,y,w,h;
    const char *text;
} badge_face_command_t;

// BCF1 little-endian bytes, never native structs. The view borrows its input.
// decode validates every command; out may be NULL for preactivation validation.
bool badge_face_pack_decode(const uint8_t *,size_t,badge_face_pack_t *out);
bool badge_face_pack_command(const badge_face_pack_t *,unsigned face,unsigned command,badge_face_command_t *out);
