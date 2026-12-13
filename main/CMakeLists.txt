idf_component_register(
    SOURCES 

    INCLUDE_DIRECTORIES
        "include"
    REQUIRES
        esp_wifi
        esp_http_server
        esp_netif
        nvs_flash
        esp_timer
        driver
)
