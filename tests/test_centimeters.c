#include "water_level.h"
#include <assert.h>
#include <stdio.h>
static level_result_t sample(level_config_t c, unsigned mm, bool high)
{
    uint32_t uv=c.empty_uv + ((c.full_uv-c.empty_uv)*mm+500)/1000;
    level_result_t r=level_evaluate(c,true,uv,high);
    assert(r.status==LEVEL_OK && r.height_mm==mm);
    return r;
}
int main(void)
{
    level_config_t c=level_bedroom();
    assert(level_config_valid(c) && c.span_cm==100);
    assert(c.empty_uv==152583 && c.full_uv==349728);
    assert(c.trip_pct==15 && c.reset_pct==10);
    level_result_t measured=level_evaluate(c,true,192012,false);
    assert(measured.height_mm==200 && measured.alarm);
    assert(!sample(c,0,false).alarm);
    assert(!sample(c,149,false).alarm && sample(c,150,false).alarm);
    assert(sample(c,101,true).alarm && !sample(c,100,true).alarm);
    assert(sample(c,1000,false).alarm);
    assert(level_evaluate(c,true,500000,false).height_mm==1000);
    assert(level_evaluate(c,true,140000,false).status==LEVEL_LOW_CURRENT);
    assert(level_evaluate(c,true,900000,false).status==LEVEL_HIGH_CURRENT);
    // Actual 0/20 cm settings saved on this specific gateway, independent current check.
    c.empty_uv=152380; c.full_uv=506500;
    assert(level_config_valid(c));
    assert(level_evaluate(c,true,129226,false).status==LEVEL_LOW_CURRENT);
    assert(level_evaluate(c,true,152380,false).height_mm==0);
    assert(level_evaluate(c,true,223204,false).height_mm==200);
    assert(level_evaluate(c,true,223204,false).alarm);
    assert(level_evaluate(c,true,506500,false).height_mm==1000);
    // Recorded transition as the probe left the water (packets 7773, 7774, 7777).
    level_result_t falling=level_evaluate(c,true,178855,true);
    assert(falling.status==LEVEL_OK && falling.height_mm==75 && !falling.alarm);
    level_result_t dry=level_evaluate(c,true,150022,false);
    assert(dry.status==LEVEL_OK && dry.height_mm==0 && !dry.alarm);
    assert(level_evaluate(c,true,146699,false).status==LEVEL_LOW_CURRENT);
    assert(!sample(c,149,false).alarm && sample(c,150,false).alarm);
    assert(sample(c,101,true).alarm && !sample(c,100,true).alarm);
    c.trip_pct=25;c.reset_pct=20;
    assert(!sample(c,249,false).alarm && sample(c,250,false).alarm);
    assert(sample(c,201,true).alarm && !sample(c,200,true).alarm);
    c.reset_pct=c.trip_pct;
    assert(!level_config_valid(c));
    c=level_bedroom();c.full_uv=c.empty_uv+99000;
    assert(!level_config_valid(c));
    puts("IJking op 0 en 20 cm, alarm bij 15 cm, herstel bij 10 cm en aangepaste grenzen OK");
}
