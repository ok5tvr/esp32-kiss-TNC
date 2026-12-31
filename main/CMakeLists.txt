idf_component_register(SRCS "main.c" "net.c" EMBED_TXTFILES "index.html" INCLUDE_DIRS "." PRIV_REQUIRES esp_driver_gpio usb usb_host_cdc_acm esp_wifi esp_http_server nvs_flash esp_netif esp_event esp_timer json lwip)
if(OK5TVR_OTG_BOARD)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OK5TVR_OTG_BOARD=1)
endif()
