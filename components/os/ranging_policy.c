// Independent preferences survive app updates/removal. Missing/invalid means app-only.
#include <string.h>
#include "badge/badge.h"
#include "ranging_private.h"

static unsigned always, foreground;
static bool loaded, suspended;
static const char *const keys[] = {"radar_mode", "message_mode"};

static void load(void)
{
    if (loaded) return;
    for (unsigned i = 0; i < 2; i++) {
        char mode[8];
        if (cfg_get(keys[i], mode, sizeof mode) == 6 && !strcmp(mode, "always")) always |= 1u << i;
    }
    loaded = true;
}

static void apply(void)
{
    load();
    if (!suspended) ranging_radio_set(always | foreground);
}

void ranging_start(void)
{
    suspended = false; // Explicit completion of a Wi-Fi/Pong takeover.
    apply();
}

void ranging_stop(void)
{
    suspended = true;
    ranging_radio_stop(); // Foreground permissions survive temporary ownership changes.
}

static bool save(unsigned feature, bool enabled)
{
    load();
    unsigned bit = 1u << feature;
    if (!!(always & bit) != enabled) {
        if (!cfg_set(keys[feature], enabled ? "always" : "app")) return false;
        if (enabled) always |= bit;
        else always &= ~bit;
    }
    apply(); // Deferred while Phone/Wi-Fi/Pong owns the radio.
    return true;
}

static void focus(unsigned feature, bool active)
{
    unsigned bit = 1u << feature;
    if (active) foreground |= bit;
    else foreground &= ~bit;
    apply();
}

bool ranging_always_on(void) { load(); return (always & RNG_RADAR) != 0; }
bool ranging_set_always_on(bool enabled) { return save(0, enabled); }
void ranging_radar(bool active) { focus(0, active); }
bool ranging_messages_always_on(void) { load(); return (always & RNG_MESSAGES) != 0; }
bool ranging_set_messages_always_on(bool enabled) { return save(1, enabled); }
void ranging_messages(bool active) { focus(1, active); }
