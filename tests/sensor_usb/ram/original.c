#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "driver/usb_serial_jtag.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "level_adc.h"
#include "water_level.h"
#if !CONFIG_APP_BUILD_TYPE_PURE_RAM_APP || !CONFIG_IDF_TARGET_ESP32C3
#error Only for ESP32-C3 running from RAM.
#endif
static void report(const char *s) {
    usb_serial_jtag_write_bytes(s,strlen(s),pdMS_TO_TICKS(40));
}
void app_main(void) {
    usb_serial_jtag_driver_config_t usb = {.tx_buffer_size = 2048, .rx_buffer_size = 256};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    vTaskDelay(pdMS_TO_TICKS(400));
    char buf[192];
    const esp_err_t err=level_adc_init();
    snprintf(buf,sizeof(buf),"DRY start ADC1_CH3 GPIO3 atten=6dB samples=32 init=%d\r\n",err);
    report(buf);
    if(err!=ESP_OK) return;
    const char *names[] = {"offline","adc_fault","low","high","ok"};
    TickType_t next=xTaskGetTickCount();
    for(unsigned i=1;i<=120;i++){
        uint32_t uv=level_adc_read_uv();
        level_result_t r=level_evaluate(level_defaults(),true,uv,false);
        snprintf(buf,sizeof buf,"DRY %u %lu %" PRIu32 " %" PRId32 " %u %s %d\r\n",
                 i,(unsigned long)(esp_timer_get_time()/1000),uv,r.current_ua,r.permille,
                 names[r.status],r.alarm);
        report(buf);
        vTaskDelayUntil(&next,pdMS_TO_TICKS(500));
    }
    report("DRY done\r\n");
}
