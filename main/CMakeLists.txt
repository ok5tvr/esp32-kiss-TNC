idf_component_register(SRCS "main.c" "net.c" INCLUDE_DIRS "." PRIV_REQUIRES mbedtls esp_driver_rmt esp_psram esp_driver_uart esp_adc esp_driver_tsens esp_driver_gpio usb usb_host_cdc_acm esp_wifi esp_http_server nvs_flash esp_netif esp_event esp_timer json lwip app_update esp_app_format esp_partition)
if(OK5TVR_OTG_BOARD)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OK5TVR_OTG_BOARD=1)
endif()

# Generate the page at configure time. PlatformIO does not run IDF's
# EMBED_TXTFILES custom build command when SCons takes over compilation.
set(page "${CMAKE_CURRENT_LIST_DIR}/index.html")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${page}")
file(READ "${page}" html_hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," html_bytes "${html_hex}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/igate_page.h" "static const unsigned char html[] = {${html_bytes}0};\n")
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
