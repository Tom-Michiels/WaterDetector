#include "gateway_logic.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
    // Check actual pin voltages for both halves of the active-low flash cycle.
    for (int n = SAY_OK; n < SAY_COUNT; ++n) {
        for (unsigned ms = 0; ms < 2000; ++ms) {
            panel_levels_t pins = panel_levels((notice_t)n, ms);
            assert(pins.green == (n == SAY_OK ? 0 : 1));
            assert(pins.red == (n != SAY_OK && (ms < 500 || (ms >= 1000 && ms < 1500)) ? 0 : 1));
            assert(pins.green || pins.red);
        }
    }
    puts("Actief-lage leds op GPIO8 en GPIO9 OK");
    level_result_t r = {.status=LEVEL_OK,.permille=170};
    assert(notice_for(r,false,false)==SAY_OK);
    assert(notice_for(r,false,true)==SAY_WIFI);
    // Disconnect at 8 s, with retries every 12 s. Only uninterrupted loss counts.
    for (uint64_t t=8000; t<68000; t+=125)
        assert(notice_for(r,false,wifi_alarm_due(true,false,8000,t))==SAY_OK);
    assert(!wifi_alarm_due(true,false,8000,67999));
    assert(notice_for(r,false,wifi_alarm_due(true,false,8000,68000))==SAY_WIFI);
    assert(!wifi_alarm_due(false,false,8000,90000));
    assert(!wifi_alarm_due(true,true,8000,90000));
    assert(!wifi_alarm_due(true,false,0,90000));
    assert(!wifi_alarm_due(true,false,89000,90000));
    assert(notice_for((level_result_t){.status=LEVEL_OK,.alarm=true},false,true)==SAY_HIGH_WATER);
    assert(notice_for((level_result_t){.status=LEVEL_OFFLINE},false,true)==SAY_OFFLINE);
    puts("Wifi pas na 60 seconden uitval, herstel en voorrang van wateralarm OK");
    trend_t trend = {0};
    for (int i=0;i<80;i++) {
        r.permille=170+i%3;
        trend_update(&trend,i*500,r);
    }
    assert(!trend.active);
    for(int i=80;i<160;i++) {
        r.permille=170+(i-80)/3;
        trend_update(&trend,i*500,r);
    }
    assert(trend.active && notice_for(r,true,true)==SAY_RISING);
    for(int i=160;i<=240;i++) trend_update(&trend,i*500,r);
    assert(!trend.active);
    r.alarm=true;
    assert(notice_for(r,true,false)==SAY_HIGH_WATER);
    r.status=LEVEL_LOW_CURRENT;
    trend_update(&trend,121000,r);
    assert(!trend.count && !trend.active && notice_for(r,true,true)==SAY_LOW);
    r.status=LEVEL_OFFLINE;
    assert(notice_for(r,true,true)==SAY_OFFLINE);

    notifier_t n={0};
    assert(notice_step(&n,0,SAY_OK,false)==SAY_NONE);
    assert(notice_step(&n,10,SAY_OFFLINE,true)==SAY_NONE);
    assert(notice_step(&n,21,SAY_OFFLINE,false)==SAY_NONE);
    assert(notice_step(&n,31,SAY_OFFLINE,true)==SAY_NONE);
    assert(notice_step(&n,71,SAY_OFFLINE,true)==SAY_OFFLINE);
    assert(notice_step(&n,90,SAY_OFFLINE,true)==SAY_NONE);
    assert(notice_step(&n,150,SAY_RISING,false)==SAY_RISING);
    assert(notice_step(&n,300,SAY_HIGH_WATER,false)==SAY_NONE);
    assert(notice_step(&n,60149,SAY_HIGH_WATER,false)==SAY_NONE);
    assert(notice_step(&n,60150,SAY_HIGH_WATER,false)==SAY_HIGH_WATER);
    assert(notice_step(&n,120150,SAY_HIGH_WATER,false)==SAY_HIGH_WATER);
    assert(notice_step(&n,180150,SAY_OK,false)==SAY_NONE);
    assert(notice_step(&n,181150,SAY_HIGH_WATER,false)==SAY_HIGH_WATER);
    puts("Waterstijging, timing, storingsprioriteit en drukknop OK");
}
