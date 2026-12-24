idf_component_register(SRCS "main.c" "credentials.c" "bringup.c" "network.c" "network_idf.c" "diagnostic.c" "diagnostic_idf.c"
    "viewer_idf.c" "stream.c" EMBED_TXTFILES "viewer.html"
    INCLUDE_DIRS "." PRIV_REQUIRES lwip esp_timer esp_event esp_netif nvs_flash spi_flash esp_psram esp_wifi esp_http_server esp_app_format)

# Recheck even when the optional local file disappears between builds.
idf_build_get_property(python PYTHON)
set(settings "${CMAKE_CURRENT_BINARY_DIR}/wifi_settings.h")
add_custom_target(prepare_wifi_settings
    COMMAND "${python}" "${PROJECT_DIR}/scripts/credentials.py"
            "${PROJECT_DIR}/wifi.local.json" "${settings}"
    BYPRODUCTS "${settings}"
    VERBATIM)
add_dependencies(${COMPONENT_LIB} prepare_wifi_settings)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
