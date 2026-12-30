#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_now.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "level_adc.h"
#include "water_level.h"

#define SEND_INTERVAL_MS 500
#define BEACON_LOCK_TIMEOUT_MS 15000
#define CHANNEL_COUNT 13

static const char *TAG = "sensor_node";

static const uint8_t BROADCAST_MAC[ESP_NOW_ETH_ALEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const uint8_t CHANNELS[CHANNEL_COUNT] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};

static uint8_t s_current_channel = 1;
static size_t s_channel_index;
static uint64_t s_channel_lock_until_ms;
static uint8_t s_requested_channel;
static uint32_t s_beacon_count;
static portMUX_TYPE s_channel_state_lock = portMUX_INITIALIZER_UNLOCKED;

static void wifi_init_sta_only(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_sta()) {
        ESP_LOGE(TAG, "Failed to create default Wi-Fi STA netif");
        ESP_ERROR_CHECK(ESP_FAIL);
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_channel(CHANNELS[0], WIFI_SECOND_CHAN_NONE));
    s_current_channel = CHANNELS[0];
    s_channel_index = 0;
    s_channel_lock_until_ms = 0;

    ESP_LOGI(TAG, "Wi-Fi started in STA mode. Channel hopping enabled for ESP-NOW discovery");
}

static void sensor_set_channel(uint8_t channel)
{
    if (channel < 1 || channel > 13 || channel == s_current_channel) {
        return;
    }

    esp_err_t err = esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    if (err == ESP_OK) {
        s_current_channel = channel;
        ESP_LOGI(TAG, "Switched to channel %u", s_current_channel);
    } else {
        ESP_LOGW(TAG, "Failed to switch channel %u: %s", channel, esp_err_to_name(err));
    }
}

static void maybe_hop_channel(uint64_t now_ms)
{
    uint8_t requested_channel = 0;
    uint64_t lock_until_ms = 0;

    portENTER_CRITICAL(&s_channel_state_lock);
    requested_channel = s_requested_channel;
    s_requested_channel = 0;
    lock_until_ms = s_channel_lock_until_ms;
    portEXIT_CRITICAL(&s_channel_state_lock);

    if (requested_channel >= 1 && requested_channel <= 13) {
        sensor_set_channel(requested_channel);
    }

    // Stay for at least one full gateway beacon interval (700 ms) per channel.
    static uint64_t hop_after = 1000;
    if (now_ms < lock_until_ms || now_ms < hop_after) {
        return;
    }

    hop_after = now_ms + 1000;
    s_channel_index = (s_channel_index + 1) % CHANNEL_COUNT;
    sensor_set_channel(CHANNELS[s_channel_index]);
}

static void handle_gateway_beacon(const uint8_t *data, int len)
{
    if (!data || len != sizeof(gateway_beacon_t)) {
        return;
    }

    gateway_beacon_t beacon;
    memcpy(&beacon, data, sizeof(beacon));
    if (beacon.magic != GATEWAY_BEACON_MAGIC || beacon.channel < 1 || beacon.channel > 13) {
        return;
    }

    portENTER_CRITICAL(&s_channel_state_lock);
    ++s_beacon_count;
    s_requested_channel = beacon.channel;
    s_channel_lock_until_ms = (uint64_t)(esp_timer_get_time() / 1000ULL) + BEACON_LOCK_TIMEOUT_MS;
    portEXIT_CRITICAL(&s_channel_state_lock);
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void espnow_recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    (void)info;
    handle_gateway_beacon(data, len);
}
#else
static void espnow_recv_cb(const uint8_t *mac_addr, const uint8_t *data, int len)
{
    (void)mac_addr;
    handle_gateway_beacon(data, len);
}
#endif

static void espnow_init(void)
{
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(espnow_recv_cb));

    esp_now_peer_info_t peer = {
        .channel = 0,
        .ifidx = WIFI_IF_STA,
        .encrypt = false,
    };
    memcpy(peer.peer_addr, BROADCAST_MAC, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    ESP_LOGI(TAG, "ESP-NOW ready (broadcast)");
}

// Same timing as the bench test: 50 groups of 32 calibrated conversions in 400 ms.
static uint32_t read_window(void)
{
    _Static_assert(configTICK_RATE_HZ == 1000, "8 ms ADC timing requires 1000 Hz ticks");
    TickType_t next = xTaskGetTickCount();
    uint32_t total = 0;
    for (unsigned i = 0; i < 50; ++i) {
        uint32_t uv = level_adc_read_uv();
        if (uv == LEVEL_ADC_ERROR) return LEVEL_ADC_ERROR;
        total += uv;
        vTaskDelayUntil(&next, pdMS_TO_TICKS(8));
    }
    return (total + 25) / 50;
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    const esp_err_t adc_status = level_adc_init();
    if (adc_status != ESP_OK) {
        ESP_LOGE(TAG, "GPIO3 ADC/calibration unavailable (%s), reporting a fault",
                 esp_err_to_name(adc_status));
    }

    wifi_init_sta_only();
    espnow_init();

    uint8_t mac[6] = {0};
    ESP_ERROR_CHECK(esp_wifi_get_mac(WIFI_IF_STA, mac));
    ESP_LOGI(TAG, "Sensor MAC: %02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    uint32_t seq = 0;
    TickType_t next = xTaskGetTickCount();
    while (true) {
        uint64_t now_ms = (uint64_t)(esp_timer_get_time() / 1000ULL);
        maybe_hop_channel(now_ms);

        uint32_t uv = (adc_status == ESP_OK) ? read_window() : LEVEL_ADC_ERROR;
        level_packet_t pkt = {
            .magic = LEVEL_MAGIC,
            .seq = seq++,
            .adc_uv = uv,
            .uptime_ms = esp_timer_get_time() / 1000ULL,
        };

        portENTER_CRITICAL(&s_channel_state_lock);
        uint32_t beacons = s_beacon_count;
        portEXIT_CRITICAL(&s_channel_state_lock);
        // The gateway may override the height profile in NVS. Always send actual voltage.
        level_result_t r = level_evaluate(level_installed(), true, pkt.adc_uv, false);
        ESP_LOGI(TAG, "TX seq=%" PRIu32 " uv=%" PRIu32 " ch=%u beacons=%" PRIu32
                      " ua=%" PRId32 " status=%d", pkt.seq, pkt.adc_uv, s_current_channel,
                      beacons, r.current_ua, r.status);

        esp_err_t err = esp_now_send(BROADCAST_MAC, (const uint8_t *)&pkt, sizeof(pkt));
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "esp_now_send failed: %s", esp_err_to_name(err));
        }

        vTaskDelayUntil(&next, pdMS_TO_TICKS(SEND_INTERVAL_MS));
    }
}
