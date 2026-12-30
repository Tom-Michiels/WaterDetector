#include "water_level.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    level_config_t c = level_defaults();
    assert(level_config_valid(c) && c.span_cm == 100);
    assert(!level_fresh(false, 0, 0));
    assert(level_fresh(true, 5, 5005) && !level_fresh(true, 5, 5006));
    assert(level_evaluate(c, false, c.full_uv, true).status == LEVEL_OFFLINE);
    assert(level_evaluate(c, true, LEVEL_ADC_ERROR, true).status == LEVEL_ADC_FAULT);
    assert(level_evaluate(c, true, 0, false).status == LEVEL_LOW_CURRENT);
    assert(level_evaluate(c, true, 135000, false).status == LEVEL_LOW_CURRENT);
    assert(level_evaluate(c, true, 910000, false).status == LEVEL_HIGH_CURRENT);
    c.span_cm = 100;
    level_result_t r = level_evaluate(c, true, 163906, false);
    assert(r.status == LEVEL_OK && r.current_ua == 4000 && !r.alarm && r.height_mm == 0);
    r = level_evaluate(c, true, 491718, false);
    assert(r.permille == 500 && r.height_mm == 500 && r.current_ua == 12000 && !r.alarm);
    r = level_evaluate(c, true, 819529, false);
    assert(r.permille == 1000 && r.height_mm == 1000 && r.current_ua == 20000 && r.alarm);
    r = level_evaluate(c, true, 841000, false);
    assert(r.status == LEVEL_OK && r.permille == 1000);
    r = level_evaluate(c, true, 154000, true);
    assert(r.status == LEVEL_OK && r.permille == 0 && !r.alarm);
    c.empty_uv = 160000; c.full_uv = 800000; c.span_cm = 250;
    assert(level_evaluate(c, true, 480000, false).height_mm == 1250);
    assert(level_evaluate(c, true, 736000, false).alarm);
    assert(!level_evaluate(c, true, 728000, false).alarm);
    assert(level_evaluate(c, true, 728000, true).alarm);
    assert(!level_evaluate(c, true, 704000, true).alarm);
    c.reset_pct = 90;
    assert(!level_config_valid(c));
    c.reset_pct = 10; c.empty_uv = c.full_uv;
    assert(!level_config_valid(c));
    level_packet_t p = {.magic=LEVEL_MAGIC,.seq=77,.uptime_ms=6000,.adc_uv=491718}, q;
    assert(level_decode((const uint8_t *)&p, sizeof(p), &q) && q.seq == 77);
    assert(!level_decode((const uint8_t *)&p, 17, &q));
    p.magic = 0x534E5352;
    assert(!level_decode((const uint8_t *)&p, sizeof(p), &q));
    p.magic = LEVEL_MAGIC; p.adc_uv = LEVEL_ADC_ERROR;
    assert(level_decode((const uint8_t *)&p, sizeof(p), &q));
    p.adc_uv = 3000000;
    assert(!level_decode((const uint8_t *)&p, sizeof(p), &q));
    puts("Waterpeil, alarm, bereik, storingen en protocol OK");
}
