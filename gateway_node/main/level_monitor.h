#pragma once
#include "water_level.h"
#include "esp_http_server.h"

typedef struct {
    level_config_t config;
    level_packet_t packet;
    level_result_t result;
    int8_t rssi;
    bool rise_enabled;
    bool rising;
} level_snapshot_t;

void level_monitor_init(void);
void level_receive(const uint8_t *data, size_t size, int8_t rssi);
level_snapshot_t level_snapshot(void);
esp_err_t level_settings_handler(httpd_req_t *req);
// Writes comma-separated fields including a final comma for the rest of /api/status.
int level_status_fields(char *json, size_t size, const level_snapshot_t *s);
