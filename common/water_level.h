#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// The old GPIO10 switch has a different packet type. Never interpret it as a level.
#define LEVEL_MAGIC UINT32_C(0x314C5057)  // "WPL1" on ESP32-C3
#define GATEWAY_BEACON_MAGIC UINT32_C(0x47545759)
#define LEVEL_TIMEOUT_MS 5000
#define LEVEL_ADC_ERROR UINT32_MAX

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t channel;
    uint8_t reserved[3];
    uint64_t uptime_ms;
} gateway_beacon_t;

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t seq;
    uint64_t uptime_ms;
    uint32_t adc_uv;  // Mean calibrated GPIO3 voltage, or LEVEL_ADC_ERROR
} level_packet_t;
_Static_assert(sizeof(level_packet_t) == 20, "Unexpected ESP-NOW packet layout");

static inline bool level_decode(const uint8_t *data, size_t size, level_packet_t *p)
{
    if (!data || size != sizeof(*p)) return false;
    memcpy(p, data, size);
    return p->magic == LEVEL_MAGIC && (p->adc_uv <= 1800000 || p->adc_uv == LEVEL_ADC_ERROR);
}

typedef struct {
    uint32_t empty_uv;
    uint32_t full_uv;
    uint16_t span_cm;       // zero means the transmitter range is unknown
    uint8_t trip_pct;
    uint8_t reset_pct;
} level_config_t;

// Current loop: R1 || (R2+R3) followed by R3/(R2+R3)
// 470 * 1000 / (470 + 10000 + 1000) ohms = 40.97646 mV/mA.
static inline level_config_t level_defaults(void)
{
    return (level_config_t){.empty_uv=163906, .full_uv=819529, .span_cm=100,
                            .trip_pct=90, .reset_pct=85};
}

// For local C3 electrical diagnostics only. Height is calculated by the gateway.
// No automatic zeroing on reboot: the probe may already be submerged.
static inline level_config_t level_installed(void)
{
    level_config_t c = level_defaults();
    const uint32_t nominal_span = c.full_uv - c.empty_uv;
    c.empty_uv = 152583;
    c.full_uv = c.empty_uv + nominal_span;
    return c;
}

// Two-point profile. GPIO3 read 152380 uV dry and 223204 uV at 20 cm.
// Extrapolate linearly to a 100 cm display. The physical probe range is separate.
static inline level_config_t level_gateway(void)
{
    level_config_t c = level_defaults();
    c.empty_uv = 152380;
    const uint32_t reference_20cm_uv = 223204;
    c.full_uv = c.empty_uv + 5 * (reference_20cm_uv - c.empty_uv);
    c.span_cm = 100;
    c.trip_pct = 15;   // With a 100 cm span, one stored step is one cm.
    c.reset_pct = 10;
    return c;
}

static inline bool level_config_valid(level_config_t c)
{
    return c.empty_uv >= 120000 && c.empty_uv <= 220000 &&
           c.full_uv >= 250000 && c.full_uv <= 950000 &&
           c.full_uv >= c.empty_uv + 100000 &&
           c.span_cm <= 10000 && c.trip_pct <= 100 && c.trip_pct > c.reset_pct;
}

typedef enum {
    LEVEL_OFFLINE, LEVEL_ADC_FAULT, LEVEL_LOW_CURRENT, LEVEL_HIGH_CURRENT, LEVEL_OK,
    LEVEL_WAITING  // Debouncing at start-up before the first valid measurement.
} level_status_t;

typedef struct {
    level_status_t status;
    int32_t current_ua;
    uint16_t permille;
    uint32_t height_mm;
    bool alarm;
    bool low_pending;
} level_result_t;

static inline bool level_fresh(bool received, uint64_t last_ms, uint64_t now_ms)
{
    return received && now_ms >= last_ms && now_ms - last_ms <= LEVEL_TIMEOUT_MS;
}

// No floats or ADC driver dependencies, also used by the host tests.
static inline level_result_t level_evaluate(level_config_t c, bool online, uint32_t uv,
                                             bool was_high)
{
    level_result_t r = {.status=LEVEL_OFFLINE};
    if (!online) return r;
    r.status = LEVEL_ADC_FAULT;
    if (uv == LEVEL_ADC_ERROR || !level_config_valid(c)) return r;

    int64_t span = c.full_uv - c.empty_uv;
    int64_t delta = (int64_t)uv - c.empty_uv;
    // Electrical diagnostics use the physical divider, independently of water calibration.
    // Vin [uV] * (470 + 10000 + 1000) / (470 * 1000) gives estimated loop current [uA].
    r.current_ua = (int32_t)(((uint64_t)uv * 11470 + 235000) / 470000);
    if (r.current_ua < 3600) { r.status = LEVEL_LOW_CURRENT; return r; }
    if (r.current_ua > 21000) { r.status = LEVEL_HIGH_CURRENT; return r; }

    r.status = LEVEL_OK;
    if (delta < 0) delta = 0;
    if (delta > span) delta = span;
    r.permille = (uint16_t)((delta * 1000 + span/2) / span);
    r.height_mm = (uint32_t)((delta * c.span_cm * 10 + span/2) / span);
    r.alarm = was_high ? r.permille > c.reset_pct * 10 : r.permille >= c.trip_pct * 10;
    return r;
}
