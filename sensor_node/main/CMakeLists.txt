idf_component_register(SRCS "sensor_main.c" "level_adc.c"
                       INCLUDE_DIRS "." "../../common"
                       REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_timer esp_adc)
