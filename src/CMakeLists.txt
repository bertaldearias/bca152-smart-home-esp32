# Compile every source file inside src/
FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

idf_component_register(
    SRCS ${app_sources}
    REQUIRES
        driver
        esp_adc
        esp_event
        esp_http_client
        esp_netif
        esp_rom
        esp_timer
        esp_wifi
        freertos
        log
        lwip
        nvs_flash
)