"""Offline tests for the optional live API checker; no network calls."""
# Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later
from contextlib import redirect_stdout
import importlib.util
import io
from pathlib import Path
import unittest
from unittest.mock import Mock, patch
from urllib.parse import parse_qs, urlsplit


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("check_apis", ROOT / "tools" / "check-apis.py")
checker = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(checker)


class ApiSmokeCheckTest(unittest.TestCase):
    def setUp(self):
        self.config = {name: "example" for name in checker.CONFIG_NAMES}
        self.config.update(
            OWM_ENDPOINT="weather.example", GM_ENDPOINT="maps.example",
            OWM_APIKEY="weather-secret", GM_APIKEY="maps-secret", GC_APIKEY="calendar-secret",
            GM_HOME="123+Main+St", GM_DEST_1="Office%20One", GM_DEST_2="Office Two",
            GC_CALENDAR="calendar@example.com", DISPLAY_ALERTS=False,
        )

    def test_config_comments_and_strings(self):
        source = "\n".join(
            f'inline const String {name} = "{value}"; // setting'
            for name, value in self.config.items() if name != "DISPLAY_ALERTS"
        )
        source = '/* OWM_APIKEY = "ignored"; */\n' + source + "\n#define DISPLAY_ALERTS 1"
        path = Mock()
        path.read_text.return_value = source
        parsed = checker.read_config(path)
        self.assertEqual(parsed["OWM_APIKEY"], "weather-secret")
        self.assertTrue(parsed["DISPLAY_ALERTS"])

    def test_missing_or_placeholder_config_fails(self):
        for source in ("", 'const String LAT = "your_latitude";'):
            with self.subTest(source=source):
                path = Mock()
                path.read_text.return_value = source
                with self.assertRaises(ValueError):
                    checker.read_config(path)

    def test_requests_match_endpoints_and_preserve_encoded_addresses(self):
        requests = dict(checker.build_requests(self.config))
        self.assertEqual(len(requests), 5)
        self.assertEqual(requests["Quote"], "https://stoic.tekloon.net/stoic-quote")
        weather = parse_qs(urlsplit(requests["Weather"]).query)
        self.assertEqual(weather["exclude"], ["minutely,hourly,alerts"])
        self.assertEqual(weather["units"], ["standard"])
        first = parse_qs(urlsplit(requests["Commute 1"]).query)
        second = parse_qs(urlsplit(requests["Commute 2"]).query)
        self.assertEqual(first["origins"], ["123 Main St"])
        self.assertEqual(first["destinations"], ["Office One"])
        self.assertEqual(second["destinations"], ["Office Two"])
        calendar = urlsplit(requests["Calendar"])
        self.assertIn("calendar%40example.com/events", calendar.path)
        self.assertRegex(parse_qs(calendar.query)["timeMin"][0], r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z$")
        self.assertEqual(checker.Https10Connection._http_vsn_str, "HTTP/1.0")

    def check_response(self, name, status, body):
        connection = Mock()
        response = connection.getresponse.return_value
        response.status = status
        response.reason = "Test response"
        response.getheader.return_value = None
        response.read.return_value = body.encode()
        output = io.StringIO()
        with patch.object(checker, "Https10Connection", return_value=connection), redirect_stdout(output):
            passed = checker.check_request(name, "https://api.example/test", self.config)
        connection.request.assert_called_once_with(
            "GET", "/test", headers={"Host": "api.example", "Accept": "application/json"}
        )
        connection.close.assert_called_once()
        return passed, output.getvalue()

    def test_http_status_and_api_denial(self):
        for status in (200, 204, 302, 401, 403, 404, 500):
            with self.subTest(status=status):
                passed, output = self.check_response("Weather", status, "{}")
                self.assertEqual(passed, 200 <= status < 300)
                self.assertIn(f"HTTP {status}", output)
        passed, output = self.check_response("Commute 1", 200, '{"status":"REQUEST_DENIED"}')
        self.assertFalse(passed)
        self.assertIn("REQUEST_DENIED", output)

    def test_body_printing_and_redaction(self):
        for body in ('{"error":"maps-secret"}', "<html>maps-secret</html>"):
            passed, output = self.check_response("Weather", 401, body)
            self.assertFalse(passed)
            self.assertIn("[REDACTED]", output)
            self.assertNotIn("maps-secret", output)

    def test_connection_error_is_reported_and_closed(self):
        connection = Mock()
        connection.request.side_effect = OSError("timeout maps-secret")
        output = io.StringIO()
        with patch.object(checker, "Https10Connection", return_value=connection), redirect_stdout(output):
            self.assertFalse(checker.check_request("Weather", "https://api.example/test", self.config))
        connection.close.assert_called_once()
        self.assertIn("Request failed: timeout [REDACTED]", output.getvalue())

    def test_main_continues_after_failure_and_returns_nonzero(self):
        with patch("sys.argv", ["check-apis.py"]), patch.object(checker, "read_config", return_value=self.config), \
                patch.object(checker, "check_request", side_effect=[True, False, True, True, True]) as check, \
                redirect_stdout(io.StringIO()) as output:
            self.assertEqual(checker.main(), 1)
        self.assertEqual(check.call_count, 5)
        self.assertIn("Quote: FAIL", output.getvalue())
        self.assertIn("Commute 2: PASS", output.getvalue())


if __name__ == "__main__":
    unittest.main()
