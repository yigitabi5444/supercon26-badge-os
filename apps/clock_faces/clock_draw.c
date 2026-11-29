#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "badge/badge.h"
#include "clock_draw.h"

#define TAU 6.28318530718f
const char clock_credit[] = "by evren.builds V.0.1";
const clock_face_t clock_faces[CLOCK_BUILTINS] = {
    [DIGITAL] = {"digital", "Digital", "Classic seven-segment clock.", {"24-hour", "12-hour"}},
    [ANALOG] = {"analog", "Analog", "Classic round dial with minute ticks.", {"Paper", "Inverse"}},
    [MONOLITH] = {"monolith", "Monolith", "Oversized type and a quiet date line.", {"Paper", "Inverse"}},
    [PIXEL_BLOCK] = {"pixel-block", "Pixel Block", "Big bitmap digits. Always 24-hour.", {"Paper", "Inverse", "Dot grid"}},
    [MERIDIAN] = {"meridian", "Meridian", "Rectangular dial with fine hour marks.", {"Paper", "Inverse"}},
    [DAYLINE] = {"dayline", "Dayline", "Time and progress on a 24-hour scale.", {"Paper", "Inverse", "Quiet"}},
    [SWITCHBOARD] = {"switchboard", "Switchboard", "Time zones, calendar and three dials.", {"Paper", "Inverse", "World time"}},
};

static void format_date(const struct tm *t, const char *format, char *out, size_t size)
{
    if (!t || !strftime(out, size, format, t)) { snprintf(out, size, "--"); return; }
    for (char *p = out; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
}

static void format_zone(const struct tm *t, char zone[24], char offset[16])
{
    char name[12], raw[8];
    format_date(t, "%Z", name, sizeof name);
    if (t && strftime(raw, sizeof raw, "%z", t) == 5 && strcmp(raw, "+0000"))
        snprintf(offset, 16, "UTC%.3s:%.2s", raw, raw + 3);
    else snprintf(offset, 16, "%s", t ? "UTC" : "--");
    if (!strcmp(name, "UTC") || !strcmp(name, "GMT") || !strcmp(name, "--"))
        snprintf(zone, 24, "%s", offset);
    else snprintf(zone, 24, "%.9s / %s", name, offset);
}

static void format_time(const struct tm *t, bool h24, char out[6])
{
    if (!t) { memcpy(out, "--:--", 6); return; }
    int h = h24 ? t->tm_hour : (t->tm_hour + 11) % 12 + 1;
    out[0] = h < 10 && !h24 ? ' ' : '0' + h / 10;
    out[1] = '0' + h % 10;
    out[2] = ':';
    out[3] = '0' + t->tm_min / 10;
    out[4] = '0' + t->tm_min % 10;
    out[5] = 0;
}

static void disc(clock_rect_t r, int x, int y, int radius, bool ink)
{
    for (int row = -radius; row <= radius; row++) {
        int d = (int)sqrtf((float)(radius * radius - row * row));
        clock_fill(r, x - d, y + row, 2 * d + 1, 1, ink);
    }
}

static void radial(clock_rect_t r, int cx, int cy, float turn, int start, int end, int weight, bool ink)
{
    float s = sinf(turn * TAU), c = cosf(turn * TAU);
    clock_line(r, cx + lroundf(start * s), cy - lroundf(start * c),
               cx + lroundf(end * s), cy - lroundf(end * c), weight, ink);
}

static void seven_segment(clock_rect_t r, const char *time, bool ink)
{
    static const uint8_t mask[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
    static const int bars[7][4] = {{17,0,100,17},{117,17,17,88},{117,122,17,88},
                                 {17,210,100,17},{0,122,17,88},{0,17,17,88},{17,105,100,17}};
    for (int i = 0, x = 160; i < 5; i++) {
        if (i == 2) {
            clock_fill(r, x + 5, 282, 15, 15, ink);
            clock_fill(r, x + 5, 354, 15, 15, ink);
            x += 41;
        } else {
            int m = time[i] >= '0' && time[i] <= '9' ? mask[time[i] - '0'] : time[i] == '-' ? 0x40 : 0;
            for (int s = 0; s < 7; s++) if (m & (1 << s))
                clock_fill(r, x + bars[s][0], 220 + bars[s][1], bars[s][2], bars[s][3], ink);
            x += 155;
        }
    }
}

static void round_dial(clock_rect_t r, int x, int y, int radius, const struct tm *t, bool detailed, bool ink)
{
    int n = detailed ? 60 : 12;
    for (int i = 0; i < n; i++) {
        bool major = !detailed || i % 5 == 0;
        float turn = (float)i / n, angle = TAU * turn;
        radial(r, x, y, turn, radius * (major ? 87 : 95) / 100, radius, major ? 3 : 1, ink);
        if (detailed && major) {
            char hour[3];
            snprintf(hour, sizeof hour, "%d", i ? i / 5 : 12);
            int d = radius * 73 / 100;
            clock_type_label(r, CLOCK_MONO, hour, x + lroundf(d * sinf(angle)), y - lroundf(d * cosf(angle)) - 9,
                             24, CLOCK_CENTER, ink);
        }
    }
    if (!t) { clock_type_label(r, CLOCK_MONO, "--:--", x, y - 19, 35, CLOCK_CENTER, ink); return; }
    radial(r, x, y, (t->tm_hour % 12 + t->tm_min / 60.0f) / 12.0f, -radius / 20,
           radius * 53 / 100, radius < 75 ? 4 : 13, ink);
    radial(r, x, y, t->tm_min / 60.0f, -radius / 15, radius * 72 / 100, radius < 75 ? 2 : 6, ink);
    disc(r, x, y, radius < 75 ? 4 : 9, ink);
}

static const uint8_t blocks[][7] = {
    {14,27,27,27,27,27,14},{6,14,6,6,6,6,15},{14,27,3,6,12,24,31},{30,3,3,14,3,3,30},
    {6,14,26,26,31,2,2},{31,24,24,30,3,27,14},{14,24,24,30,27,27,14},{31,3,3,6,12,12,12},
    {14,27,27,14,27,27,14},{14,27,27,15,3,3,14},
};

static void pixel_digits(clock_rect_t r, int x, int y, int step, const char *time, bool ink, bool grid)
{
    for (; *time; time++) {
        if (*time == ':') {
            clock_fill(r, x, y + step * 2, step, step, ink);
            clock_fill(r, x, y + step * 4, step, step, ink);
            x += 2 * step;
            continue;
        }
        for (int row = 0; row < 7; row++) for (int col = 0; col < 5; col++) {
            unsigned mask = *time >= '0' && *time <= '9' ? blocks[*time - '0'][row] : row == 3 ? 31u : 0u;
            if (mask & (16u >> col)) clock_fill(r, x + col * step, y + row * step, step, step, ink);
            else if (grid) clock_fill(r, x + col * step + step / 2, y + row * step + step / 2, 2, 2, ink);
        }
        x += 6 * step;
    }
}

void clock_draw_icon(int face, int x, int y, bool ink, bool background)
{
    clock_rect_t r = {0, 0, W, H};
    clock_outline(r, x, y, 52, 52, 2, ink);
    if (face == ANALOG) {
        const struct tm t = {.tm_hour = 4, .tm_min = 42};
        round_dial(r, x + 26, y + 26, 18, &t, false, ink);
    } else if (face == MERIDIAN) {
        clock_outline(r, x + 8, y + 12, 36, 28, 2, ink);
        clock_line(r, x + 26, y + 26, x + 17, y + 19, 2, ink);
        clock_line(r, x + 26, y + 26, x + 31, y + 33, 3, ink);
    } else if (face == DAYLINE) {
        clock_outline(r, x + 8, y + 20, 36, 13, 2, ink);
        clock_fill(r, x + 8, y + 20, 26, 13, ink);
        clock_fill(r, x + 20, y + 27, 1, 4, background);
    } else if (face == SWITCHBOARD) {
        clock_fill(r, x + 6, y + 8, 40, 8, ink);
        for (int row = 0; row < 3; row++) for (int col = 0; col < 5; col++)
            if ((col + row * 3) % 3) clock_fill(r, x + 7 + 8 * col, y + 22 + 7 * row, 5, 4, ink);
    } else if (face == PIXEL_BLOCK) pixel_digits(r, x + 16, y + 12, 4, "1", ink, false);
    else clock_label(r, face == DIGITAL ? "24" : face == MONOLITH ? "16" : "*",
                     x + 26, y + 16, 20, CLOCK_CENTER, ink);
}

static void rectangular_dial(clock_rect_t r, const struct tm *t, const char *date, bool ink)
{
    const int cx = 480, cy = 334, rx = 432, ry = 291;
    clock_outline(r, cx - rx, cy - ry, 2 * rx, 2 * ry, 2, ink);
    clock_outline(r, cx - rx + 10, cy - ry + 10, 2 * rx - 20, 2 * ry - 20, 1, ink);
    for (int i = 0; i < 60; i++) {
        float angle = TAU * i / 60.0f, s = sinf(angle), c = cosf(angle);
        bool major = i % 5 == 0;
        int p = lroundf(fminf((rx - 18) / fabsf(s), (ry - 18) / fabsf(c)));
        int inset = major ? 39 : 26;
        int q = lroundf(fminf((rx - inset) / fabsf(s), (ry - inset) / fabsf(c)));
        clock_line(r, cx + lroundf(s * p), cy - lroundf(c * p),
                   cx + lroundf(s * q), cy - lroundf(c * q), major ? 3 : 1, ink);
        if (major) {
            char hour[3];
            snprintf(hour, sizeof hour, "%d", i ? i / 5 : 12);
            int n = lroundf(fminf((rx - 62) / fabsf(s), (ry - 62) / fabsf(c)));
            clock_type_label(r, CLOCK_SERIF, hour, cx + lroundf(s * n), cy - lroundf(c * n) - 12,
                             33, CLOCK_CENTER, ink);
        }
    }
    if (t) {
        for (int i = 0; i < 2; i++) {
            float turn = i ? t->tm_min / 60.0f : (t->tm_hour % 12 + t->tm_min / 60.0f) / 12.0f;
            float a = TAU * turn;
            int end = (int)fminf((rx - 96) / fabsf(sinf(a)), (ry - 91) / fabsf(cosf(a)));
            radial(r, cx, cy, turn, 0, end, i ? 5 : 15, ink);
        }
        disc(r, cx, cy, 11, ink);
    }
    // A date over a hand reverses against the ink without cutting holes in its silhouette.
    clock_type_xor(r, CLOCK_MONO, date, cx, 469, 25, CLOCK_CENTER);
}

static void day_bar(clock_rect_t r, int x, int y, int w, int h, int minute, bool ink)
{
    int fill = (w * minute + 720) / 1440;
    clock_fill(r, x, y, fill, h, ink);
    clock_outline(r, x, y, w, h, h > 64 ? 5 : 2, ink);
    for (int hour = 1; hour < 24; hour++) {
        int bx = hour * w / 24, depth = (hour % 6 == 0 ? 34 : hour % 3 == 0 ? 23 : 11);
        if (depth > h / 2) depth = h / 2;
        clock_fill(r, x + bx, y + h - depth, hour % 3 == 0 ? 2 : 1, depth - 2, bx < fill ? !ink : ink);
    }
}

static void dayline(clock_rect_t r, const char *date, const char *zone, const char *digits,
                    const char *elapsed, int minute, int mode, bool ink)
{
    clock_type_label(r, CLOCK_MONO, date, 59, 77, 24, CLOCK_START, ink);
    clock_type_label(r, CLOCK_MONO, zone, 901, 78, 22, CLOCK_END, ink);
    day_bar(r, 59, 145, 842, 226, minute, ink);
    for (int hour = 0; hour <= 24; hour += 3) {
        char mark[4];
        bool major = hour % 6 == 0;
        snprintf(mark, sizeof mark, major ? "%02d" : "%d", hour);
        int align = hour == 0 ? CLOCK_START : hour == 24 ? CLOCK_END : CLOCK_CENTER;
        clock_type_label(r, CLOCK_MONO, mark, 59 + hour * 842 / 24, major ? 391 : 396,
                         major ? 28 : 21, align, ink);
    }
    clock_line(r, 59, 473, 901, 473, 2, ink);
    clock_type_label(r, CLOCK_MONO, elapsed, 59, 504, 65, CLOCK_START, ink);
    clock_type_label(r, CLOCK_MONO, digits, 901, 504, 65, CLOCK_END, ink);
    clock_type_label(r, CLOCK_MONO, "DAY ELAPSED", 59, 578, 22, CLOCK_START, ink);
    if (mode == 2) clock_type_label(r, CLOCK_MONO, "QUIET", 480, 578, 21, CLOCK_CENTER, ink);
}

static void clock_calendar(clock_rect_t r, const struct tm *t, bool ink)
{
    static const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    enum { FIRST_X = 615, PITCH = 44, FIRST_Y = 148, ROW = 26 };
    char month[16];
    format_date(t, "%B", month, sizeof month);
    clock_type_label(r, CLOCK_MONO, month, 595, 90, 24, CLOCK_START, ink);
    for (int i = 0; i < 7; i++) {
        char name[2] = {"SMTWTFS"[i], 0};
        clock_type_label(r, CLOCK_MONO, name, FIRST_X + i * PITCH, 116, 18, CLOCK_CENTER, ink);
    }
    clock_line(r, 595, 139, 903, 139, 1, ink);
    if (!t) return;
    int year = t->tm_year + 1900;
    int count = days[t->tm_mon] + (t->tm_mon == 1 && year % 4 == 0 && (year % 100 || year % 400 == 0));
    int first = (t->tm_wday + 7 - (t->tm_mday - 1) % 7) % 7;
    for (int d = 1; d <= count; d++) {
        int cell = first + d - 1, x = FIRST_X + cell % 7 * PITCH, y = FIRST_Y + cell / 7 * ROW;
        char value[12];
        snprintf(value, sizeof value, "%02d", d);
        if (d == t->tm_mday) clock_fill(r, x - 16, y - 3, 32, 24, ink);
        clock_type_label(r, CLOCK_MONO, value, x, y, 22, CLOCK_CENTER, d == t->tm_mday ? !ink : ink);
    }
}

static void switchboard(clock_rect_t r, const clock_time_t *time, const char *elapsed, int minute, int mode, bool ink)
{
    const struct tm *t = time->local;
    struct tm utc, west, japan;
    time_t west_time = time->now - 8 * 3600, japan_time = time->now + 9 * 3600;
    if (t) {
        gmtime_r(&time->now, &utc);
        gmtime_r(&west_time, &west);
        gmtime_r(&japan_time, &japan);
    }
    bool world = mode == 2;
    const char *const zones[] = {"UTC", "UTC-08", "JST"};
    const struct tm *const zone_times[] = {t ? world ? t : &utc : NULL, t ? &west : NULL, t ? &japan : NULL};
    char header[34], digits[6], detail[30];
    format_date(t, "%d %b %Y / WK %V", header, sizeof header);
    clock_outline(r, 37, 28, 886, 608, 3, ink);
    clock_fill(r, 37, 28, 886, 47, ink);
    clock_type_label(r, CLOCK_MONO, world ? "WORLD / TIME BOARD" : "LOCAL / TIME BOARD", 50, 41, 21, CLOCK_START, !ink);
    clock_type_label(r, CLOCK_MONO, header, 909, 43, 18, CLOCK_END, !ink);
    clock_line(r, 572, 75, 572, 576, 3, ink);
    clock_line(r, 37, 318, 923, 318, 3, ink);
    clock_line(r, 37, 576, 923, 576, 3, ink);
    clock_type_label(r, CLOCK_MONO, world ? "COORDINATED UNIVERSAL TIME" : "LOCAL TIME", 54, 93, 18, CLOCK_START, ink);
    format_time(t && world ? &utc : t, true, digits);
    clock_type_label(r, CLOCK_HEAVY, digits, 52, 132, 152, CLOCK_START, ink);
    for (int i = 0; i < 36; i++)
        clock_fill(r, 56 + i * 8, 262, i % 4 == 0 ? 5 : 2, i % 3 == 0 ? 31 : 22, ink);
    format_date(t && world ? &utc : t, "UTC %z", detail, sizeof detail);
    clock_type_label(r, CLOCK_MONO, detail, 551, 269, 20, CLOCK_END, ink);
    clock_calendar(r, t, ink);
    for (int i = 0; i < 3; i++) {
        int x = 127 + i * 177;
        if (i) clock_line(r, x - 88, 318, x - 88, 576, 2, ink);
        clock_type_label(r, CLOCK_MONO, world && !i ? "LOCAL" : zones[i], x, 335, 20, CLOCK_CENTER, ink);
        round_dial(r, x, 430, 61, zone_times[i], false, ink);
        format_time(zone_times[i], true, digits);
        format_date(zone_times[i], "%a %d", detail, sizeof detail);
        clock_type_label(r, CLOCK_MONO, digits, x, 509, 34, CLOCK_CENTER, ink);
        clock_type_label(r, CLOCK_MONO, detail, x, 546, 18, CLOCK_CENTER, ink);
    }
    clock_type_label(r, CLOCK_MONO, "DAY ELAPSED", 593, 336, 19, CLOCK_START, ink);
    clock_type_label(r, CLOCK_MONO, elapsed, 593, 375, 50, CLOCK_START, ink);
    day_bar(r, 595, 455, 304, 36, minute, ink);
    clock_type_label(r, CLOCK_MONO, "00", 595, 501, 16, CLOCK_START, ink);
    clock_type_label(r, CLOCK_MONO, "24", 899, 501, 16, CLOCK_END, ink);
    clock_line(r, 595, 532, 899, 532, 1, ink);
    if (t) snprintf(detail, sizeof detail, "%d MIN TO MIDNIGHT", 1440 - minute);
    else snprintf(detail, sizeof detail, "TIME NOT SET");
    clock_type_label(r, CLOCK_MONO, detail, 595, 545, 16, CLOCK_START, ink);
    format_date(t, "%A / DAY %j", detail, sizeof detail);
    clock_type_label(r, CLOCK_MONO, detail, 56, 594, 20, CLOCK_START, ink);
    clock_type_label(r, CLOCK_MONO, "NEXT DAY  00:00", 900, 594, 19, CLOCK_END, ink);
}

void clock_draw_face(clock_rect_t area, int face, int mode, const clock_time_t *time)
{
    const struct tm *t = time->local;
    bool ink = face == DIGITAL || mode != 1;
    box(area.x, area.y, area.w, area.h, !ink);
    clock_rect_t r = clock_fit(area);
    char date[32], long_date[44], zone[24], offset[16], digits[6], elapsed[12];
    format_date(t, "%a %d %b", date, sizeof date);
    format_date(t, "%A / %d %B", long_date, sizeof long_date);
    format_zone(t, zone, offset);
    format_time(t, face != DIGITAL || mode == 0, digits);
    int minute = t ? 60 * t->tm_hour + t->tm_min : 0;
    int tenths = (minute * 1000 + 720) / 1440;
    if (t) snprintf(elapsed, sizeof elapsed, "%d.%d%%", tenths / 10, tenths % 10);
    else snprintf(elapsed, sizeof elapsed, "--.-%%");
    switch (face) {
    case DIGITAL:
        clock_type_label(r, CLOCK_MONO, long_date, 480, 103, 29, CLOCK_CENTER, ink);
        seven_segment(r, digits, ink);
        if (t && mode == 1) strftime(zone, sizeof zone, "%p / %Z", t);
        clock_type_label(r, CLOCK_MONO, zone, 480, 510, 25, CLOCK_CENTER, ink);
        break;
    case ANALOG:
        round_dial(r, 480, 323, 227, t, true, ink);
        clock_type_label(r, CLOCK_MONO, date, 480, 590, 26, CLOCK_CENTER, ink);
        break;
    case MONOLITH: {
        clock_type_label(r, CLOCK_MONO, long_date, 58, 79, 24, CLOCK_START, ink);
        clock_type_label(r, CLOCK_MONO, zone, 902, 80, 23, CLOCK_END, ink);
        clock_line(r, 58, 122, 902, 122, 2, ink);
        int size = 286;
        int width = clock_type_width(CLOCK_HEAVY, digits, size);
        if (width > 844) size = size * 844 / width;
        clock_type_label(r, CLOCK_HEAVY, digits, 480, 220, size, CLOCK_CENTER, ink);
        clock_line(r, 58, 514, 902, 514, 2, ink);
        format_date(t, "WEEK %V", date, sizeof date);
        clock_type_label(r, CLOCK_MONO, date, 58, 537, 23, CLOCK_START, ink);
        clock_type_label(r, CLOCK_MONO, offset, 902, 537, 23, CLOCK_END, ink);
        break;
    }
    case PIXEL_BLOCK:
        clock_label(r, date, 89, 132, 24, CLOCK_START, ink);
        clock_label(r, "24H", 868, 132, 24, CLOCK_END, ink);
        pixel_digits(r, 92, 221, 31, digits, ink, mode == 2);
        clock_line(r, 92, 495, 868, 495, 3, ink);
        for (int x = 92; x <= 868; x += 776) {
            clock_line(r, x, 186, x, 197, 2, ink);
            clock_line(r, x, 473, x, 484, 2, ink);
        }
        break;
    case MERIDIAN: rectangular_dial(r, t, date, ink); break;
    case DAYLINE: dayline(r, long_date, zone, digits, elapsed, minute, mode, ink); break;
    case SWITCHBOARD: switchboard(r, time, elapsed, minute, mode, ink); break;
    }
    if (!t) clock_type_label(r, CLOCK_MONO, "SYNC TO SET TIME", 912, 643, 18, CLOCK_END, ink);
}
