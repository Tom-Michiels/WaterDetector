#include <inttypes.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <unistd.h>

#include "mbedtls/base64.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl.h"

#include "driver/gpio.h"
#if CONFIG_IDF_TARGET_ESP32S3
#include "bedroom.h"
#else
#include "driver/ledc.h"
#endif
#include "esp_err.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_now.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "mdns.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

#include "level_monitor.h"
#include "bedroom_logic.h"
#include "form_http.h"
#include "esp_crt_bundle.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include <time.h>
#include "freertos/queue.h"

#define LED_ESPNOW_GPIO GPIO_NUM_4
#define LED_WIFI_GPIO   GPIO_NUM_3
#define LED_ALARM_GPIO  GPIO_NUM_5
#define BUZZER_GPIO     GPIO_NUM_6

#define BEACON_INTERVAL_MS 700
#define WIFI_RECONNECT_INTERVAL_MS 12000
#define AP_FALLBACK_DELAY_MS 60000
#define OUTPUTS_TASK_MS   125
#define BUZZER_FREQ_HZ    1000

#define MAX_WIFI_NETWORKS 8
#define MAX_SSID_LEN 32
#define MAX_PASS_LEN 64

#define CONFIG_NAMESPACE "gateway_cfg"
#define CONFIG_KEY "state"
#define SMTP_IO_TIMEOUT_MS 6000

static const char *TAG = "gateway_node";
static const uint8_t BROADCAST_MAC[ESP_NOW_ETH_ALEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct {
    char ssid[MAX_SSID_LEN + 1];
    char pass[MAX_PASS_LEN + 1];
} wifi_cred_t;

typedef struct {
    uint8_t version;
    uint8_t network_count;
    uint8_t buzzer_on_wifi_loss;
    uint8_t buzzer_on_sensor_loss;
    uint8_t buzzer_on_water;
    wifi_cred_t networks[MAX_WIFI_NETWORKS];
    char email_recipients[256];
    char smtp_host[96];
    uint16_t smtp_port;
    uint8_t smtp_security;
    char smtp_username[96];
    char smtp_password[96];
    char smtp_from[96];
} gateway_config_t;

typedef struct {
    uint8_t version;
    uint8_t network_count;
    uint8_t led_brightness_pct;
    uint8_t buzzer_on_wifi_loss;
    uint8_t buzzer_on_sensor_loss;
    uint8_t buzzer_on_water;
    wifi_cred_t networks[MAX_WIFI_NETWORKS];
    char email_recipients[256];
    char smtp_host[96];
    uint16_t smtp_port;
    char smtp_username[96];
    char smtp_password[96];
    char smtp_from[96];
} gateway_config_v3_t;

typedef struct {
    uint8_t version;
    uint8_t network_count;
    uint8_t led_brightness_pct;
    uint8_t buzzer_on_wifi_loss;
    uint8_t buzzer_on_sensor_loss;
    uint8_t buzzer_on_water;
    wifi_cred_t networks[MAX_WIFI_NETWORKS];
    char email_recipients[256];
    char smtp_host[96];
    uint16_t smtp_port;
    uint8_t smtp_security;
    char smtp_username[96];
    char smtp_password[96];
    char smtp_from[96];
} gateway_config_v4_t;

typedef enum {
    SMTP_SECURITY_NONE = 0,
    SMTP_SECURITY_STARTTLS = 1,
    SMTP_SECURITY_TLS = 2,
} smtp_security_mode_t;

typedef struct {
    int sock;
    bool tls_active;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_entropy_context entropy;
    mbedtls_net_context net;
} smtp_conn_t;

typedef struct {
    bool wifi_connected;
    bool ap_running;
    uint8_t wifi_channel;
    uint64_t wifi_lost_since_ms;
    uint64_t last_connect_attempt_ms;
    int next_network_idx;
} runtime_state_t;

static gateway_config_t g_cfg;
static runtime_state_t g_state;
static portMUX_TYPE g_lock = portMUX_INITIALIZER_UNLOCKED;
static esp_netif_t *g_sta_netif;

static uint64_t now_ms(void)
{
    return (uint64_t)(esp_timer_get_time() / 1000ULL);
}

static void load_default_config(void)
{
    memset(&g_cfg, 0, sizeof(g_cfg));
    g_cfg.version = 5;
    g_cfg.buzzer_on_wifi_loss = 0;
    g_cfg.buzzer_on_sensor_loss = 1;
    g_cfg.buzzer_on_water = 1;
    g_cfg.smtp_port = 587;
    g_cfg.smtp_security = SMTP_SECURITY_STARTTLS;
}

static bool sanitize_config_values(void)
{
    bool changed = false;

    for (unsigned i = 0; i < g_cfg.network_count; ++i) {
        g_cfg.networks[i].ssid[MAX_SSID_LEN] = 0;
        g_cfg.networks[i].pass[MAX_PASS_LEN] = 0;
    }
    g_cfg.smtp_host[sizeof(g_cfg.smtp_host)-1] = 0;
    g_cfg.smtp_from[sizeof(g_cfg.smtp_from)-1] = 0;
    g_cfg.smtp_username[sizeof(g_cfg.smtp_username)-1] = 0;
    g_cfg.smtp_password[sizeof(g_cfg.smtp_password)-1] = 0;
    g_cfg.email_recipients[sizeof(g_cfg.email_recipients)-1] = 0;
    if (g_cfg.smtp_port == 0) {
        g_cfg.smtp_port = 587;
        changed = true;
    }

    if (g_cfg.smtp_security > SMTP_SECURITY_TLS) {
        g_cfg.smtp_security = SMTP_SECURITY_STARTTLS;
        changed = true;
    }

    return changed;
}

// The HTTP server has one writer. Publish the entire configuration to readers
// after NVS accepts it. Never hold the spinlock over flash or network operations.
static void copy_config(gateway_config_t *dst)
{
    portENTER_CRITICAL(&g_lock);
    *dst = g_cfg;
    portEXIT_CRITICAL(&g_lock);
}

static esp_err_t save_config(httpd_req_t *req, const gateway_config_t *next)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(CONFIG_NAMESPACE, NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        err = nvs_set_blob(nvs, CONFIG_KEY, next, sizeof(*next));
        if (err == ESP_OK) err = nvs_commit(nvs);
        nvs_close(nvs);
    }
    if (err != ESP_OK)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Opslaan mislukt");
    portENTER_CRITICAL(&g_lock);
    g_cfg = *next;
    if (g_state.next_network_idx >= g_cfg.network_count) g_state.next_network_idx = 0;
    portEXIT_CRITICAL(&g_lock);
    return httpd_resp_sendstr(req, "OK");
}

static void load_config_from_nvs(void)
{
    load_default_config();

    nvs_handle_t nvs;
    if (nvs_open(CONFIG_NAMESPACE, NVS_READWRITE, &nvs) != ESP_OK) {
        return;
    }

    size_t required = sizeof(g_cfg);
    esp_err_t err = nvs_get_blob(nvs, CONFIG_KEY, &g_cfg, &required);

    if ((err == ESP_ERR_NVS_INVALID_LENGTH || (err == ESP_OK && g_cfg.version == 4)) && required == sizeof(gateway_config_v4_t)) {
        gateway_config_v4_t v4 = {0};
        size_t v4_size = sizeof(v4);
        if (nvs_get_blob(nvs, CONFIG_KEY, &v4, &v4_size) == ESP_OK && v4.version == 4 && v4.network_count <= MAX_WIFI_NETWORKS) {
            load_default_config();
            g_cfg.network_count = v4.network_count;
            g_cfg.buzzer_on_wifi_loss = v4.buzzer_on_wifi_loss;
            g_cfg.buzzer_on_sensor_loss = v4.buzzer_on_sensor_loss;
            g_cfg.buzzer_on_water = v4.buzzer_on_water;
            memcpy(g_cfg.networks, v4.networks, sizeof(g_cfg.networks));
            strlcpy(g_cfg.email_recipients, v4.email_recipients, sizeof(g_cfg.email_recipients));
            strlcpy(g_cfg.smtp_host, v4.smtp_host, sizeof(g_cfg.smtp_host));
            g_cfg.smtp_port = v4.smtp_port;
            g_cfg.smtp_security = v4.smtp_security;
            strlcpy(g_cfg.smtp_username, v4.smtp_username, sizeof(g_cfg.smtp_username));
            strlcpy(g_cfg.smtp_password, v4.smtp_password, sizeof(g_cfg.smtp_password));
            strlcpy(g_cfg.smtp_from, v4.smtp_from, sizeof(g_cfg.smtp_from));
            sanitize_config_values();
            nvs_set_blob(nvs, CONFIG_KEY, &g_cfg, sizeof(g_cfg));
            nvs_commit(nvs);
            nvs_close(nvs);
            return;
        }
    }

    if ((err == ESP_ERR_NVS_INVALID_LENGTH || (err == ESP_OK && g_cfg.version == 3)) && required == sizeof(gateway_config_v3_t)) {
        gateway_config_v3_t v3 = {0};
        size_t v3_size = sizeof(v3);
        if (nvs_get_blob(nvs, CONFIG_KEY, &v3, &v3_size) == ESP_OK && v3.version == 3 && v3.network_count <= MAX_WIFI_NETWORKS) {
            load_default_config();
            g_cfg.network_count = v3.network_count;
            g_cfg.buzzer_on_wifi_loss = v3.buzzer_on_wifi_loss;
            g_cfg.buzzer_on_sensor_loss = v3.buzzer_on_sensor_loss;
            g_cfg.buzzer_on_water = v3.buzzer_on_water;
            memcpy(g_cfg.networks, v3.networks, sizeof(g_cfg.networks));
            strlcpy(g_cfg.email_recipients, v3.email_recipients, sizeof(g_cfg.email_recipients));
            strlcpy(g_cfg.smtp_host, v3.smtp_host, sizeof(g_cfg.smtp_host));
            g_cfg.smtp_port = v3.smtp_port;
            strlcpy(g_cfg.smtp_username, v3.smtp_username, sizeof(g_cfg.smtp_username));
            strlcpy(g_cfg.smtp_password, v3.smtp_password, sizeof(g_cfg.smtp_password));
            strlcpy(g_cfg.smtp_from, v3.smtp_from, sizeof(g_cfg.smtp_from));
            sanitize_config_values();
            nvs_set_blob(nvs, CONFIG_KEY, &g_cfg, sizeof(g_cfg));
            nvs_commit(nvs);
            nvs_close(nvs);
            return;
        }
    }

    if (err != ESP_OK || required != sizeof(g_cfg) || g_cfg.version != 5 || g_cfg.network_count > MAX_WIFI_NETWORKS) {
        load_default_config();
        nvs_set_blob(nvs, CONFIG_KEY, &g_cfg, sizeof(g_cfg));
        nvs_commit(nvs);
    } else if (sanitize_config_values()) {
        nvs_set_blob(nvs, CONFIG_KEY, &g_cfg, sizeof(g_cfg));
        nvs_commit(nvs);
    }
    nvs_close(nvs);
}

#if !CONFIG_IDF_TARGET_ESP32S3
static void link_led_set(gpio_num_t pin, bool on)
{
    gpio_set_level(pin, on ? 0 : 1);
}

static void alarm_led_set(bool on)
{
    gpio_set_level(LED_ALARM_GPIO, on ? 0 : 1);
}

static void buzzer_set(bool on)
{
    if (on) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 128);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    } else {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

static void init_outputs(void)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = BUZZER_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_cfg));

    ledc_channel_config_t buzzer_ch = {
        .gpio_num = BUZZER_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&buzzer_ch));
    buzzer_set(false);

    gpio_config_t led_io = {
        .pin_bit_mask = (1ULL << LED_ESPNOW_GPIO) | (1ULL << LED_WIFI_GPIO) | (1ULL << LED_ALARM_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&led_io));

    gpio_set_direction(LED_ESPNOW_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_WIFI_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(LED_ALARM_GPIO, GPIO_MODE_OUTPUT);

    link_led_set(LED_ESPNOW_GPIO, false);
    link_led_set(LED_WIFI_GPIO, false);
    alarm_led_set(false);
}

#endif

static void start_ap_if_needed(void)
{
    bool ap_running;
    portENTER_CRITICAL(&g_lock);
    ap_running = g_state.ap_running;
    portEXIT_CRITICAL(&g_lock);
    if (ap_running) {
        return;
    }

    // Wi-Fi is already running. A device-specific WPA2 code is available
    // locally on the serial console only while the setup network is started.
    char code[17] = {0};
    nvs_handle_t nvs;
    if (nvs_open(CONFIG_NAMESPACE, NVS_READWRITE, &nvs) != ESP_OK) return;
    size_t size = sizeof(code);
    esp_err_t err = nvs_get_str(nvs, "setup_code", code, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        uint8_t bytes[16];
        esp_fill_random(bytes, sizeof(bytes));
        for (size_t i = 0; i < sizeof(bytes); ++i)
            code[i] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"[bytes[i] & 31];
        err = nvs_set_str(nvs, "setup_code", code);
        if (err == ESP_OK) err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    if (err != ESP_OK || strlen(code) != sizeof(code)-1) {
        ESP_LOGE(TAG, "Instelcode niet beschikbaar");
        return;
    }
    wifi_config_t ap_cfg = {0};
    strcpy((char *)ap_cfg.ap.ssid, "WaterGateway-Setup");
    strlcpy((char *)ap_cfg.ap.password, code, sizeof(ap_cfg.ap.password));
    ap_cfg.ap.ssid_len = strlen((char *)ap_cfg.ap.ssid);
    ap_cfg.ap.channel = 1;
    ap_cfg.ap.max_connection = 4;
    ap_cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;

    if (esp_wifi_set_mode(WIFI_MODE_APSTA) != ESP_OK) return;
    if (esp_wifi_set_config(WIFI_IF_AP, &ap_cfg) != ESP_OK) {
        esp_wifi_set_mode(WIFI_MODE_STA);
        return;
    }

    portENTER_CRITICAL(&g_lock);
    g_state.ap_running = true;
    portEXIT_CRITICAL(&g_lock);

    ESP_LOGW(TAG, "WaterGateway-Setup | Instelcode %s", code);
}

static void stop_ap_if_running(void)
{
    bool ap_running;
    portENTER_CRITICAL(&g_lock);
    ap_running = g_state.ap_running;
    portEXIT_CRITICAL(&g_lock);
    if (!ap_running) {
        return;
    }

    if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK) return;
    portENTER_CRITICAL(&g_lock);
    g_state.ap_running = false;
    portEXIT_CRITICAL(&g_lock);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    (void)arg;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        portENTER_CRITICAL(&g_lock);
        g_state.wifi_connected = false;
        g_state.wifi_channel = 0;
        if (g_state.wifi_lost_since_ms == 0) {
            g_state.wifi_lost_since_ms = now_ms();
        }
        portEXIT_CRITICAL(&g_lock);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        uint8_t primary = 0;
        wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
        esp_wifi_get_channel(&primary, &second);

        portENTER_CRITICAL(&g_lock);
        g_state.wifi_connected = true;
        g_state.wifi_channel = primary;
        g_state.wifi_lost_since_ms = 0;
        portEXIT_CRITICAL(&g_lock);

        ESP_LOGI(TAG, "Wi-Fi connected: " IPSTR " ch=%u", IP2STR(&event->ip_info.ip), primary);
    }
}

static void wifi_init(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    g_sta_netif = esp_netif_create_default_wifi_sta();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    // The application stores its own credentials. Avoid persisting every retry.
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    if (g_sta_netif) {
        esp_err_t err = esp_netif_set_hostname(g_sta_netif, "water");
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Failed to set hostname to water: %s", esp_err_to_name(err));
        }
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static void mdns_init_service(void)
{
    esp_err_t err = mdns_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "mDNS init failed: %s", esp_err_to_name(err));
        return;
    }

    mdns_hostname_set("water");
    mdns_instance_name_set("Water-Detector");
    mdns_service_add("Water-Detector Web", "_http", "_tcp", 80, NULL, 0);
    ESP_LOGI(TAG, "mDNS started: http://water.local");
}

static void network_manager_task(void *arg)
{
    (void)arg;
    while (true) {
        uint64_t now = now_ms();
        wifi_cred_t cred = {0};
        portENTER_CRITICAL(&g_lock);
        bool connected = g_state.wifi_connected;
        unsigned count = g_cfg.network_count;
        if (!count || connected) g_state.wifi_lost_since_ms = 0;
        else if (!g_state.wifi_lost_since_ms) g_state.wifi_lost_since_ms = now;
        bool fallback = !count || (now >= g_state.wifi_lost_since_ms &&
                        now - g_state.wifi_lost_since_ms >= AP_FALLBACK_DELAY_MS);
        bool connect = !connected && count && (!g_state.last_connect_attempt_ms ||
                      now - g_state.last_connect_attempt_ms >= WIFI_RECONNECT_INTERVAL_MS);
        if (connect) {
            unsigned i = g_state.next_network_idx % count;
            cred = g_cfg.networks[i];
            g_state.next_network_idx = (i + 1) % count;
            g_state.last_connect_attempt_ms = now;
        }
        portEXIT_CRITICAL(&g_lock);

        if (connected) stop_ap_if_running();
        else if (fallback) start_ap_if_needed();
        if (connect) {
            wifi_config_t cfg = {0};
            memcpy(cfg.sta.ssid, cred.ssid, sizeof(cfg.sta.ssid));
            memcpy(cfg.sta.password, cred.pass, sizeof(cfg.sta.password));
            cfg.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
            cfg.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
            if (esp_wifi_set_config(WIFI_IF_STA, &cfg) != ESP_OK || esp_wifi_connect() != ESP_OK)
                ESP_LOGW(TAG, "Wifi opnieuw proberen bij de volgende poging");
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void espnow_process_payload(const uint8_t *data, int len, int8_t rssi)
{
    if (len > 0) level_receive(data, (size_t)len, rssi);
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void espnow_recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    int8_t rssi = (info && info->rx_ctrl) ? info->rx_ctrl->rssi : 0;
    espnow_process_payload(data, len, rssi);
}
#else
static void espnow_recv_cb(const uint8_t *mac_addr, const uint8_t *data, int len)
{
    (void)mac_addr;
    espnow_process_payload(data, len, 0);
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
}

static uint8_t current_wifi_channel(void)
{
    uint8_t primary = 0;
    wifi_second_chan_t second = WIFI_SECOND_CHAN_NONE;
    if (esp_wifi_get_channel(&primary, &second) != ESP_OK) {
        return 0;
    }
    return primary;
}

static void gateway_beacon_task(void *arg)
{
    (void)arg;

    while (true) {
        uint8_t channel = current_wifi_channel();

        portENTER_CRITICAL(&g_lock);
        g_state.wifi_channel = channel;
        channel = g_state.wifi_channel;
        portEXIT_CRITICAL(&g_lock);

        if (channel > 0) {
            gateway_beacon_t beacon = {
                .magic = GATEWAY_BEACON_MAGIC,
                .channel = channel,
                .reserved = {0},
                .uptime_ms = now_ms(),
            };
            esp_now_send(BROADCAST_MAC, (const uint8_t *)&beacon, sizeof(beacon));
        }

        vTaskDelay(pdMS_TO_TICKS(BEACON_INTERVAL_MS));
    }
}

static void smtp_conn_init(smtp_conn_t *conn)
{
    memset(conn, 0, sizeof(*conn));
    conn->sock = -1;
    conn->net.fd = -1;
    mbedtls_ssl_init(&conn->ssl);
    mbedtls_ssl_config_init(&conn->conf);
    mbedtls_ctr_drbg_init(&conn->ctr_drbg);
    mbedtls_entropy_init(&conn->entropy);
}

static void smtp_conn_close(smtp_conn_t *conn)
{
    if (conn->tls_active) {
        mbedtls_ssl_close_notify(&conn->ssl);
    }
    mbedtls_ssl_free(&conn->ssl);
    mbedtls_ssl_config_free(&conn->conf);
    mbedtls_ctr_drbg_free(&conn->ctr_drbg);
    mbedtls_entropy_free(&conn->entropy);

    if (conn->sock >= 0) {
        close(conn->sock);
        conn->sock = -1;
        conn->net.fd = -1;
    }
}

static int smtp_conn_write_raw(smtp_conn_t *conn, const uint8_t *data, size_t len)
{
    size_t sent = 0;
    while (sent < len) {
        int n = 0;
        if (conn->tls_active) {
            n = mbedtls_ssl_write(&conn->ssl, data + sent, len - sent);
            if (n == MBEDTLS_ERR_SSL_WANT_READ || n == MBEDTLS_ERR_SSL_WANT_WRITE) {
                continue;
            }
        } else {
            n = send(conn->sock, data + sent, len - sent, 0);
        }
        if (n <= 0) {
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

static int smtp_conn_read_raw(smtp_conn_t *conn, uint8_t *data, size_t len)
{
    if (conn->tls_active) {
        while (true) {
            int n = mbedtls_ssl_read(&conn->ssl, data, len);
            if (n == MBEDTLS_ERR_SSL_WANT_READ || n == MBEDTLS_ERR_SSL_WANT_WRITE) {
                continue;
            }
            return n;
        }
    }
    return recv(conn->sock, data, len, 0);
}

static bool smtp_tls_upgrade(smtp_conn_t *conn, const char *host)
{
    int ret = mbedtls_ctr_drbg_seed(&conn->ctr_drbg,
                                    mbedtls_entropy_func,
                                    &conn->entropy,
                                    (const unsigned char *)"water_smtp",
                                    strlen("water_smtp"));
    if (ret != 0) {
        return false;
    }

    ret = mbedtls_ssl_config_defaults(&conn->conf,
                                      MBEDTLS_SSL_IS_CLIENT,
                                      MBEDTLS_SSL_TRANSPORT_STREAM,
                                      MBEDTLS_SSL_PRESET_DEFAULT);
    if (ret != 0) {
        return false;
    }

    if (esp_crt_bundle_attach(&conn->conf) != ESP_OK) return false;
    mbedtls_ssl_conf_authmode(&conn->conf, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_rng(&conn->conf, mbedtls_ctr_drbg_random, &conn->ctr_drbg);

    ret = mbedtls_ssl_setup(&conn->ssl, &conn->conf);
    if (ret != 0) {
        return false;
    }
    if (!host || !*host || mbedtls_ssl_set_hostname(&conn->ssl, host) != 0) return false;

    conn->net.fd = conn->sock;
    mbedtls_ssl_set_bio(&conn->ssl, &conn->net, mbedtls_net_send, mbedtls_net_recv, NULL);

    while ((ret = mbedtls_ssl_handshake(&conn->ssl)) != 0) {
        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
            return false;
        }
    }

    conn->tls_active = true;
    return true;
}

static int smtp_sendf(smtp_conn_t *conn, const char *fmt, ...)
{
    char out[512];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(out, sizeof(out), fmt, args);
    va_end(args);
    if (n <= 0 || n >= (int)sizeof(out)) {
        return -1;
    }
    return smtp_conn_write_raw(conn, (const uint8_t *)out, (size_t)n);
}

static bool smtp_read_line(smtp_conn_t *conn, char *line, size_t line_len)
{
    if (line_len == 0) {
        return false;
    }

    size_t i = 0;
    while (i + 1 < line_len) {
        char c = 0;
        int n = smtp_conn_read_raw(conn, (uint8_t *)&c, 1);
        if (n <= 0) {
            return false;
        }
        line[i++] = c;
        if (c == '\n') {
            break;
        }
    }
    line[i] = '\0';
    return i > 0;
}

static bool smtp_expect_code(smtp_conn_t *conn, int expected_code)
{
    char line[384];
    for (unsigned i = 0; i < 64 && smtp_read_line(conn, line, sizeof(line)); ++i) {
        if (strlen(line) < 5 || !strchr(line, '\n') ||
            !isdigit((unsigned char)line[0]) || !isdigit((unsigned char)line[1]) ||
            !isdigit((unsigned char)line[2])) return false;
        int code = (line[0]-'0')*100 + (line[1]-'0')*10 + line[2]-'0';
        if (code != expected_code) return false;
        if (line[3] == ' ' || line[3] == '\r') return true;
        if (line[3] != '-') return false;
    }
    return false;
}

static int smtp_connect_socket(const char *host, uint16_t port)
{
    char port_str[8];
    snprintf(port_str, sizeof(port_str), "%u", (unsigned)port);

    struct addrinfo hints = {
        .ai_family = AF_UNSPEC,
        .ai_socktype = SOCK_STREAM,
        .ai_protocol = IPPROTO_TCP,
    };
    struct addrinfo *res = NULL;
    if (getaddrinfo(host, port_str, &hints, &res) != 0 || !res) {
        return -1;
    }

    int sock = -1;
    for (struct addrinfo *it = res; it != NULL; it = it->ai_next) {
        sock = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (sock < 0) {
            continue;
        }

        struct timeval tv = {
            .tv_sec = SMTP_IO_TIMEOUT_MS / 1000,
            .tv_usec = (SMTP_IO_TIMEOUT_MS % 1000) * 1000,
        };
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

        if (connect(sock, it->ai_addr, it->ai_addrlen) == 0) {
            break;
        }
        close(sock);
        sock = -1;
    }

    freeaddrinfo(res);
    return sock;
}

static bool smtp_send_to_recipient(smtp_conn_t *conn, const char *recipient)
{
    if (smtp_sendf(conn, "RCPT TO:<%s>\r\n", recipient) != 0) {
        return false;
    }
    return smtp_expect_code(conn, 250);
}

static void send_email_smtp(const char *event, const char *message)
{
    gateway_config_t cfg;
    copy_config(&cfg);
    if (cfg.smtp_host[0] == '\0' || cfg.smtp_from[0] == '\0' || cfg.email_recipients[0] == '\0') {
        return;
    }

    smtp_security_mode_t security = (cfg.smtp_security <= SMTP_SECURITY_TLS)
                                      ? (smtp_security_mode_t)cfg.smtp_security
                                      : SMTP_SECURITY_STARTTLS;
    uint16_t smtp_port = cfg.smtp_port;
    if (smtp_port == 0) {
        smtp_port = (security == SMTP_SECURITY_TLS) ? 465 : 587;
    }

    if (security == SMTP_SECURITY_NONE && cfg.smtp_username[0]) {
        ESP_LOGW(TAG, "SMTP met gebruikersnaam vereist TLS");
        return;
    }
    if (security != SMTP_SECURITY_NONE && time(NULL) < 1704067200) {
        // Only the mail worker waits for SNTP. Never block local alerts.
        static bool started;
        if (!started) {
            esp_sntp_config_t sync = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
            started = esp_netif_sntp_init(&sync) == ESP_OK;
        }
        if (!started || esp_netif_sntp_sync_wait(pdMS_TO_TICKS(12000)) != ESP_OK) {
            ESP_LOGW(TAG, "SMTP overgeslagen wegens ontbrekende systeemtijd");
            return;
        }
    }
    smtp_conn_t conn;
    smtp_conn_init(&conn);

    conn.sock = smtp_connect_socket(cfg.smtp_host, smtp_port);
    if (conn.sock < 0) {
        ESP_LOGW(TAG, "SMTP connect failed");
        smtp_conn_close(&conn);
        return;
    }
    conn.net.fd = conn.sock;

    bool ok = true;
    if (security == SMTP_SECURITY_TLS) {
        ok = smtp_tls_upgrade(&conn, cfg.smtp_host);
        if (ok) {
            ok = smtp_expect_code(&conn, 220);
        }
        if (ok) {
            ok = smtp_sendf(&conn, "EHLO water.local\r\n") == 0 && smtp_expect_code(&conn, 250);
        }
    } else {
        ok = smtp_expect_code(&conn, 220);
        if (ok) {
            ok = smtp_sendf(&conn, "EHLO water.local\r\n") == 0 && smtp_expect_code(&conn, 250);
        }
        if (ok && security == SMTP_SECURITY_STARTTLS) {
            ok = smtp_sendf(&conn, "STARTTLS\r\n") == 0 && smtp_expect_code(&conn, 220);
            if (ok) {
                ok = smtp_tls_upgrade(&conn, cfg.smtp_host);
            }
            if (ok) {
                ok = smtp_sendf(&conn, "EHLO water.local\r\n") == 0 && smtp_expect_code(&conn, 250);
            }
        }
    }

    if (ok && cfg.smtp_username[0] != '\0') {
        char user_b64[192];
        char pass_b64[192];
        size_t user_b64_len = 0;
        size_t pass_b64_len = 0;
        ok = (mbedtls_base64_encode((unsigned char *)user_b64,
                                    sizeof(user_b64),
                                    &user_b64_len,
                                    (const unsigned char *)cfg.smtp_username,
                                    strlen(cfg.smtp_username)) == 0) &&
             (mbedtls_base64_encode((unsigned char *)pass_b64,
                                    sizeof(pass_b64),
                                    &pass_b64_len,
                                    (const unsigned char *)cfg.smtp_password,
                                    strlen(cfg.smtp_password)) == 0);
        if (ok) {
            ok = smtp_sendf(&conn, "AUTH LOGIN\r\n") == 0 && smtp_expect_code(&conn, 334) &&
                 smtp_sendf(&conn, "%s\r\n", user_b64) == 0 && smtp_expect_code(&conn, 334) &&
                 smtp_sendf(&conn, "%s\r\n", pass_b64) == 0 && smtp_expect_code(&conn, 235);
        }
    }

    if (ok) {
        ok = smtp_sendf(&conn, "MAIL FROM:<%s>\r\n", cfg.smtp_from) == 0 && smtp_expect_code(&conn, 250);
    }

    char recipients_copy[sizeof(cfg.email_recipients)];
    bool has_rcpt = false;
    if (ok) {
        strncpy(recipients_copy, cfg.email_recipients, sizeof(recipients_copy));
        recipients_copy[sizeof(recipients_copy) - 1] = '\0';

        char *next = NULL;
        char *token = strtok_r(recipients_copy, ",", &next);
        while (token && ok) {
            while (*token && isspace((unsigned char)*token)) {
                token++;
            }
            char *end = token + strlen(token);
            while (end > token && isspace((unsigned char)*(end - 1))) {
                *(--end) = '\0';
            }
            if (token[0] != '\0') {
                ok = smtp_send_to_recipient(&conn, token);
                has_rcpt = has_rcpt || ok;
            }
            token = strtok_r(NULL, ",", &next);
        }
        ok = ok && has_rcpt;
    }

    if (ok) {
        ok = smtp_sendf(&conn, "DATA\r\n") == 0 && smtp_expect_code(&conn, 354);
    }

    if (ok) {
        ok = smtp_sendf(&conn,
                        "From: %s\r\n"
                        "To: %s\r\n"
                        "Subject: [Water-Detector] %s\r\n"
                        "Content-Type: text/plain; charset=UTF-8\r\n"
                        "\r\n"
                        "%s\r\n"
                        ".\r\n",
                        cfg.smtp_from,
                        cfg.email_recipients,
                        event,
                        message) == 0 &&
             smtp_expect_code(&conn, 250);
    }

    smtp_sendf(&conn, "QUIT\r\n");
    smtp_conn_close(&conn);

    if (!ok) {
        ESP_LOGW(TAG, "SMTP send failed for event=%s", event);
    }
}

// Network timeouts must never hold up alarm LEDs, the buzzer or the web UI.
typedef struct {
    const char *event;
    char message[128];
} mail_event_t;
static QueueHandle_t mail_queue;

static bool queue_mail(const char *event, const char *message)
{
    mail_event_t job = {.event = event};
    strlcpy(job.message, message, sizeof(job.message));
    if (xQueueSend(mail_queue, &job, 0) == pdTRUE) return true;
    ESP_LOGW(TAG, "E-mailwachtrij vol");
    return false;
}

static void mail_task(void *arg)
{
    (void)arg;
    mail_event_t job;
    while (true) {
        if (xQueueReceive(mail_queue, &job, portMAX_DELAY) == pdTRUE) {
            send_email_smtp(job.event, job.message);
        }
    }
}

static void outputs_task(void *arg)
{
    (void)arg;
#if !CONFIG_IDF_TARGET_ESP32S3
    bool blink = false;
#endif
    uint32_t logged_seq = UINT32_MAX;
    bool previous_alarm = false;
    level_status_t previous = LEVEL_OFFLINE;
    while (true) {
        const level_snapshot_t s = level_snapshot();
        const level_result_t r = s.result;
        const bool online = r.status != LEVEL_OFFLINE;
        const bool waiting = r.status == LEVEL_WAITING;
        const bool fault = online && !waiting && r.status != LEVEL_OK;
        // Log outside the Wi-Fi callback and its critical section.
        if ((online && s.packet.seq != logged_seq) || (!waiting && r.status != previous)) {
            logged_seq = s.packet.seq;
            ESP_LOGI(TAG, "RX seq=%" PRIu32 " uv=%" PRIu32 " rssi=%d status=%d mm=%" PRIu32
                     " rising=%d alarm=%d", s.packet.seq, s.packet.adc_uv, s.rssi, r.status,
                     r.height_mm, s.rising, r.alarm);
        }

        portENTER_CRITICAL(&g_lock);
        const bool wifi_loss = wifi_alarm_due(g_cfg.network_count > 0, g_state.wifi_connected,
                                               g_state.wifi_lost_since_ms, now_ms());
#if CONFIG_IDF_TARGET_ESP32S3
        portEXIT_CRITICAL(&g_lock);
        bedroom_update(notice_for(r, s.rising, wifi_loss));
#else
        const bool wifi = g_state.wifi_connected;
        const bool sound = (g_cfg.buzzer_on_wifi_loss && wifi_loss) ||
                           (g_cfg.buzzer_on_sensor_loss && (!online || fault)) ||
                           (g_cfg.buzzer_on_water && r.alarm);
        portEXIT_CRITICAL(&g_lock);

        blink = !blink;
        link_led_set(LED_ESPNOW_GPIO, online || blink);
        link_led_set(LED_WIFI_GPIO, wifi || blink);
        alarm_led_set(fault || (r.alarm && blink));
        buzzer_set(sound);
#endif

        if (!previous_alarm && r.alarm) {
            char msg[128];
            snprintf(msg, sizeof(msg), "Hoog waterpeil (%u,%u cm, grens %u cm)",
                     (unsigned)(r.height_mm/10), (unsigned)(r.height_mm%10), s.config.trip_pct);
            queue_mail("water_detected", msg);
        }
        if (!waiting && previous != r.status) {
            if (!online) {
                queue_mail("sensor_disconnected", "Verbinding met de meetmodule verbroken");
            } else if (fault) {
                const char *why = r.status == LEVEL_ADC_FAULT ? "ADC-fout op de meetmodule" :
                                  r.status == LEVEL_LOW_CURRENT ? "Lusstroom te laag" : "Lusstroom te hoog";
                queue_mail("sensor_fault", why);
            } else if (previous == LEVEL_OFFLINE) {
                queue_mail("sensor_reconnected", "Verbinding met de meetmodule hersteld");
            } else {
                queue_mail("sensor_restored", "Waterpeilmeting hersteld");
            }
        }
        if (!waiting) previous = r.status;
        previous_alarm = r.alarm;
        vTaskDelay(pdMS_TO_TICKS(OUTPUTS_TASK_MS));
    }
}

static bool json_append(char *json, size_t json_size, int *offset, const char *fmt, ...)
{
    if (!json || !offset || *offset < 0 || (size_t)*offset >= json_size) {
        return false;
    }

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(json + *offset, json_size - (size_t)*offset, fmt, args);
    va_end(args);

    if (written < 0) {
        return false;
    }

    if ((size_t)written >= (json_size - (size_t)*offset)) {
        return false;
    }

    *offset += written;
    return true;
}

static bool json_append_escaped_string(char *json, size_t json_size, int *offset, const char *text)
{
    if (!json_append(json, json_size, offset, "\"")) {
        return false;
    }

    for (const unsigned char *p = (const unsigned char *)text; p && *p; ++p) {
        if (*p == '"' || *p == '\\') {
            if (!json_append(json, json_size, offset, "\\%c", *p)) {
                return false;
            }
        } else if (*p < 0x20U) {
            if (!json_append(json, json_size, offset, "\\u%04x", *p)) {
                return false;
            }
        } else {
            if (!json_append(json, json_size, offset, "%c", *p)) {
                return false;
            }
        }
    }

    return json_append(json, json_size, offset, "\"");
}

static esp_err_t status_api_handler(httpd_req_t *req)
{
    const level_snapshot_t sensor = level_snapshot();
    portENTER_CRITICAL(&g_lock);
    const runtime_state_t state = g_state;
    const bool configured = g_cfg.network_count > 0;
    portEXIT_CRITICAL(&g_lock);

    const bool wifi_fault = wifi_alarm_due(configured, state.wifi_connected,
                                            state.wifi_lost_since_ms, now_ms());
    wifi_ap_record_t ap_info = {0};
    bool has_ap = (state.wifi_connected && esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK);
    char json[896] = "{";
    int count = level_status_fields(json + 1, sizeof(json) - 1, &sensor);
    if (count < 0 || count >= (int)sizeof(json) - 1)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Status te lang");
    int offset = 1 + count;
    json_append(json, sizeof(json), &offset,
        "\"wifi_connected\":%s,\"wifi_pending\":%s,\"wifi_fault\":%s,"
        "\"ap_running\":%s,\"wifi_channel\":%u,\"ssid\":",
        state.wifi_connected ? "true" : "false",
        configured && !state.wifi_connected && !wifi_fault ? "true" : "false",
        wifi_fault ? "true" : "false",
        state.ap_running ? "true" : "false", state.wifi_channel);
    json_append_escaped_string(json, sizeof(json), &offset, has_ap ? (const char *)ap_info.ssid : "");
    if (has_ap)
        json_append(json, sizeof(json), &offset, ",\"wifi_rssi\":%d}", (int)ap_info.rssi);
    else
        json_append(json, sizeof(json), &offset, ",\"wifi_rssi\":null}");

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t add_network_handler(httpd_req_t *req)
{
    char body[512];
    web_form_t form;
    if (!read_form(req, body, sizeof(body), &form))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige wifi-instellingen");
    const char *ssid = form_value(&form, "ssid");
    const char *pass = form_value(&form, "password");
    if (!ssid || !*ssid || strlen(ssid) > MAX_SSID_LEN || (pass && strlen(pass) > MAX_PASS_LEN))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Controleer netwerknaam en wachtwoord");
    gateway_config_t next;
    copy_config(&next);
    unsigned i = 0;
    while (i < next.network_count && strcmp(next.networks[i].ssid, ssid)) ++i;
    if (i >= MAX_WIFI_NETWORKS)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Maximaal acht netwerken");
    if (i == next.network_count) ++next.network_count;
    next.networks[i] = (wifi_cred_t){0};
    strlcpy(next.networks[i].ssid, ssid, sizeof(next.networks[i].ssid));
    strlcpy(next.networks[i].pass, pass ? pass : "", sizeof(next.networks[i].pass));
    return save_config(req, &next);
}

static esp_err_t list_networks_handler(httpd_req_t *req)
{
    char json[1024];
    int offset = 0;
    if (!json_append(json, sizeof(json), &offset, "{\"networks\":[")) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "JSON build failed");
    }

    portENTER_CRITICAL(&g_lock);
    for (int i = 0; i < g_cfg.network_count; ++i) {
        if (i > 0 && !json_append(json, sizeof(json), &offset, ",")) {
            portEXIT_CRITICAL(&g_lock);
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Too many SSIDs");
        }

        if (!json_append_escaped_string(json, sizeof(json), &offset, g_cfg.networks[i].ssid)) {
            portEXIT_CRITICAL(&g_lock);
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Too many SSIDs");
        }
    }
    portEXIT_CRITICAL(&g_lock);

    if (!json_append(json, sizeof(json), &offset, "]}")) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "JSON build failed");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t delete_network_handler(httpd_req_t *req)
{
    char body[256];
    web_form_t form;
    if (!read_form(req, body, sizeof(body), &form))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige netwerknaam");
    const char *ssid = form_value(&form, "ssid");
    if (!ssid || !*ssid)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Netwerknaam ontbreekt");
    gateway_config_t next;
    copy_config(&next);
    for (unsigned i = 0; i < next.network_count; ++i) {
        if (strcmp(next.networks[i].ssid, ssid)) continue;
        for (unsigned j = i + 1; j < next.network_count; ++j)
            next.networks[j - 1] = next.networks[j];
        next.networks[--next.network_count] = (wifi_cred_t){0};
        return save_config(req, &next);
    }
    return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Netwerk niet gevonden");
}

static esp_err_t settings_handler(httpd_req_t *req)
{
    char body[2304];
    web_form_t form;
    if (!read_form(req, body, sizeof(body), &form))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige instellingen");
    gateway_config_t next;
    copy_config(&next);
    struct text_field { const char *key; char *dest; size_t size; };
    const struct text_field strings[] = {
        {"email_recipients", next.email_recipients, sizeof(next.email_recipients)},
        {"smtp_host", next.smtp_host, sizeof(next.smtp_host)},
        {"smtp_from", next.smtp_from, sizeof(next.smtp_from)},
        {"smtp_username", next.smtp_username, sizeof(next.smtp_username)},
        {"smtp_password", next.smtp_password, sizeof(next.smtp_password)},
    };
    for (size_t i = 0; i < sizeof(strings)/sizeof(strings[0]); ++i) {
        const struct text_field *f = &strings[i];
        const char *v = form_value(&form, f->key);
        if (!v) continue;
        if (strlen(v) >= f->size)
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invoerveld te lang");
        memset(f->dest, 0, f->size);
        strlcpy(f->dest, v, f->size);
    }
    struct flag_field { const char *key; uint8_t *dest; };
    const struct flag_field flags[] = {
        {"buzzer_wifi_loss", &next.buzzer_on_wifi_loss},
        {"buzzer_sensor_loss", &next.buzzer_on_sensor_loss},
        {"buzzer_water", &next.buzzer_on_water},
    };
    uint32_t number;
    for (size_t i = 0; i < sizeof(flags)/sizeof(flags[0]); ++i) {
        const char *v = form_value(&form, flags[i].key);
        if (!v) continue;
        if (!form_uint(v, 1, &number)) goto invalid;
        *flags[i].dest = number;
    }
    const char *value = form_value(&form, "smtp_port");
    if (value) {
        if (!form_uint(value, 65535, &number) || !number) goto invalid;
        next.smtp_port = number;
    }
    value = form_value(&form, "smtp_security");
    if (value) {
        if (!form_uint(value, SMTP_SECURITY_TLS, &number)) goto invalid;
        next.smtp_security = number;
    }
    if (!next.smtp_username[0]) memset(next.smtp_password, 0, sizeof(next.smtp_password));
    if (next.smtp_security == SMTP_SECURITY_NONE && next.smtp_username[0])
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Kies STARTTLS of TLS voor aanmelding");
    if (next.smtp_password[0] && !form_value(&form, "smtp_password") &&
        (strcmp(next.smtp_host, g_cfg.smtp_host) || strcmp(next.smtp_username, g_cfg.smtp_username)))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Geef het wachtwoord opnieuw bij een andere server of gebruiker");
    return save_config(req, &next);
invalid:
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Controleer de poort en de instellingen");
}

static esp_err_t config_api_handler(httpd_req_t *req)
{
    char json[2048];
    int offset = 0;
    json_append(json, sizeof(json), &offset, "{");
    json_append(json, sizeof(json), &offset, "\"buzzer_wifi_loss\":%u,", g_cfg.buzzer_on_wifi_loss);
    json_append(json, sizeof(json), &offset, "\"buzzer_sensor_loss\":%u,", g_cfg.buzzer_on_sensor_loss);
    json_append(json, sizeof(json), &offset, "\"buzzer_water\":%u,", g_cfg.buzzer_on_water);
    json_append(json, sizeof(json), &offset, "\"smtp_port\":%u,", g_cfg.smtp_port);
    json_append(json, sizeof(json), &offset, "\"smtp_security\":%u,", g_cfg.smtp_security);
    json_append(json, sizeof(json), &offset, "\"email_recipients\":");
    json_append_escaped_string(json, sizeof(json), &offset, g_cfg.email_recipients);
    json_append(json, sizeof(json), &offset, ",\"smtp_host\":");
    json_append_escaped_string(json, sizeof(json), &offset, g_cfg.smtp_host);
    json_append(json, sizeof(json), &offset, ",\"smtp_username\":");
    json_append_escaped_string(json, sizeof(json), &offset, g_cfg.smtp_username);
    json_append(json, sizeof(json), &offset, ",\"smtp_from\":");
    json_append_escaped_string(json, sizeof(json), &offset, g_cfg.smtp_from);
    json_append(json, sizeof(json), &offset, "}");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t test_email_handler(httpd_req_t *req)
{
    if (!local_form_origin(req))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Ongeldige herkomst");
    if (!g_cfg.smtp_host[0] || !g_cfg.email_recipients[0] || !g_cfg.smtp_from[0])
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Sla eerst de e-mailinstellingen op");
    if (!queue_mail("test_email", "Dit is een testmail van de waterpeilmeter."))
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "E-mailwachtrij vol");
    httpd_resp_sendstr(req, "OK");
    return ESP_OK;
}

static esp_err_t root_handler(httpd_req_t *req)
{
    extern const char html[] asm("_binary_index_html_start");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    size_t total = strlen(html);
    size_t sent = 0;
    while (sent < total) {
        size_t chunk = total - sent;
        if (chunk > 2048) {
            chunk = 2048;
        }
        if (httpd_resp_send_chunk(req, html + sent, (ssize_t)chunk) != ESP_OK) {
            httpd_resp_send_chunk(req, NULL, 0);
            return ESP_FAIL;
        }
        sent += chunk;
    }
    return httpd_resp_send_chunk(req, NULL, 0);
}

static void start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 10;
    config.stack_size = 12288;

    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Webserver starten mislukt");
        return;
    }

    httpd_uri_t root = {.uri = "/", .method = HTTP_GET, .handler = root_handler, .user_ctx = NULL};
    httpd_uri_t status = {.uri = "/api/status", .method = HTTP_GET, .handler = status_api_handler, .user_ctx = NULL};
    httpd_uri_t list_networks = {.uri = "/api/networks", .method = HTTP_GET, .handler = list_networks_handler, .user_ctx = NULL};
    httpd_uri_t add_network = {.uri = "/api/networks/add", .method = HTTP_POST, .handler = add_network_handler, .user_ctx = NULL};
    httpd_uri_t delete_network = {.uri = "/api/networks/delete", .method = HTTP_POST, .handler = delete_network_handler, .user_ctx = NULL};
    httpd_uri_t settings = {.uri = "/api/settings", .method = HTTP_POST, .handler = settings_handler, .user_ctx = NULL};
    httpd_uri_t get_config = {.uri = "/api/config", .method = HTTP_GET, .handler = config_api_handler, .user_ctx = NULL};
    httpd_uri_t test_email = {.uri = "/api/email/test", .method = HTTP_POST, .handler = test_email_handler, .user_ctx = NULL};

    httpd_uri_t level = {.uri = "/api/level", .method = HTTP_POST, .handler = level_settings_handler};
    httpd_register_uri_handler(server, &level);
    httpd_register_uri_handler(server, &root);
    httpd_register_uri_handler(server, &status);
    httpd_register_uri_handler(server, &list_networks);
    httpd_register_uri_handler(server, &add_network);
    httpd_register_uri_handler(server, &delete_network);
    httpd_register_uri_handler(server, &settings);
    httpd_register_uri_handler(server, &get_config);
    httpd_register_uri_handler(server, &test_email);

    ESP_LOGI(TAG, "HTTP server started");
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    level_monitor_init();
    const level_config_t profile = level_snapshot().config;
    ESP_LOGI(TAG, "PROFILE empty_uv=%" PRIu32 " full_uv=%" PRIu32 " span_cm=%u",
             profile.empty_uv, profile.full_uv, profile.span_cm);
    mail_queue = xQueueCreate(6, sizeof(mail_event_t));
    ESP_ERROR_CHECK(mail_queue != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(mail_task, "mail", 16384, NULL, 3, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    load_config_from_nvs();
#if CONFIG_IDF_TARGET_ESP32S3
    bedroom_start();
#else
    init_outputs();
#endif
    wifi_init();
    mdns_init_service();
    espnow_init();
    start_webserver();

    ESP_ERROR_CHECK(xTaskCreate(outputs_task, "outputs_task", 4096, NULL, 4, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(gateway_beacon_task, "beacon_task", 3072, NULL, 4, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(network_manager_task, "network_mgr", 5120, NULL, 5, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
