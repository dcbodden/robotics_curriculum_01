"""Extract the pinned Espressif examples. Refuse to patch unfamiliar sources."""
import hashlib
import os
from pathlib import Path
import sys

root = Path(__file__).resolve().parent
examples = Path(os.environ["IDF_PATH"]) / "examples"


def pinned(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise SystemExit(f"Unexpected example revision in {path}")
    return data.decode()


ap = pinned(examples / "wifi/getting_started/softAP/main/softap_example_main.c",
            "950fa73691e22917ff27b1ed743a32ca837bc064a8b36afa566572364dda1f3e")
http = pinned(examples / "protocols/http_server/simple/main/main.c",
              "2ae6f34517504f23d9cf41f028963089dd1060dea6eb491f303dc20d8a8ec29c")
camera = pinned(root / "managed_components/espressif__esp32-camera/README.md",
                "b5a93218f2aec2f5bfa387532c29568f883dda10b8e9bb7fb0d72a6fe352ca64")

# Retain the upstream event handling, network setup and AP start sequence.
ap = ap[:ap.index("/* The examples")] + ap[ap.index("static const char *TAG"):ap.index('    ESP_LOGI(TAG, "wifi_init_softap')]
ap = ap.replace("wifi_init_softap(void)", "wifi_init_softap(const wifi_credentials_t *settings)")
ap = ap.replace("ESP_ERROR_CHECK(esp_wifi_init(&cfg));", """ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));""")
ap = ap[:ap.index("            .ssid =")] + """            .ssid_len = strlen(settings->ssid),
            .channel = 11,
            .max_connection = 1,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    memcpy(wifi_config.ap.ssid, settings->ssid, wifi_config.ap.ssid_len);
    memcpy(wifi_config.ap.password, settings->passphrase, strlen(settings->passphrase));
""" + ap[ap.index("    ESP_ERROR_CHECK(esp_wifi_set_mode"):] + "}\n"

# Keep GET and default server setup. Omit query decoding and unrelated routes.
hello = http[http.index("static esp_err_t hello_get_handler"):http.index("    /* Read URL query")]
hello += http[http.index("    /* Set some custom headers"):http.index("/* An HTTP POST handler")]
server = http[http.index("static httpd_handle_t start_webserver"):http.index("        httpd_register_uri_handler(server, &echo);")]
server += http[http.index("        return server;", http.index("static httpd_handle_t start_webserver")):http.index("#if !CONFIG_IDF_TARGET_LINUX\nstatic esp_err_t stop_webserver")]
fence = chr(96) * 3
stream = camera.split("### JPEG HTTP Stream", 1)[1].split(fence + "c\n", 1)[1].split("\n" + fence, 1)[0]
out = Path(sys.argv[1]) / "examples.inc"
content = (ap + "\n#if REFERENCE_STAGE >= 2\n" + hello + server +
           "\n#endif\n#if REFERENCE_STAGE == 3 || REFERENCE_STAGE == 4\n" + stream + "\n#endif\n")
if not out.exists() or out.read_text() != content:
    out.write_text(content)
