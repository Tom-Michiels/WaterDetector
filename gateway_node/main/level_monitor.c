#include "level_monitor.h"
#include "level_filter.h"
#include "form_http.h"
#include <inttypes.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"

#define LEVEL_NVS "water_level"
#define RISE_KEY "rise_enabled"
// Do not reinterpret stale percentage settings as a new alarm in cm.
#if CONFIG_IDF_TARGET_ESP32S3
#define SETTINGS_KEY "cm_v1"
#else
#define SETTINGS_KEY "cal_v1"
#endif
static const char *TAG = "peil";
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static level_snapshot_t live;
static uint64_t last_ms;
static bool received;
static bool high;
static trend_t trend;
static low_current_filter_t low_filter;

static uint64_t clock_ms(void)
{
    return (uint64_t)esp_timer_get_time() / 1000;
}

void level_monitor_init(void)
{
#if CONFIG_IDF_TARGET_ESP32S3
    live.config = level_bedroom();
#else
    live.config = level_defaults();
#endif
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(LEVEL_NVS, NVS_READONLY, &nvs);
    if (err == ESP_OK) {
        // An older installation has no switch. Keep its saved calibration.
        uint8_t enabled = 0;
        live.rise_enabled = nvs_get_u8(nvs, RISE_KEY, &enabled) == ESP_OK && enabled == 1;
        level_config_t stored;
        size_t size = sizeof(stored);
        err = nvs_get_blob(nvs, SETTINGS_KEY, &stored, &size);
        nvs_close(nvs);
        if (err == ESP_OK && size == sizeof(stored) && stored.span_cm == 100 && level_config_valid(stored)) {
            live.config = stored;
            return;
        }
    }
    if (err != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Ongeldige peilinstellingen, standaardwaarden actief");
    }
}

// Radio callback and HTTP/task readers share one snapshot. Keep NVS and HTTP outside lock.
static void refresh_locked(uint64_t now)
{
    const bool online = level_fresh(received, last_ms, now);
    const level_result_t raw = level_evaluate(live.config, online, live.packet.adc_uv, high);
    live.result = filter_low_current(&low_filter, live.packet.uptime_ms, raw, live.result);
    if (raw.status == LEVEL_OK) high = raw.alarm;
}

void level_receive(const uint8_t *data, size_t size, int8_t rssi)
{
    level_packet_t p;
    if (!level_decode(data, size, &p)) return;
    portENTER_CRITICAL(&lock);
    uint64_t now = clock_ms();
    if (!level_fresh(received, last_ms, now) || p.uptime_ms < live.packet.uptime_ms) {
        trend = (trend_t){0};
        low_filter = (low_current_filter_t){0};
        live.result = (level_result_t){0};
    }
    received = true;
    last_ms = now;
    live.packet = p;
    live.rssi = rssi;
    refresh_locked(last_ms);
    live.rising = rise_alarm_update(&trend, live.rise_enabled, now, live.result);
    portEXIT_CRITICAL(&lock);
}

level_snapshot_t level_snapshot(void)
{
    portENTER_CRITICAL(&lock);
    refresh_locked(clock_ms());
    level_snapshot_t copy = live;
    if (copy.result.status != LEVEL_OK) copy.rising = false;
    portEXIT_CRITICAL(&lock);
    return copy;
}

esp_err_t level_settings_handler(httpd_req_t *req)
{
    char body[192];
    web_form_t form;
    if (!read_form(req, body, sizeof(body), &form))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige instellingen");
    uint32_t empty, full, span, trip, reset, rise = 0;
    const char *set_rise = form_value(&form, RISE_KEY);
    bool cm = form_value(&form, "trip_cm") || form_value(&form, "reset_cm");
    if ((cm && (form_value(&form, "trip_pct") || form_value(&form, "reset_pct"))) ||
        (set_rise && !form_uint(set_rise, 1, &rise)) ||
        !form_uint(form_value(&form, "empty_uv"), 220000, &empty) ||
        !form_uint(form_value(&form, "full_uv"), 950000, &full) ||
        !form_uint(form_value(&form, "span_cm"), 100, &span) || span != 100 ||
        !form_uint(form_value(&form, cm ? "trip_cm" : "trip_pct"), 100, &trip) ||
        !form_uint(form_value(&form, cm ? "reset_cm" : "reset_pct"), 99, &reset) || reset >= trip)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Controleer het bereik, de ijkpunten en de alarmgrenzen.");

    level_config_t next = {.empty_uv=empty, .full_uv=full, .span_cm=span,
                           .trip_pct=trip, .reset_pct=reset};
    if (!level_config_valid(next))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige kalibratie");
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(LEVEL_NVS, NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        err = nvs_set_blob(nvs, SETTINGS_KEY, &next, sizeof(next));
        if (err == ESP_OK && set_rise) err = nvs_set_u8(nvs, RISE_KEY, (uint8_t)rise);
        if (err == ESP_OK) err = nvs_commit(nvs);
        nvs_close(nvs);
    }
    if (err != ESP_OK)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Opslaan mislukt");

    portENTER_CRITICAL(&lock);
    live.config = next;
    if (set_rise) live.rise_enabled = rise != 0;
    // Keep an active alarm latched until the reset height is reached.
    trend = (trend_t){0};
    live.rising = false;
    refresh_locked(clock_ms());
    portEXIT_CRITICAL(&lock);
    return httpd_resp_sendstr(req, "OK");
}

int level_status_fields(char *json, size_t size, const level_snapshot_t *s)
{
    static const char *names[] = {"offline", "adc_error", "current_low", "current_high", "ok", "waiting"};
    const level_config_t c = s->config;
    const level_result_t r = s->result;
    bool ok = r.status == LEVEL_OK;
    bool online = r.status != LEVEL_OFFLINE;
    char adc[20] = "null", current[20] = "null", pct[12] = "null", mm[16] = "null";
    if (online && r.status != LEVEL_ADC_FAULT) {
        snprintf(adc, sizeof(adc), "%" PRIu32 ".%03" PRIu32, s->packet.adc_uv/1000, s->packet.adc_uv%1000);
        snprintf(current, sizeof(current), "%" PRId32 ".%03" PRId32, r.current_ua/1000, r.current_ua%1000);
    }
    if (ok) {
        snprintf(pct, sizeof(pct), "%u.%u", r.permille/10, r.permille%10);
        if (c.span_cm) snprintf(mm, sizeof(mm), "%" PRIu32, r.height_mm);
    }
    return snprintf(json, size,
        "\"bedroom\":%s,\"rising\":%s,\"espnow_online\":%s,\"water_alarm\":%s,\"sensor_level\":%s,"
        "\"rise_enabled\":%s,\"low_pending\":%s,"
        "\"sensor_status\":\"%s\",\"level_pct\":%s,\"level_mm\":%s,"
        "\"adc_mv\":%s,\"current_ma\":%s,\"seq\":%" PRIu32 ",\"rssi\":%d,"
        "\"span_cm\":%u,\"trip_pct\":%u,\"reset_pct\":%u,"
        "\"trip_cm\":%u,\"reset_cm\":%u,"
        "\"empty_uv\":%" PRIu32 ",\"full_uv\":%" PRIu32 ",",
#if CONFIG_IDF_TARGET_ESP32S3
        "true",
#else
        "false",
#endif
        s->rising ? "true" : "false", online ? "true" : "false", r.alarm ? "true" : "false", ok ? (r.alarm ? "0":"1") : "null",
        s->rise_enabled ? "true" : "false", r.low_pending ? "true" : "false",
        names[r.status], pct, mm, adc, current, s->packet.seq, s->rssi,
        c.span_cm, c.trip_pct, c.reset_pct, c.trip_pct, c.reset_pct, c.empty_uv, c.full_uv);
}
