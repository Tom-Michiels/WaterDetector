#pragma once
#include "bedroom_logic.h"

#define LOW_CURRENT_DELAY_MS UINT64_C(3000)

typedef struct {
    uint64_t low_since_ms;
    bool below;
} low_current_filter_t;

// Use the measurement time on the C3. Re-reading one packet (HTTP, LEDs)
// cannot advance the timer. The caller resets state on reconnect or reboot.
static inline level_result_t filter_low_current(low_current_filter_t *f, uint64_t sample_ms,
                                                 level_result_t raw, level_result_t previous)
{
    if (raw.status != LEVEL_LOW_CURRENT) {
        f->below = false;
        return raw;
    }
    if (!f->below || sample_ms < f->low_since_ms) {
        f->low_since_ms = sample_ms;
        f->below = true;
    }
    if (sample_ms - f->low_since_ms >= LOW_CURRENT_DELAY_MS) return raw;

    // Keep an active high-water alarm and its last known level through a dip.
    // Electrical diagnostics always show the current, unfiltered measurement.
    if (previous.status == LEVEL_OK) {
        previous.current_ua = raw.current_ua;
        previous.low_pending = true;
        return previous;
    }
    raw.status = LEVEL_WAITING;
    raw.low_pending = true;
    return raw;
}

static inline bool rise_alarm_update(trend_t *trend, bool enabled, uint64_t now,
                                     level_result_t result)
{
    if (!enabled) {
        *trend = (trend_t){0};
    } else if (!result.low_pending) {
        // A held height must not contribute another sample to the average.
        trend_update(trend, now, result);
    }
    return trend->active;
}
