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
        unsigned long t0=(unsigned long)(esp_timer_get_time()/1000);
        uint32_t first=0,lo=UINT32_MAX,hi=0,total=0;
        unsigned fail=0,low=0;
        TickType_t sample=next;
        for(int j=0;j<50;j++){
            uint32_t x=level_adc_read_uv();
            if(j==0) first=x;
            if(x==LEVEL_ADC_ERROR){++fail;}
            else {
                if(x<lo)lo=x;
                if(x>hi)hi=x;
                total+=x;
                if(level_evaluate(level_defaults(),true,x,false).status==LEVEL_LOW_CURRENT) ++low;
            }
            vTaskDelayUntil(&sample,pdMS_TO_TICKS(8));
        }
        uint32_t uv=fail ? LEVEL_ADC_ERROR : (total+25)/50;
        level_result_t a=level_evaluate(level_defaults(),true,first,false);
        level_result_t b=level_evaluate(level_defaults(),true,uv,false);
        snprintf(buf,sizeof buf,"DRY %u %lu %lu %s %lu %s %lu %lu %u %u %lu\r\n",
            i,t0,(unsigned long)first,names[a.status],(unsigned long)uv,names[b.status],
            (unsigned long)lo,(unsigned long)hi,low,fail,(unsigned long)(esp_timer_get_time()/1000)-t0);
        report(buf);
        vTaskDelayUntil(&next,pdMS_TO_TICKS(500));
    }
    report("DRY done\r\n");
}
