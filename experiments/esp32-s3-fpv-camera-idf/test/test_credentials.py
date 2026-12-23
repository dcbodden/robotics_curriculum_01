"""Exercise the real generator and firmware gate using temporary inputs only."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SSID = "Synthetic-Network"
KEY = "Synthetic-Only-Key"


class Credentials(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.source = self.folder / "wifi.local.json"
        self.header = self.folder / "wifi_settings.h"

    def run_checked(self, *args):
        result = subprocess.run(args, capture_output=True, check=True)
        for token in (SSID, KEY):
            self.assertNotIn(token.encode(), result.stdout + result.stderr)
        return result.stdout

    def generate(self, valid=False):
        log = self.run_checked(sys.executable, ROOT / "scripts/credentials.py",
                               self.source, self.header)
        self.assertEqual(b"SoftAP disabled" in log, not valid)
        self.assertEqual(self.header.stat().st_mode & 0o777, 0o600)
        if not valid:
            self.assertEqual(self.header.read_text(),
                             "static const wifi_credentials_t credentials = {0};\n")

    def check_gate(self, ssid="", key=""):
        # A successful callback must receive both exact, terminated strings.
        harness = self.folder / "gate.c"
        harness.write_text(f"""
#include <assert.h>
#include <string.h>
#include "credentials.h"
static int calls;
static void fake_start(const wifi_credentials_t *wifi) {{
    calls++;
    assert(strcmp(wifi->ssid, {json.dumps(ssid)}) == 0);
    assert(strcmp(wifi->passphrase, {json.dumps(key)}) == 0);
}}
int main(void) {{
    with_wifi_credentials(fake_start);
    assert(calls == {int(bool(key))});
}}
""")
        exe = self.folder / "gate"
        self.run_checked("cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                         "-I", ROOT / "main", "-I", self.folder,
                         ROOT / "main/credentials.c", harness, "-o", exe)
        self.assertEqual(self.run_checked(exe), b"" if key else
                         b"stage=credentials status=invalid radio=off\n")

    def test_missing_and_example(self):
        self.generate()
        self.check_gate()
        self.source.write_bytes((ROOT / "wifi.example.json").read_bytes())
        self.generate()
        self.check_gate()

    def test_reject_malformed_and_unexpected_fields(self):
        for raw in (b"\xff", b"[]", b"null", b'{"ssid":"Synthetic-Only-Key",',
                    b'{"ssid":"a","ssid":"b","passphrase":"Synthetic-Only-Key"}',
                    b'{"ssid":"a","passphrase":"Synthetic-Only-Key","other":1}'):
            self.source.write_bytes(raw)
            self.generate()
        self.check_gate()

    def test_bad_fields(self):
        for field, values in (("ssid", [None, 1, "", "  ", "x"*33, "a\n", "é"]),
                              ("passphrase", [False, [], "1234567", " "*8,
                                              "x"*64, KEY+"\0", KEY+"é"])):
            for value in values:
                data = dict(ssid=SSID, passphrase=KEY)
                data[field] = value
                self.source.write_text(json.dumps(data))
                self.generate()

    def test_valid_boundaries_and_removal(self):
        for ssid, key in (("a", "12345678"), ("a"*32, "b"*63),
                          (SSID, KEY + '"\\%')):
            self.source.write_text(json.dumps(dict(ssid=ssid, passphrase=key)))
            self.generate(valid=True)
            self.check_gate(ssid, key)
            self.source.unlink()
            self.generate()
            self.check_gate()


if __name__ == "__main__":
    unittest.main()
