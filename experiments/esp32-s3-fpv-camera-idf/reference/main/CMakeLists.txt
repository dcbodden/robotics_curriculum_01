set(entry "reference.c")
if(REFERENCE_STAGE STREQUAL "5")
    set(entry "clock_diagnostic.c")
endif()
idf_component_register(SRCS "${entry}" "../../main/credentials.c"
    INCLUDE_DIRS "." "../../main" PRIV_REQUIRES esp_timer esp_event esp_netif nvs_flash esp_wifi esp_http_server esp_hw_support esp_psram esp_app_format)
# Recheck even when the optional local file disappears between builds.
idf_build_get_property(python PYTHON)
set(settings "${CMAKE_CURRENT_BINARY_DIR}/wifi_settings.h")
add_custom_target(prepare_wifi_settings
    COMMAND "${python}" "${PROJECT_DIR}/../scripts/credentials.py"
            "${PROJECT_DIR}/../wifi.local.json" "${settings}"
    BYPRODUCTS "${settings}"
    VERBATIM)
add_dependencies(${COMPONENT_LIB} prepare_wifi_settings)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
add_custom_target(extract_examples
    COMMAND "${python}" "${PROJECT_DIR}/extract.py" "${CMAKE_CURRENT_BINARY_DIR}"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/examples.inc"
    VERBATIM)
add_dependencies(${COMPONENT_LIB} extract_examples)
target_compile_definitions(${COMPONENT_LIB} PRIVATE REFERENCE_STAGE=${REFERENCE_STAGE})
if(REFERENCE_STAGE STREQUAL "4")
    target_add_binary_data(${COMPONENT_LIB} "fixed.jpg" BINARY)
endif()
