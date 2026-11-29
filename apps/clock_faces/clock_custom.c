#include <stdio.h>
#include <time.h>
#include "badge/badge.h"
#include "badge/face_pack.h"
#include "clock_draw.h"

_Static_assert(BADGE_FACE_WIDTH == W && BADGE_FACE_HEIGHT == H, "Clock face coordinates must match the display");

static void circle(clock_rect_t r, int x, int y, int radius, int width, bool ink)
{
    for (int ring = 0; ring < width; ring++) {
        int a = radius - ring, b = 0, delta = 1 - a;
        while (b <= a) {
            const int edge[8][2] = {{a,b},{b,a},{-a,b},{-b,a},{a,-b},{b,-a},{-a,-b},{-b,-a}};
            for (int point = 0; point < 8; point++)
                clock_fill(r, x + edge[point][0], y + edge[point][1], 1, 1, ink);
            if (delta < 0) delta += 2 * b + 3;
            else { delta += 2 * (b - a) + 5; a--; }
            b++;
        }
    }
}

static const char *binding(const badge_face_command_t *c, const struct tm *t, char value[12])
{
    static const char *const formats[] = {
        [BADGE_FACE_TIME] = "%H:%M",
        [BADGE_FACE_DATE] = "%Y-%m-%d",
        [BADGE_FACE_WEEKDAY] = "%A",
        [BADGE_FACE_HOUR] = "%H",
        [BADGE_FACE_MINUTE] = "%M",
    };
    if (c->binding == BADGE_FACE_LITERAL) return c->text;
    if (c->binding >= sizeof formats / sizeof formats[0] || !t ||
        !strftime(value, 12, formats[c->binding], t)) return "--";
    return value;
}

void clock_draw_custom(clock_rect_t area, const badge_face_pack_t *pack, unsigned face,
                       int mode, const clock_time_t *time)
{
    bool inverse = mode == 1;
    box(area.x, area.y, area.w, area.h, inverse);
    clock_rect_t r = clock_fit(area);
    for (unsigned i = 0; i < pack->faces[face].command_count; i++) {
        badge_face_command_t c;
        if (!badge_face_pack_command(pack, face, i, &c)) return;
        bool ink = (c.ink != 0) != inverse;
        switch (c.op) {
        case BADGE_FACE_RECT: clock_fill(r, c.x, c.y, c.w, c.h, ink); break;
        case BADGE_FACE_LINE: clock_line(r, c.x, c.y, c.w, c.h, c.scale, ink); break;
        case BADGE_FACE_CIRCLE: circle(r, c.x, c.y, c.w, c.scale, ink); break;
        case BADGE_FACE_TEXT: {
            char value[12];
            clock_label(r, binding(&c, time->local, value), c.x, c.y, c.scale * 8, CLOCK_START, ink);
            break;
        }
        case BADGE_FACE_PROGRESS: {
            int minute = time->local ? time->local->tm_min : 0, duration = 60;
            if (c.binding == BADGE_FACE_DAY_PROGRESS) {
                if (time->local) minute += time->local->tm_hour * 60;
                duration = 1440;
            }
            clock_fill(r, c.x, c.y, c.w * minute / duration, c.h, ink);
            clock_outline(r, c.x, c.y, c.w, c.h, 1, ink);
            break;
        }
        }
    }
}
