idf_component_register(
    SRCS "gateway_main.c" "level_monitor.c" "panel.c"
    EMBED_TXTFILES "index.html"
    EMBED_FILES "../spraak.bin"
    INCLUDE_DIRS "." "../../common"
    REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_http_server esp_http_client
             esp_timer mdns mbedtls esp_driver_gpio esp_driver_i2s)
