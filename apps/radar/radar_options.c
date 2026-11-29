#include <string.h>
#include "badge/badge.h"
#include "radar_options.h"

static void draw(bool always, const char *status)
{
    ui_keys("Previous", "Cancel", "Next", "Save and Exit");
    memset(fb, 0, sizeof fb);
    text(32, TOP + 32, 4, "Radar activity", true);
    const char *choices[] = {"Always on", "Only in Radar"};
    for (int i = 0; i < 2; i++) {
        int y = TOP + 112 + i * 112;
        bool selected = always == (i == 0);
        outline(32, y, W - 64, 88, selected ? 4 : 1);
        text(64, y + 28, 4, choices[i], true);
    }
    text(32, TOP + 376, 2, "Always on continues even if Radar is removed.", true);
    text(32, TOP + 408, 2, "Only in Radar stops it outside the app.", true);
    if (status) text(32, H - 72, 2, status, true);
    ui_frame(1);
    ui_close();
}

void radar_options(void)
{
    bool staged = ranging_always_on();
    const char *status = NULL;
    for (;;) {
        draw(staged, status);
        int button = btn_get(-1);
        if (button == BTN_MINUS) return; // Cancel never writes.
        if (button == BTN_PLUS || button == BTN_A) {
            staged = !staged;
            status = NULL;
        } else if (button == BTN_B) {
            if (ranging_set_always_on(staged)) return;
            status = "Could not save. Try again or Cancel.";
        }
    }
}
