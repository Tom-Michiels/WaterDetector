set(sources "gateway_main_v2.c" "level_monitor.c")
set(drivers esp_driver_gpio)
if(IDF_TARGET STREQUAL "esp32s3")
    list(APPEND sources "bedroom.c")
    list(APPEND drivers esp_driver_i2s)
    set(audio "${CMAKE_CURRENT_LIST_DIR}/../../bedroom_node/spraak.bin")
else()
    list(APPEND drivers esp_driver_ledc)
endif()
idf_component_register(SRCS ${sources}
    EMBED_TXTFILES "index.html"
    EMBED_FILES ${audio}
    INCLUDE_DIRS "." "../../common"
    REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_http_server esp_http_client
             esp_timer mdns mbedtls ${drivers})
# This component is also compiled outside bedroom_node. Keep the workstation
# path out of ESP_ERROR_CHECK diagnostics in shared firmware images.
target_compile_options(${COMPONENT_LIB} PRIVATE "-fmacro-prefix-map=${CMAKE_CURRENT_LIST_DIR}=gateway_node/main")
