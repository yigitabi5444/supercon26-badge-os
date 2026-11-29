#pragma once

// Existing shared radio transport; feature demands are reconciled by ranging_policy.c.
enum { RNG_RADAR=1u, RNG_MESSAGES=2u };
void ranging_radio_set(unsigned features);
void ranging_radio_stop(void);
