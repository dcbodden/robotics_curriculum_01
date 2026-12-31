#include "viewer_idf.h"
#include "stream.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static unsigned boot;
extern const char viewer_html[] asm("_binary_viewer_html_start");

int64_t stream_now(void)
{
    return esp_timer_get_time();
}

int stream_write(int fd, const void *data, size_t size)
{
    int n = send(fd, data, size, MSG_DONTWAIT);
    if (n > 0) return n;
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
        vTaskDelay(1);
        return 0;
    }
    return -1;
}

static esp_err_t page(httpd_req_t *req)
{
    char id[9];
    snprintf(id, sizeof(id), "%08x", boot);
    static const char placeholder[] = "{{boot}}";
    const char *slot = strstr(viewer_html, placeholder);
    if (!slot || httpd_resp_set_type(req, "text/html; charset=utf-8") != ESP_OK ||
        httpd_resp_set_hdr(req, "Cache-Control", "no-store") != ESP_OK ||
        httpd_resp_send_chunk(req, viewer_html, slot - viewer_html) != ESP_OK ||
        httpd_resp_send_chunk(req, id, 8) != ESP_OK ||
        httpd_resp_sendstr_chunk(req, slot + sizeof(placeholder) - 1) != ESP_OK) return ESP_FAIL;
    return httpd_resp_send_chunk(req, NULL, 0);
}

static void report(const stream_t *s, int64_t start, const char *state)
{
    printf("boot=%08x stream=%s elapsed_ms=%" PRId64 " fresh=%u stale=%u sent=%u "
           "jpeg_bytes=%" PRIu64 " max_write_us=%u errors=%u\n",
           boot, state, (stream_now() - start) / 1000, s->fresh, s->stale, s->sent,
           s->bytes, s->max_write_us, s->errors);
}

static void sender(void *arg)
{
    httpd_req_t *req = arg;
    int64_t start = stream_now();
    int64_t next = start + 1000000;
    stream_t s = {.fd = httpd_req_to_sockfd(req), .last_us = start};
    const char *reason = "stopped";
    printf("boot=%08x stream=started ms=%" PRId64 "\n", boot, start / 1000);
    if (!viewer_camera_ready(boot)) {
        ++s.errors;
        reason = "init_failed";
        httpd_resp_send_500(req);
    } else if (!stream_header(&s)) {
        if (stream_running()) {
            ++s.errors;
            reason = "header_failed";
        }
    } else {
        while (stream_running()) {
            frame_result_t result = stream_frame(&s);
            if (result != FRAME_SENT) {
                if (result == CAPTURE_ERROR) reason = "capture_failed";
                if (result == INVALID_FRAME) reason = "invalid_frame";
                if (result == SEND_ERROR) reason = "send_failed";
                break;
            }
            if (s.sent == 1) report(&s, start, "first");
            int64_t now = stream_now();
            if (now >= next) {
                report(&s, start, "running");
                next = now + 1000000;
            }
        }
    }
    report(&s, start, reason);
    // The server owns the descriptor. End the close-delimited response before
    // returning the session to the HTTP task, which performs the actual close.
    shutdown(s.fd, SHUT_RDWR);
    httpd_req_async_handler_complete(req);
    stream_release();
    printf("boot=%08x stream=closed\n", boot);
    vTaskDelete(NULL);
}

// Only the tab that started a stream should stop it. Reserve 1 for direct GETs.
static unsigned view_token(httpd_req_t *req)
{
    char query[64], value[12];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK ||
        httpd_query_key_value(query, "view", value, sizeof(value)) != ESP_OK) return 1;
    char *end;
    unsigned long token = strtoul(value, &end, 10);
    return *end || token <= 1 || token >= UINT32_MAX ? 1 : (unsigned)token;
}

static esp_err_t stop(httpd_req_t *req)
{
    unsigned token = view_token(req);
    if (token == 1 || !stream_stop(token)) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "No matching stream");
    }
    return httpd_resp_sendstr(req, "Stopping");
}

static esp_err_t video(httpd_req_t *req)
{
    if (!stream_claim(view_token(req))) {
        printf("boot=%08x stream=busy status=409\n", boot);
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_set_type(req, "text/plain");
        return httpd_resp_sendstr(req, "Stream already in use");
    }
    httpd_req_t *async = NULL;
    if (httpd_req_async_handler_begin(req, &async) == ESP_OK) {
        if (xTaskCreate(sender, "mjpeg", 8192, async, 5, NULL) == pdPASS) return ESP_OK;
        httpd_req_async_handler_complete(async);
    }
    stream_release();
    return httpd_resp_send_500(req);
}

static void disconnected(void *ctx, esp_event_base_t base, int32_t id, void *event)
{
    stream_disconnect();
    printf("boot=%08x station=disconnected\n", boot);
}

esp_err_t viewer_routes(httpd_handle_t server, unsigned id)
{
    boot = id;
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = page},
        {.uri = "/stop", .method = HTTP_POST, .handler = stop},
        {.uri = "/stream", .method = HTTP_GET, .handler = video},
    };
    esp_err_t rc = esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_AP_STADISCONNECTED,
                                              disconnected, NULL);
    if (rc != ESP_OK) return rc;
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        rc = httpd_register_uri_handler(server, &routes[i]);
        if (rc != ESP_OK) return rc;
    }
    printf("boot=%08x viewer=http://192.168.4.1/ sensor=OV2640 channel=11 jpeg=320x240 quality=12\n", boot);
    return ESP_OK;
}
