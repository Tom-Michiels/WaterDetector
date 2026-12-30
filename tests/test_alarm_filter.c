#include "level_filter.h"
#include <assert.h>
#include <stdio.h>

static level_result_t sample(low_current_filter_t *timer, uint64_t ms,
                             uint32_t uv, level_result_t prev)
{
    level_config_t c = level_gateway();
    c.empty_uv = 152380;
    c.full_uv = 506500;
    return filter_low_current(timer, ms, level_evaluate(c, true, uv, prev.alarm), prev);
}

static void replay(void)
{
    // The log includes each 500 ms C3 packet after the probe left the water.
    FILE *f = fopen("tests/ijking_cm/herijking.csv", "r");
    assert(f);
    char line[256];
    low_current_filter_t timer = {0};
    level_result_t v = sample(&timer, 0, 150022, (level_result_t){0});
    unsigned seq, uv, next = 7774, dips = 0, faults = 0;
    bool low = false;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%*[^,],%u,%u", &seq, &uv) != 2 || seq < 7774 || seq > 8335)
            continue;
        assert(seq == next++);
        v = sample(&timer, seq * 500ULL, uv, v);
        if (v.low_pending && !low) ++dips;
        low = v.low_pending || v.status == LEVEL_LOW_CURRENT;
        if (v.status == LEVEL_LOW_CURRENT && seq == 8091) ++faults;
        assert(v.status == ((seq >= 8091 && seq <= 8095) ? LEVEL_LOW_CURRENT : LEVEL_OK));
        assert(!v.alarm);
    }
    fclose(f);
    assert(next == 8336 && dips == 52 && faults == 1);
    printf("Droogtest herhaald met 562 pakketten, %u dips en %u bevestigde stroomfout\n",
           dips, faults);
}

int main(void)
{
    low_current_filter_t timer = {0};
    level_result_t v = sample(&timer, 0, 0, (level_result_t){0});
    assert(v.status == LEVEL_WAITING && !v.alarm && v.low_pending);
    assert(notice_for(v, false, false) == SAY_NONE);
    assert(panel_levels(SAY_NONE, 0).red && panel_levels(SAY_NONE, 0).green);
    v = sample(&timer, 500, 223204, v);
    assert(v.status == LEVEL_OK && !v.low_pending && v.alarm);
    for (unsigned i = 0; i < 50; ++i) {
        v = sample(&timer, 1000, 146699, v);
        assert(v.low_pending && v.height_mm == 200 && v.alarm);
        assert(v.current_ua < 3600 && notice_for(v, false, false) == SAY_HIGH_WATER);
    }
    v = sample(&timer, 3999, 146699, v);
    assert(v.status == LEVEL_OK && v.low_pending);
    v = sample(&timer, 4000, 147495, v);
    assert(v.current_ua == 3600 && !v.low_pending && !v.alarm);
    v = sample(&timer, 4500, 147494, v);
    assert(v.low_pending && notice_for(v, false, false) == SAY_OK);
    v = sample(&timer, 7499, 140000, v);
    assert(v.low_pending && v.status == LEVEL_OK);
    v = sample(&timer, 7500, 140000, v);
    assert(!v.low_pending && notice_for(v, false, false) == SAY_LOW);
    v = sample(&timer, 8000, 140000, v);
    assert(v.status == LEVEL_LOW_CURRENT);
    v = sample(&timer, 8500, 152380, v);
    assert(v.status == LEVEL_OK && !v.low_pending);
    v = sample(&timer, 9000, 120000, v);
    v = sample(&timer, 9500, LEVEL_ADC_ERROR, v);
    assert(v.status == LEVEL_ADC_FAULT && !v.low_pending);
    v = sample(&timer, 10000, 120000, v);
    v = sample(&timer, 10500, 940000, v);
    assert(v.status == LEVEL_HIGH_CURRENT && !v.low_pending);
    puts("Onder 3,6 mA gedurende 3 seconden, herstel, alarmbehoud en overige fouten OK");

    trend_t trend = {0};
    for (int enabled = 0; enabled <= 1; ++enabled) {
        for (int i = 0; i < 80; ++i) {
            v = sample(&timer, 11000 + i * 500, 152380 + i * 130, v);
            rise_alarm_update(&trend, enabled, i * 500, v);
        }
        assert(trend.active == (bool)enabled && !v.alarm);
        assert(notice_for(v, trend.active, false) == (enabled ? SAY_RISING : SAY_OK));
    }
    unsigned n = trend.samples;
    v = sample(&timer, 51000, 140000, v);
    assert(rise_alarm_update(&trend, true, 40000, v) && trend.samples == n);
    v = sample(&timer, 51500, 223204, v);
    assert(!rise_alarm_update(&trend, false, 40500, v));
    assert(!trend.count && notice_for(v, trend.active, false) == SAY_HIGH_WATER);
    puts("Stijgingsmelding aan en uit, hoogwater onafhankelijk OK");
    replay();
}
