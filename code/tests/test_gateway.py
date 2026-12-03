#!/usr/bin/env python3
"""Build iogwd on this PC, run it with the simulated board and test it and the API."""

import json
import os
import signal
import socket
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

CODE = Path(__file__).resolve().parent.parent
TMP = Path(tempfile.mkdtemp(prefix="iogw-test-"))
SOCKET = str(TMP / "iogw.sock")
CONTROL = TMP / "control"
BINARY = TMP / "iogwd"
PERIOD = 0.05

os.environ["IOGW_SOCKET"] = SOCKET
sys.path.insert(0, str(CODE / "gateway-api"))
import iogw_api  # noqa: E402


def talk(payload):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(3)
        s.connect(SOCKET)
        s.sendall(payload)
        reply = b""
        while chunk := s.recv(4096):
            reply += chunk
    return json.loads(reply)


def get():
    return talk(b"GET\n")


def control(words=""):
    CONTROL.write_text(words)
    time.sleep(PERIOD * 4)


class Gateway(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        daemon = CODE / "gateway-daemon"
        sources = sorted(str(p) for p in (daemon / "src").rglob("*.c"))
        subprocess.run(["gcc", "-std=gnu23", "-Wall", "-Wextra", "-Werror", "-O2",
                        "-I", str(daemon / "include"),
                        *sources, "-o", str(BINARY), "-lgpiod"], check=True)
        CONTROL.write_text("")
        cls.daemon = subprocess.Popen(
            [str(BINARY), "--fake", "--socket", SOCKET, "--period-ms", str(int(PERIOD * 1000))],
            env={**os.environ, "IOGW_FAKE_CTL": str(CONTROL)})
        for _ in range(100):
            if os.path.exists(SOCKET):
                break
            time.sleep(0.02)

    @classmethod
    def tearDownClass(cls):
        if cls.daemon.poll() is None:
            cls.daemon.kill()
            cls.daemon.wait()

    def setUp(self):
        control("")

    def test_01_snapshot(self):
        first = get()
        self.assertEqual(len(first["adc"]["channels"]), 8)
        self.assertAlmostEqual(first["sht31"]["temperature_c"]["last"], 21.5)
        self.assertEqual(first["adc"]["channels"][3]["last"], 310)
        self.assertFalse(first["leds"]["fault"])
        time.sleep(PERIOD * 3)
        self.assertGreater(get()["seq"], first["seq"])

    def test_02_median_ignores_outliers(self):
        time.sleep(PERIOD * 8)
        for _ in range(10):
            self.assertEqual(get()["distance"]["cm"]["filtered"], 20.0)
            time.sleep(PERIOD)

    def test_03_output_led(self):
        self.assertTrue(talk(b"LED 1\n")["leds"]["output"])
        self.assertTrue(get()["leds"]["output"])
        self.assertFalse(talk(b"LED 0\r\n")["leds"]["output"])

    def test_04_bad_requests(self):
        for payload in (b"HELLO\n", b"LED 2\n", b"x" * 64):
            self.assertEqual(talk(payload), {"error": "unknown command"})

    def test_05_silent_client_does_not_block(self):
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as idle:
            idle.connect(SOCKET)
            started = time.monotonic()
            self.assertIn("seq", get())
            self.assertLess(time.monotonic() - started, 2.0)
            idle.settimeout(3)
            self.assertEqual(idle.recv(10), b"")  # the daemon hung up

    def test_06_failure_and_recovery(self):
        before = get()["sht31"]["errors"]
        control("fail:sht31")
        broken = get()
        self.assertFalse(broken["sht31"]["ok"])
        self.assertIsNone(broken["sht31"]["temperature_c"]["last"])
        self.assertIsNone(broken["sht31"]["temperature_c"]["filtered"])
        self.assertGreater(broken["sht31"]["errors"], before)
        self.assertTrue(broken["leds"]["fault"])
        self.assertTrue(broken["adc"]["ok"])
        control("")
        fixed = get()
        self.assertTrue(fixed["sht31"]["ok"])
        self.assertFalse(fixed["leds"]["fault"])
        control("fail:adc fail:distance")
        broken = get()
        self.assertFalse(broken["adc"]["ok"])
        self.assertIsNone(broken["adc"]["channels"][0]["filtered"])
        self.assertFalse(broken["distance"]["ok"])

    def test_07_out_of_range_is_not_a_fault(self):
        control("range:far")
        reply = get()
        self.assertTrue(reply["distance"]["ok"])
        self.assertFalse(reply["distance"]["in_range"])
        self.assertIsNone(reply["distance"]["cm"]["filtered"])
        self.assertFalse(reply["leds"]["fault"])

    def test_08_button_presses_are_counted(self):
        before = get()["buttons"]["sw1"]["presses"]
        control("press:1")
        self.assertTrue(get()["buttons"]["sw1"]["pressed"])
        control("")
        after = get()["buttons"]
        self.assertFalse(after["sw1"]["pressed"])
        self.assertEqual(after["sw1"]["presses"], before + 1)
        self.assertEqual(after["sw2"]["presses"], 0)

    def test_09_api(self):
        api = iogw_api.app.test_client()
        self.assertEqual(api.get("/api/v1/data").status_code, 200)
        on = api.put("/api/v1/outputs/yellow", json={"on": True})
        self.assertTrue(on.get_json()["leds"]["output"])
        for bad in ({"on": 1}, {}, [True]):
            self.assertEqual(api.put("/api/v1/outputs/yellow", json=bad).status_code, 400)
        self.assertEqual(api.put("/api/v1/outputs/yellow", data="x").status_code, 400)

    def test_10_stop_and_503(self):
        self.daemon.send_signal(signal.SIGTERM)
        self.assertEqual(self.daemon.wait(timeout=3), 0)
        self.assertFalse(os.path.exists(SOCKET))
        reply = iogw_api.app.test_client().get("/api/v1/data")
        self.assertEqual(reply.status_code, 503)


if __name__ == "__main__":
    unittest.main(verbosity=2)
