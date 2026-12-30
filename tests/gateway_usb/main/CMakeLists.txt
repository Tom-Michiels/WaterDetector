idf_component_register(SRCS "gateway_test.c" EMBED_FILES "stem.pcm" INCLUDE_DIRS "." REQUIRES esp_driver_gpio esp_driver_i2s esp_driver_usb_serial_jtag esp_driver_pcnt esp_timer)
