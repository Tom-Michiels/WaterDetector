// Run the real receiver and HTTP settings handler with a clock, NVS and HTTP
// in memory. Inputs arrive in small chunks, as on a slow Wi-Fi connection.
#include "level_monitor.h"
#include "nvs.h"
#include <assert.h>
#include <stdio.h>

static int64_t us;
static int rise = -1;
static bool stored;
static level_config_t saved, staged;
static level_packet_t packet = {.magic=LEVEL_MAGIC};

int64_t esp_timer_get_time(void) { return us; }
int nvs_open(const char *key, int mode, int *handle)
{
    *handle = 1;
    return mode || stored ? ESP_OK : ESP_ERR_NVS_NOT_FOUND;
}
int nvs_get_blob(int h, const char *key, void *data, size_t *n)
{
    assert(*n == sizeof(saved));
    memcpy(data, &saved, *n);
    return ESP_OK;
}
int nvs_set_blob(int h, const char *key, const void *data, size_t n)
{
    assert(n == sizeof(saved));
    memcpy(&staged, data, n);
    return ESP_OK;
}
int nvs_get_u8(int h, const char *key, uint8_t *v)
{
    assert(!strcmp(key, "rise_enabled"));
    if (rise < 0) return ESP_ERR_NVS_NOT_FOUND;
    *v = rise;
    return ESP_OK;
}
int nvs_set_u8(int h, const char *key, uint8_t v)
{
    assert(!strcmp(key, "rise_enabled"));
    rise = v;
    return ESP_OK;
}
int nvs_commit(int h) { stored = true; saved = staged; return ESP_OK; }
void nvs_close(int h) {}
int httpd_req_recv(httpd_req_t *r, char *data, size_t n)
{
    if (n > 5) n = 5;
    memcpy(data, r->body, n);
    r->body += n;
    return (int)n;
}
int httpd_resp_send_err(httpd_req_t *r, int code, const char *s) { return code; }
int httpd_resp_sendstr(httpd_req_t *r, const char *s) { return 200; }

static int post(const char *body)
{
    httpd_req_t r = {strlen(body), body};
    return level_settings_handler(&r);
}

static level_snapshot_t check(level_status_t expected)
{
    level_snapshot_t s = level_snapshot();
    assert(s.result.status == expected);
    char json[896];
    int n = level_status_fields(json, sizeof(json), &s);
    assert(n > 0 && n < 800 && json[n-1] == ',');
    assert(s.rise_enabled || !s.rising);
    assert(strstr(json, s.rise_enabled ? "\"rise_enabled\":true" : "\"rise_enabled\":false"));
    assert(strstr(json, s.result.low_pending ? "\"low_pending\":true" : "\"low_pending\":false"));
    assert((strstr(json, "\"level_mm\":null") != NULL) == (expected != LEVEL_OK));
    return s;
}

static void rx(uint32_t uv)
{
    us += 500000;
    packet.uptime_ms += 500;
    packet.seq++;
    packet.adc_uv = uv;
    level_receive((uint8_t *)&packet, sizeof(packet), -55);
}

#define BASE "span_cm=100&empty_uv=152380&full_uv=506500&trip_cm=15&reset_cm=10"
int main(void)
{
    level_monitor_init();
    check(LEVEL_OFFLINE);
    assert(post(BASE) == 200);
    level_monitor_init();
    assert(!check(LEVEL_OFFLINE).rise_enabled);
    rx(130000);
    assert(check(LEVEL_WAITING).result.low_pending);
    rx(223204);
    assert(check(LEVEL_OK).result.alarm);
    rx(140000);
    us += 3700000;
    assert(check(LEVEL_OK).result.height_mm == 200);
    us += 1400000;
    check(LEVEL_OFFLINE);
    for (int i=0; i<6; i++) {
        rx(145000);
        check(LEVEL_WAITING);
    }
    rx(146000);
    check(LEVEL_LOW_CURRENT);
    rx(148000);
    assert(!check(LEVEL_OK).result.alarm);
    rx(146000);
    assert(check(LEVEL_OK).result.low_pending);
    packet.uptime_ms = packet.seq = 0;
    rx(140000);
    check(LEVEL_WAITING);
    rx(LEVEL_ADC_ERROR);
    check(LEVEL_ADC_FAULT);
    rx(880000);
    check(LEVEL_HIGH_CURRENT);
    for (int enabled=0; enabled<=1; enabled++) {
        for (int i=0; i<80; i++) rx(152380+i*180);
        level_snapshot_t s = check(LEVEL_OK);
        assert(s.rising == enabled && s.rise_enabled == enabled);
        assert(post(BASE "&rise_enabled=1") == 200);
        assert(post(BASE) == 200);  // Older client preserves the setting.
        level_monitor_init();
        assert(check(LEVEL_OK).rise_enabled);
    }
    assert(post("rise_enabled=2&" BASE) == 400);
    assert(post(BASE "&rise_enabled=1&rise_enabled=0") == 400);
    assert(post(BASE "&rise_enabled=") == 400);
    assert(post("rise_enabled=0&" BASE) == 200);
    level_monitor_init();
    assert(!check(LEVEL_OK).rise_enabled);
    rx(223204);
    assert(check(LEVEL_OK).result.alarm);
    for (int i=0; i<6; i++) {
        rx(130000);
        assert(check(LEVEL_OK).result.alarm);
    }
    rx(130000);
    check(LEVEL_LOW_CURRENT);
    rx(152380);
    check(LEVEL_OK);
    puts("Gateway, opslaan en teruglezen, onderbrekingen, herstart en alarmen OK");
}
