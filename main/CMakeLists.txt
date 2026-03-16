idf_component_register(SRCS "TestWifi.c"
                       PRIV_REQUIRES spi_flash nvs_flash esp_wifi esp_http_server driver spiffs
                       INCLUDE_DIRS "")
