#pragma once
#include "water_level.h"

#define RISE_START_PERMILLE 10    // 1 cm over 30 s on the 0–100 cm scale
#define RISE_STOP_PERMILLE  3
#define ANNOUNCE_INTERVAL_MS UINT64_C(60000)
#define WIFI_ALARM_DELAY_MS UINT64_C(60000)

// Keep retrying immediately. Only the warning depends on the outage duration.
static inline bool wifi_alarm_due(bool configured, bool connected,
                                  uint64_t lost_since_ms, uint64_t now_ms)
{
    return configured && !connected && lost_since_ms != 0 && now_ms >= lost_since_ms &&
           now_ms - lost_since_ms >= WIFI_ALARM_DELAY_MS;
}

typedef struct {
    uint64_t start_ms;
    uint32_t sum;
    uint16_t history[6];
    uint16_t samples;
    uint8_t count, slot;
    bool active;
} trend_t;

// Compare distinct 5-second means 30 seconds apart. Do not compare across data gaps.
static inline void trend_update(trend_t *t, uint64_t now, level_result_t r)
{
    if (r.status != LEVEL_OK) { *t = (trend_t){0}; return; }
    if (!t->samples) t->start_ms = now;
    if (now - t->start_ms >= 5000) {
        if (t->samples < 4 || now - t->start_ms > 7500) {
            *t = (trend_t){0};
        } else {
            const uint16_t avg = (t->sum + t->samples/2) / t->samples;
            if (t->count == 6) {
                int delta = (int)avg - t->history[t->slot];
                t->active = t->active ? delta > RISE_STOP_PERMILLE : delta >= RISE_START_PERMILLE;
            } else {
                ++t->count;
            }
            t->history[t->slot] = avg;
            t->slot = (t->slot + 1) % 6;
        }
        t->start_ms = now;
        t->sum = t->samples = 0;
    }
    t->sum += r.permille;
    ++t->samples;
}

typedef enum {
    SAY_OK, SAY_OFFLINE, SAY_ADC, SAY_LOW, SAY_HIGH_CURRENT, SAY_WIFI,
    SAY_RISING, SAY_HIGH_WATER, SAY_COUNT, SAY_NONE = SAY_COUNT
} notice_t;

// The anodes share 3V3. Each GPIO sinks the current for its own indicator.
typedef struct {
    uint8_t green;
    uint8_t red;
} panel_levels_t;

static inline panel_levels_t panel_levels(notice_t state, uint64_t now_ms)
{
    const bool normal = state == SAY_OK;
    const bool flash_on = state != SAY_NONE && now_ms % 1000 < 500;
    return (panel_levels_t){.green = normal ? 0 : 1, .red = !normal && flash_on ? 0 : 1};
}

static inline notice_t notice_for(level_result_t r, bool rising, bool wifi_problem)
{
    switch (r.status) {
        case LEVEL_WAITING: return wifi_problem ? SAY_WIFI : SAY_NONE;
        case LEVEL_OFFLINE: return SAY_OFFLINE;
        case LEVEL_ADC_FAULT: return SAY_ADC;
        case LEVEL_LOW_CURRENT: return SAY_LOW;
        case LEVEL_HIGH_CURRENT: return SAY_HIGH_CURRENT;
        case LEVEL_OK: break;
    }
    if (r.alarm) return SAY_HIGH_WATER;
    if (rising) return SAY_RISING;
    if (wifi_problem) return SAY_WIFI;
    return SAY_OK;
}

typedef struct {
    bool raw, stable, water;
    uint64_t changed, next;
} notifier_t;

static inline notice_t notice_step(notifier_t *t, uint64_t now, notice_t state, bool pressed)
{
    if (pressed != t->raw) { t->raw = pressed; t->changed = now; }
    bool edge = false;
    if (t->raw != t->stable && now - t->changed >= 40) {
        t->stable = t->raw;
        edge = t->stable;
    }
    const bool water = state == SAY_RISING || state == SAY_HIGH_WATER;
    const bool due = water && (!t->water || now >= t->next);
    t->water = water;
    if (due) t->next = now + ANNOUNCE_INTERVAL_MS;
    return due || edge ? state : SAY_NONE;
}
