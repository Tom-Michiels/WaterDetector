#include "water_level.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    level_config_t c = level_installed(), n = level_defaults();
    assert(level_config_valid(c));
    assert(c.full_uv - c.empty_uv == n.full_uv - n.empty_uv);
    level_result_t dry = level_evaluate(c, true, c.empty_uv, false);
    assert(dry.status == LEVEL_OK && !dry.alarm && dry.height_mm == 0);
    uint32_t mid = (c.empty_uv + c.full_uv) / 2;
    assert(level_evaluate(c, true, mid, false).height_mm == 500);
    assert(level_evaluate(c, true, c.full_uv, false).alarm);
    assert(level_evaluate(c, true, LEVEL_ADC_ERROR, false).status == LEVEL_ADC_FAULT);
    for (uint32_t uv = 0; uv <= 950000; uv += 100) {
        level_result_t a = level_evaluate(c, true, uv, false);
        level_result_t b = level_evaluate(n, true, uv, false);
        assert(a.status == b.status && a.current_ua == b.current_ua);
    }
    assert(level_evaluate(c, true, 146000, false).status == LEVEL_LOW_CURRENT);
    assert(level_evaluate(c, true, 870000, false).status == LEVEL_HIGH_CURRENT);
    puts("Droog nulpunt, halve hoogte en onafhankelijke stroomgrenzen OK");
}
