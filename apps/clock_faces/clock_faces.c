#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_attr.h"
#include "badge/badge.h"
#include "badge/face_pack.h"
#include "badge/face_store.h"
#include "clock_draw.h"

#define TZ_DEFAULT "PST8PDT,M3.2.0,M11.1.0"
enum { MINUTE_MS = 60000, HOUR_MS = 60 * MINUTE_MS, SYNC_MS = 6 * HOUR_MS };
enum { LOW_ENTER = 15, LOW_LEAVE = 20, ROWS = 7, PICKER_IDLE_MS = 800, CONTROLS_MS = 30000 };
enum clock_scene { CLOCK_VIEW, CLOCK_PICKER, CLOCK_FULLSCREEN };

typedef struct {
    enum clock_scene scene;
    int selected, focus, choice, count, scroll, modes[CLOCK_BUILTINS + BADGE_FACE_PACK_MAX_FACES];
    int battery;
    bool low;
    const char *status;
    badge_face_pack_t pack;
} clock_state_t;

static EXT_RAM_BSS_ATTR uint8_t pack_bytes[BADGE_FACE_PACK_MAX_BYTES];
static const clock_rect_t screen = {0, 0, W, H};

static const char *face_id(const clock_state_t *s, int face)
{
    return face < CLOCK_BUILTINS ? clock_faces[face].id : s->pack.faces[face - CLOCK_BUILTINS].id;
}

static const char *face_name(const clock_state_t *s, int face)
{
    return face < CLOCK_BUILTINS ? clock_faces[face].name : s->pack.faces[face - CLOCK_BUILTINS].name;
}

static int mode_count(int face)
{
    return face < CLOCK_BUILTINS && clock_faces[face].modes[2] ? 3 : 2;
}

static const char *mode_name(int face, int mode)
{
    if (face < CLOCK_BUILTINS) return clock_faces[face].modes[mode];
    return mode ? "Inverse" : "Paper";
}

static bool inverse(int face, int mode)
{
    return face != DIGITAL && mode == 1;
}

static void load(clock_state_t *s)
{
    char value[32], tz[64];
    setenv("TZ", cfg_get("tz", tz, sizeof tz) > 0 ? tz : TZ_DEFAULT, 1);
    tzset();
    size_t size;
    if (app_manager_clock_faces_load(pack_bytes, sizeof pack_bytes, &size))
        badge_face_pack_decode(pack_bytes, size, &s->pack);
    s->count = CLOCK_BUILTINS + s->pack.count;

    s->selected = cfg_get("faces_face", value, sizeof value) == 6 && !strcmp(value, "analog") ? ANALOG : DIGITAL;
    s->modes[DIGITAL] = cfg_get("faces_24h", value, sizeof value) == 1 && value[0] == '0';
    if (cfg_get("faces_choice", value, sizeof value) <= 0) return;
    char *mode = strchr(value, ':');
    if (!mode || mode[1] < '0' || mode[1] > '2' || mode[2]) return;
    *mode++ = 0;
    for (int i = 0; i < s->count; i++) {
        if (strcmp(value, face_id(s, i))) continue;
        s->selected = i;
        if (*mode - '0' < mode_count(i)) s->modes[i] = *mode - '0';
        return;
    }
}

static void save(clock_state_t *s)
{
    char value[32], old[32];
    snprintf(value, sizeof value, "%s:%d", face_id(s, s->selected), s->modes[s->selected]);
    if (cfg_get("faces_choice", old, sizeof old) < 0 || strcmp(value, old)) {
        s->status = cfg_set("faces_choice", value) ? NULL : "Face settings could not be saved";
    }
}

static void draw_face(const clock_state_t *s, clock_rect_t area, int face, int mode, const clock_time_t *t)
{
    if (face < CLOCK_BUILTINS) clock_draw_face(area, face, mode, t);
    else clock_draw_custom(area, &s->pack, face - CLOCK_BUILTINS, mode, t);
}

static void picker(clock_state_t *s, const clock_time_t *t)
{
    enum { ROW_TOP = 108, PITCH = 76, TRACK_X = 341, TRACK_H = ROWS * PITCH - 6 };
    ui_keys("Previous", "Change Style", "Next", "Select");
    memset(fb + TOP * W / 8, 0, (H - TOP) * W / 8);
    clock_type_label(screen, CLOCK_MONO, "Clock faces", 23, 66, 32, CLOCK_START, true);
    box(353, 66, 2, 582, true);

    int first = s->scroll;
    if (s->focus < first) first = s->focus;
    if (s->focus >= first + ROWS) first = s->focus - ROWS + 1;
    s->scroll = first;
    if (s->count > ROWS) {
        int thumb = TRACK_H * ROWS / s->count;
        int offset = (TRACK_H - thumb) * first / (s->count - ROWS);
        box(TRACK_X + 2, ROW_TOP, 1, TRACK_H, true);
        box(TRACK_X, ROW_TOP + offset, 5, thumb, true);
    }
    for (int i = first; i < s->count && i - first < ROWS; i++) {
        int y = ROW_TOP + PITCH * (i - first);
        bool active = i == s->focus;
        box(23, y, 307, 70, active);
        if (!active) box(23, y + 71, 307, 1, true);

        clock_draw_icon(i, 36, y + 9, !active, active);
        const char *name = face_name(s, i);
        int size = 26, width = clock_type_width(CLOCK_MONO, name, size);
        if (width > 212) size = size * 212 / width;
        clock_type_label(screen, CLOCK_MONO, name, 104, y + 10, size, CLOCK_START, !active);
        const char *author = i < CLOCK_BUILTINS ? clock_credit : s->pack.faces[i - CLOCK_BUILTINS].author;
        clock_type_label(screen, CLOCK_MONO, author, 105, y + 44, 15, CLOCK_START, !active);
    }
    int face = s->focus;
    const char *name = face_name(s, face);
    int size = 34, width = clock_type_width(CLOCK_MONO, name, size);
    if (width > 380) size = size * 380 / width;
    clock_type_label(screen, CLOCK_MONO, name, 379, 66, size, CLOCK_START, true);
    clock_type_label(screen, CLOCK_MONO, mode_name(face, s->choice), 935, 74, 21, CLOCK_END, true);
    draw_face(s, (clock_rect_t){379, 110, 556, 389}, face, s->choice, t);
    outline(379, 110, 556, 389, 2);
    if (face < CLOCK_BUILTINS) {
        clock_type_label(screen, CLOCK_MONO, clock_faces[face].description, 379, 525, 22, CLOCK_START, true);
        if (face == DAYLINE)
            clock_type_label(screen, CLOCK_MONO, s->choice == 2 ? "Hourly LED off." : "One LED blink on the hour.",
                             379, 558, 20, CLOCK_START, true);
    } else {
        const badge_face_t *custom = &s->pack.faces[face - CLOCK_BUILTINS];
        char credit[46];
        snprintf(credit, sizeof credit, "by %s  v%s", custom->author, custom->version);
        clock_type_label(screen, CLOCK_MONO, credit, 379, 525, 19, CLOCK_START, true);
    }
    if (s->selected == face) clock_type_label(screen, CLOCK_MONO, "Current face", 379, 617, 21, CLOCK_START, true);
    box(793, 600, 142, 49, true);
    clock_type_label(screen, CLOCK_MONO, "Select", 864, 613, 28, CLOCK_CENTER, false);
}

static void battery_notice(const clock_state_t *s)
{
    bool ink = !inverse(s->selected, s->modes[s->selected]);
    box(0, 595, W, H - 595, !ink);
    box(608, 596, 325, 55, ink);
    clock_outline(screen, 624, 615, 33, 16, 2, !ink);
    box(658, 619, 3, 8, !ink);
    box(627, 618, 5, 10, !ink);
    char estimate[8];
    snprintf(estimate, sizeof estimate, "~%d%%", s->battery);
    clock_type_label(screen, CLOCK_MONO, "Low battery", 674, 613, 24, CLOCK_START, !ink);
    clock_type_label(screen, CLOCK_MONO, estimate, 919, 613, 24, CLOCK_END, !ink);
}

static void draw(clock_state_t *s, const clock_time_t *t)
{
    if (s->scene == CLOCK_PICKER) { picker(s, t); return; }
    int top = s->scene == CLOCK_FULLSCREEN ? 0 : TOP;
    int bottom = s->low ? 595 : H;
    ui_keys("Faces", "Change Style", "Clear and Sync", "Fullscreen");
    draw_face(s, (clock_rect_t){0, top, W, bottom - top}, s->selected, s->modes[s->selected], t);
    if (s->low) battery_notice(s);
    if (s->status) {
        bool ink = !inverse(s->selected, s->modes[s->selected]);
        box(8, top + 3, 590, 19, !ink);
        clock_type_label(screen, CLOCK_MONO, s->status, 16, top + 5, 19, CLOCK_START, ink);
    }
}

static bool sync_time(void)
{
    bool ok = false;
    if (wifi_connect(20000)) {
        esp_sntp_config_t c = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        if (esp_netif_sntp_init(&c) == ESP_OK) {
            ok = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(15000)) == ESP_OK;
            esp_netif_sntp_deinit();
        }
    }
    wifi_off();
    ranging_start();
    return ok;
}

static bool valid(time_t now) { return now > 1700000000; }
static int64_t millis(void) { return esp_timer_get_time() / 1000; }

static time_t draw_now(clock_state_t *s)
{
    time_t now = time(NULL);
    struct tm local;
    clock_time_t t = {now, valid(now) ? localtime_r(&now, &local) : NULL};
    draw(s, &t);
    return t.local ? now / 60 : -1;
}

static int64_t sync_clock(clock_state_t *s)
{
    s->status = "Syncing time...";
    draw_now(s);
    ui_frame(1);
    ui_close();
    bool synced = sync_time();
    bool has_time = valid(time(NULL));
    s->status = synced ? NULL : has_time ? "Sync unavailable - using badge time" : "Time sync unavailable";
    return millis() + (synced ? SYNC_MS : has_time ? 10 * MINUTE_MS : MINUTE_MS);
}

static void pulse(void)
{
    static const uint8_t blink[LEDS][3] = {{10, 5, 1}}, off[LEDS][3] = {{0}};
    leds(blink);
    ms(100);
    leds(off);
}

static void release_buttons(void)
{
    while (btn_held()) ms(20);
    btn_flush();
}

static int wait_input(int wait, bool preview_open)
{
    if (!preview_open) return btn_get(wait);

    // Keep the calm session during a short burst, as App Manager does.
    int grace = wait < PICKER_IDLE_MS ? wait : PICKER_IDLE_MS;
    int button = btn_get(grace);
    if (button >= 0) return button;
    ui_close();
    return wait > grace ? btn_get(wait - grace) : -1;
}

static void run(void)
{
    clock_state_t s = {.scene = CLOCK_FULLSCREEN};
    load(&s);
    ui_set_fullscreen(true);
    ui_wipe(); // One more short clear after the launcher clear.
    time_t shown = -1, previous = -1;
    int last_hour = -1;
    int64_t started = millis(), next_battery = started, next_wipe = started + HOUR_MS;
    int64_t next_sync = started + (valid(time(NULL)) ? SYNC_MS : 1500);
    int64_t hide_at = 0;
    bool clear_and_sync = false, dirty = true;

    for (;;) {
        int64_t mono = millis();
        time_t now = time(NULL), minute = valid(now) ? now / 60 : -1;
        struct tm local;
        clock_time_t t = {now, minute >= 0 ? localtime_r(&now, &local) : NULL};
        int button = -1;
        if (s.scene == CLOCK_VIEW && mono >= hide_at) {
            button = btn_get(0);
            if (button < 0) {
                s.scene = CLOCK_FULLSCREEN;
                ui_set_fullscreen(true);
                dirty = true;
            }
        }
        if (clear_and_sync) {
            next_sync = sync_clock(&s);
            release_buttons();
            s.scene = CLOCK_FULLSCREEN;
            ui_set_fullscreen(true);
            ui_wipe();
            shown = draw_now(&s);
            ui_frame(1);
            ui_close();
            next_wipe = millis() + HOUR_MS;
            previous = -1;
            clear_and_sync = dirty = false;
            continue;
        }
        if (mono >= next_battery) {
            int pct = battery_pct();
            bool low = pct >= 0 && (s.low ? pct < LOW_LEAVE : pct <= LOW_ENTER);
            if (s.low != low || (low && pct != s.battery)) dirty = true;
            s.battery = pct;
            s.low = low;
            next_battery = mono + MINUTE_MS;
        }
        if (t.local && minute != previous) {
            int hour = (local.tm_year * 366 + local.tm_yday) * 24 + local.tm_hour;
            if (s.scene != CLOCK_PICKER && s.selected == DAYLINE && s.modes[DAYLINE] != 2 &&
                previous >= 0 && minute == previous + 1 && local.tm_min == 0 && hour != last_hour) {
                pulse();
                last_hour = hour;
            }
            previous = minute;
        }
        if (button < 0 && mono >= next_wipe && s.scene != CLOCK_PICKER) {
            ui_wipe();
            next_wipe = millis() + HOUR_MS;
            dirty = true;
        }
        bool preview_open = false;
        if (button < 0 && (dirty || shown != minute)) {
            draw(&s, &t);
            ui_frame(1);
            preview_open = s.scene == CLOCK_PICKER;
            if (!preview_open) ui_close();
            shown = minute;
            dirty = false;
        }

        mono = millis();
        if (button < 0 && mono >= next_sync && s.scene != CLOCK_PICKER) {
            next_sync = sync_clock(&s);
            previous = -1;
            dirty = true;
            continue;
        }

        int wait = minute >= 0 ? (int)(60 - now % 60) * 1000 : MINUTE_MS;
        if (next_battery - mono < wait) wait = next_battery > mono ? (int)(next_battery - mono) : 0;
        if (s.scene != CLOCK_PICKER && next_sync - mono < wait) wait = next_sync > mono ? (int)(next_sync - mono) : 0;
        if (s.scene == CLOCK_VIEW && hide_at - mono < wait) wait = hide_at > mono ? (int)(hide_at - mono) : 0;
        if (button < 0) button = wait_input(wait, preview_open);
        if (button < 0) continue;
        dirty = true;
        if (s.scene == CLOCK_VIEW) hide_at = millis() + CONTROLS_MS;
        if (s.scene == CLOCK_FULLSCREEN) {
            release_buttons(); // When both top keys are held, the OS Home chord wins.
            ui_set_fullscreen(false);
            s.scene = CLOCK_VIEW;
            hide_at = millis() + CONTROLS_MS;
        } else if (s.scene == CLOCK_PICKER) {
            // Render the final preview if more presses arrived while the panel was drawing.
            for (; button >= 0 && button != BTN_B; button = btn_get(0)) {
                if (button == BTN_PLUS || button == BTN_A) {
                    s.focus = (s.focus + s.count + (button == BTN_PLUS ? -1 : 1)) % s.count;
                    s.choice = s.modes[s.focus];
                } else if (button == BTN_MINUS) {
                    s.choice = (s.choice + 1) % mode_count(s.focus);
                }
            }
            if (button == BTN_B) {
                release_buttons();
                s.selected = s.focus;
                s.modes[s.selected] = s.choice;
                save(&s);
                ui_set_fullscreen(true);
                s.scene = CLOCK_FULLSCREEN;
                ui_wipe();
                next_wipe = millis() + HOUR_MS;
            }
        } else if (button == BTN_PLUS) {
            s.scene = CLOCK_PICKER;
            s.focus = s.selected;
            s.choice = s.modes[s.focus];
            s.status = NULL;
        } else if (button == BTN_MINUS) {
            bool was_inverse = inverse(s.selected, s.modes[s.selected]);
            s.modes[s.selected] = (s.modes[s.selected] + 1) % mode_count(s.selected);
            save(&s);
            if (was_inverse != inverse(s.selected, s.modes[s.selected])) {
                ui_wipe();
                next_wipe = millis() + HOUR_MS;
            }
        } else if (button == BTN_A) {
            clear_and_sync = true;
        } else if (button == BTN_B) {
            release_buttons();
            s.scene = CLOCK_FULLSCREEN;
            s.status = NULL;
            ui_set_fullscreen(true);
            ui_wipe();
            next_wipe = millis() + HOUR_MS;
        }
    }
}

static void icon(int x, int y)
{
    icon_base(x, y);
    clock_draw_icon(ANALOG, x + 62, y + 62, false, true);
}

const app_t app_clock_faces = {"Clock Faces", icon, run};
const app_info_t app_clock_faces_info = {
    "Browse, preview and save a face. Change Style cycles its modes. Any button reveals fullscreen controls. "
    "Hold both top buttons to return Home.",
    "by evren.builds V.0.1", false
};
