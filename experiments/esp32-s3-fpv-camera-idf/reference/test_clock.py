"""Exercise the stage 5 entry point with a pipe, synthetic settings and stubbed IDF."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


class ClockSelection(unittest.TestCase):
    def test_radio_gate(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            for header in ("esp_app_desc.h", "esp_check.h", "esp_http_server.h", "esp_random.h"):
                (folder / header).touch()
            # Keep real console selection, credential generation and dispatch.
            (folder / "examples.inc").write_text("""
#include <assert.h>
#include <stdlib.h>
#define ESP_ERROR_CHECK(x) assert((x) == 0)
#define ESP_OK 0
#define ESP_FAIL -1
#define pdMS_TO_TICKS(ms) (ms)
typedef struct { const char *project_name, *version, *idf_ver; } esp_app_desc_t;
static const esp_app_desc_t *esp_app_get_description(void) {
    static const esp_app_desc_t app = {"rover_reference", "1.0.0", "5.4.2"};
    return &app;
}
static unsigned esp_random(void) { return 42; }
static int nvs_flash_init(void) { return 0; }
static void wifi_init_softap(const wifi_credentials_t *settings) {
    assert(settings->ssid[0]);
    puts("AP started");
}
static int start_webserver(void) { puts("HTTP started"); return 1; }
static void vTaskDelay(int ms) {
    assert(ms > 0);
    static int polls;
    if (++polls == 20) exit(0);
}
void app_main(void);
int main(void) { app_main(); }
""")
            source = folder / "wifi.local.json"
            exe = folder / "clock"
            for key in ("synthetic-key", "short", None):
                if key is None:
                    source.unlink()
                else:
                    source.write_text(json.dumps({"ssid": "PrivateTest", "passphrase": key}))
                subprocess.run([sys.executable, ROOT.parent / "scripts/credentials.py",
                                source, folder / "wifi_settings.h"], check=True, capture_output=True)
                subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-I", folder,
                                "-I", ROOT.parent / "main", ROOT.parent / "main/credentials.c",
                                ROOT / "main/clock_diagnostic.c", "-o", exe], check=True)
                for keys in (b"", b"vwdK\r\n", b"\nkky"):
                    with self.subTest(valid=key == "synthetic-key", keys=keys):
                        output = subprocess.check_output([exe], input=keys, timeout=2)
                        self.assertIn(b"select=k", output)
                        self.assertNotIn(b"PrivateTest", output)
                        self.assertNotIn(b"synthetic-key", output)
                        started = key == "synthetic-key" and b"k" in keys
                        self.assertEqual(output.count(b"AP started"), int(started))
                        self.assertEqual(output.count(b"HTTP started"), int(started))
                        self.assertEqual(b"camera=off" in output, started)
                        self.assertEqual(b"invalid radio=off" in output, b"k" in keys and not started)


if __name__ == "__main__":
    unittest.main()
