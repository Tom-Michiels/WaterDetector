#include "bedroom.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

// ESP32-S3 SuperMini, 3V3 LED modules with internal resistors, cathodes on GPIO (active low).
#define BCLK GPIO_NUM_4
#define WS   GPIO_NUM_5
#define DIN  GPIO_NUM_6
#define KEY  GPIO_NUM_7
#define GREEN GPIO_NUM_8
#define RED   GPIO_NUM_9
#define VOICE_PERCENT 55
#define SAMPLE_RATE 16000
static i2s_chan_handle_t tx;
static QueueHandle_t notices;
static notice_t current = SAY_OFFLINE;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
extern const uint8_t speech[] asm("_binary_spraak_bin_start");
extern const uint8_t speech_end[] asm("_binary_spraak_bin_end");

static notice_t latest(void)
{
    portENTER_CRITICAL(&mux);
    notice_t n = current;
    portEXIT_CRITICAL(&mux);
    return n;
}

void bedroom_update(notice_t state)
{
    portENTER_CRITICAL(&mux);
    current = state;
    portEXIT_CRITICAL(&mux);
}

static uint32_t offset_at(unsigned i)
{
    uint32_t v;
    memcpy(&v, speech + 4*i, 4);
    return v;
}

static void play(notice_t n)
{
    // Stored mono. Send identical L/R channels so every MAX98357A channel mode works.
    int16_t block[256*2];
    uint32_t pos = offset_at(n), end = offset_at(n+1);
    while (pos < end) {
        size_t frames = (end - pos)/2;
        if (frames > 256) frames = 256;
        for (size_t i=0; i<frames; ++i) {
            int16_t mono;
            memcpy(&mono, speech + pos + 2*i, 2);
            block[2*i] = block[2*i+1] = (int16_t)((int32_t)mono * VOICE_PERCENT / 100);
        }
        size_t written = 0;
        if (i2s_channel_write(tx, block, frames*4, &written, 400) != ESP_OK || written != frames*4) {
            ESP_LOGE("spraak", "I2S uitvoer onderbroken");
            return;
        }
        pos += frames*2;
    }
}

static void speech_task(void *arg)
{
    (void)arg;
    notice_t n;
    while (true) {
        if (xQueueReceive(notices, &n, portMAX_DELAY) == pdTRUE && n == latest()) play(n);
    }
}

static void panel_task(void *arg)
{
    (void)arg;
    notifier_t t = {0};
    while (true) {
        uint64_t now = (uint64_t)esp_timer_get_time()/1000;
        notice_t n = latest();
        panel_levels_t pins = panel_levels(n, now);
        gpio_set_level(GREEN, pins.green);
        gpio_set_level(RED, pins.red);
        notice_t say = notice_step(&t, now, n, gpio_get_level(KEY) == 0);
        if (say != SAY_NONE) xQueueOverwrite(notices, &say);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void bedroom_start(void)
{
    ESP_ERROR_CHECK(speech_end - speech >= 4*(SAY_COUNT+1) ? ESP_OK : ESP_ERR_INVALID_SIZE);
    ESP_ERROR_CHECK(offset_at(0) == 4*(SAY_COUNT+1) ? ESP_OK : ESP_ERR_INVALID_SIZE);
    for (unsigned i=0; i<SAY_COUNT; ++i) {
        ESP_ERROR_CHECK(offset_at(i+1) > offset_at(i) && !(offset_at(i+1) & 1) &&
                        offset_at(i+1) <= (size_t)(speech_end-speech) ? ESP_OK : ESP_ERR_INVALID_SIZE);
    }
    const gpio_config_t outputs = {.pin_bit_mask=(1ULL<<RED)|(1ULL<<GREEN),.mode=GPIO_MODE_OUTPUT};
    const gpio_config_t button = {.pin_bit_mask=1ULL<<KEY,.mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE};
    // Preload both outputs high before enabling them so neither LED flashes on boot.
    ESP_ERROR_CHECK(gpio_set_level(GREEN, 1));
    ESP_ERROR_CHECK(gpio_set_level(RED, 1));
    ESP_ERROR_CHECK(gpio_config(&outputs));
    ESP_ERROR_CHECK(gpio_config(&button));

    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    channel.auto_clear_after_cb = true;
    channel.dma_frame_num = 128;
    channel.dma_desc_num = 4;
    ESP_ERROR_CHECK(i2s_new_channel(&channel,&tx,NULL));
    i2s_std_config_t std = {
        .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
        .gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=BCLK,.ws=WS,.dout=DIN,.din=I2S_GPIO_UNUSED}
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx,&std));
    ESP_ERROR_CHECK(i2s_channel_enable(tx));
    notices = xQueueCreate(1,sizeof(notice_t));
    ESP_ERROR_CHECK(notices ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(speech_task,"spraak",5120,NULL,5,NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(panel_task,"paneel",3072,NULL,4,NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
