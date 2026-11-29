#pragma once

#include <stdbool.h>
#include <time.h>
#include "badge/face_pack.h"

typedef struct { int x, y, w, h; } clock_rect_t;
enum { CLOCK_END, CLOCK_CENTER, CLOCK_START };
enum clock_typeface { CLOCK_MONO, CLOCK_HEAVY, CLOCK_SERIF };
enum { DIGITAL, ANALOG, MONOLITH, PIXEL_BLOCK, MERIDIAN, DAYLINE, SWITCHBOARD, CLOCK_BUILTINS };

typedef struct {
    const char *id, *name, *description;
    const char *modes[3];
} clock_face_t;

typedef struct {
    time_t now;
    const struct tm *local;
} clock_time_t;

extern const clock_face_t clock_faces[CLOCK_BUILTINS];
extern const char clock_credit[];

void clock_fill(clock_rect_t r, int x, int y, int w, int h, bool ink);
void clock_line(clock_rect_t r, int x0, int y0, int x1, int y1, int weight, bool ink);
void clock_label(clock_rect_t r, const char *s, int x, int y, int size, int align, bool ink);
void clock_invert(clock_rect_t r, int x, int y, int w, int h);
int clock_type_width(enum clock_typeface face, const char *s, int size);
void clock_type_label(clock_rect_t r, enum clock_typeface face, const char *s,
                      int x, int y, int size, int align, bool ink);
void clock_type_xor(clock_rect_t r, enum clock_typeface face, const char *s,
                    int x, int y, int size, int align);
void clock_outline(clock_rect_t r, int x, int y, int w, int h, int weight, bool ink);
clock_rect_t clock_fit(clock_rect_t area);
void clock_draw_face(clock_rect_t area, int face, int mode, const clock_time_t *time);
void clock_draw_icon(int face, int x, int y, bool ink, bool background);
void clock_draw_custom(clock_rect_t area, const badge_face_pack_t *pack, unsigned face,
                       int mode, const clock_time_t *time);
