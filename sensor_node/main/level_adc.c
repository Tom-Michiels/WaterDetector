#include "level_adc.h"
#include "water_level.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_check.h"
#include "esp_rom_sys.h"

#define SAMPLE_COUNT 32
#define CHANNEL ADC_CHANNEL_3     // ADC1_CH3 = GPIO3 on ESP32-C3
#define ATTEN ADC_ATTEN_DB_6
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cal;

esp_err_t level_adc_init(void)
{
    const adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
    const adc_oneshot_chan_cfg_t channel = {.atten = ATTEN, .bitwidth = ADC_BITWIDTH_DEFAULT};
    const adc_cali_curve_fitting_config_t curve = {
        .unit_id = ADC_UNIT_1, .chan = CHANNEL, .atten = ATTEN, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit, &adc), "peil", "ADC1");
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(adc, CHANNEL, &channel), "peil", "GPIO3");
    return adc_cali_create_scheme_curve_fitting(&curve, &cal);
}

uint32_t level_adc_read_uv(void)
{
    if (!cal) return LEVEL_ADC_ERROR;
    uint32_t sum_mv = 0;
    for (int i = 0; i < SAMPLE_COUNT; ++i) {
        int raw, mv;
        if (adc_oneshot_read(adc, CHANNEL, &raw) != ESP_OK ||
            adc_cali_raw_to_voltage(cal, raw, &mv) != ESP_OK || mv < 0 || mv > 1800) {
            return LEVEL_ADC_ERROR;
        }
        sum_mv += (uint32_t)mv;
        esp_rom_delay_us(120);
    }
    return (sum_mv * 1000 + SAMPLE_COUNT / 2) / SAMPLE_COUNT;
}
