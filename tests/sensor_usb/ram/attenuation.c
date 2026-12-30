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
    const adc_atten_t att[]={ADC_ATTEN_DB_0,ADC_ATTEN_DB_2_5,ADC_ATTEN_DB_6,ADC_ATTEN_DB_12};
    adc_cali_handle_t cal[4];
    for(int k=0;k<4;k++){
        adc_cali_curve_fitting_config_t cfg={.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_3,.atten=att[k],.bitwidth=ADC_BITWIDTH_DEFAULT};
        ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cfg,&cal[k]));
    }
    report("DRY start GPIO3 microvolts dB=0,2.5,6,12 samples=100/setting\r\n");
    TickType_t next=xTaskGetTickCount();
    for(unsigned i=1;i<=60;i++){
        unsigned long t0=(unsigned long)(esp_timer_get_time()/1000);
        unsigned long sum[4]={0};
        TickType_t sample=next;
        for(int j=0;j<100;j++){
            for(int q=0;q<4;q++){
                int k=(q+i+j)%4,raw,mv;
                const adc_oneshot_chan_cfg_t channel={.atten=att[k],.bitwidth=ADC_BITWIDTH_DEFAULT};
                ESP_ERROR_CHECK(adc_oneshot_config_channel(unit,ADC_CHANNEL_3,&channel));
                ESP_ERROR_CHECK(adc_oneshot_read(unit,ADC_CHANNEL_3,&raw));
                esp_rom_delay_us(90);
                ESP_ERROR_CHECK(adc_oneshot_read(unit,ADC_CHANNEL_3,&raw));
                ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cal[k],raw,&mv));
                sum[k]+=mv;
            }
            vTaskDelayUntil(&sample,pdMS_TO_TICKS(4));
        }
        snprintf(buf,sizeof buf,"DRY %u %lu %lu %lu %lu %lu %lu\r\n",
            i,t0,sum[0]*10,sum[1]*10,sum[2]*10,sum[3]*10,(unsigned long)(esp_timer_get_time()/1000)-t0);
        report(buf);
        vTaskDelayUntil(&next,pdMS_TO_TICKS(500));
    }
    report("DRY done\r\n");
}
