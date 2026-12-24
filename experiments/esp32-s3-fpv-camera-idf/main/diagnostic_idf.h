#pragma once
#include "esp_http_server.h"
esp_err_t diagnostic_routes(httpd_handle_t server, unsigned boot);
