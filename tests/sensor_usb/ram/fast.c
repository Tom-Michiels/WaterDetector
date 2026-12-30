#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_rom_sys.h"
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
    adc_oneshot_unit_handle_t unit;
    adc_oneshot_unit_init_cfg_t init={.unit_id=ADC_UNIT_1};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init,&unit));
    adc_cali_handle_t cal;
    adc_cali_curve_fitting_config_t cfg={.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_3,.atten=ADC_ATTEN_DB_6,.bitwidth=ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cfg,&cal));
    const adc_oneshot_chan_cfg_t channel={.atten=ADC_ATTEN_DB_6,.bitwidth=ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_config_channel(unit,ADC_CHANNEL_3,&channel));
    report("DRY start GPIO3 6dB samples=10000 1000Hz mV\r\n");
    static uint16_t values[10000];
    unsigned long worst=0, minstep=2000;
    TickType_t next=xTaskGetTickCount();
    unsigned long prev=0;
    for(int j=0;j<10000;j++){
        vTaskDelayUntil(&next,pdMS_TO_TICKS(1));
        unsigned long t=(unsigned long)esp_timer_get_time();
        if(j && t-prev>worst) worst=t-prev;
        if(j && t-prev<minstep) minstep=t-prev;
        prev=t;
        int raw,mv;
        ESP_ERROR_CHECK(adc_oneshot_read(unit,ADC_CHANNEL_3,&raw));
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cal,raw,&mv));
        values[j]=mv;
    }
    snprintf(buf,sizeof buf,"DRY spacing_us %lu %lu\r\n",minstep,worst);
    report(buf);
    for(int i=0;i<10000;i+=20){
        int n=snprintf(buf,sizeof buf,"DRY %d",i);
        for(int p=i;p<i+20;p++) n+=snprintf(buf+n,sizeof(buf)-n," %u",values[p]);
        strcat(buf,"\r\n");
        report(buf);
        vTaskDelay(pdMS_TO_TICKS(3));
    }
    report("DRY done\r\n");
}
