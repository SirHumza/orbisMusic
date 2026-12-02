import json
import subprocess
import sys
import unittest
from argparse import Namespace
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.spotify_m0 import DiagnosticError, build_report, parse_devices  # noqa: E402


class SpotifyM0Tests(unittest.TestCase):
    def report_args(self, **overrides):
        values = {
            "failure_code": "playback_stops_in_game",
            "failure_reproduced": True,
            "in_game": "stops",
            "launch": "works",
            "auth": "accepted",
            "playback": "works",
            "quick_menu": "controls",
            "connect": "controls",
            "pkce_authorized": True,
            "owner_consent": True,
            "api_fix_result": "fixes_failure",
            "quota_mode": "development",
            "developer_premium": "yes",
            "listener_premium": "yes",
            "firmware": "9.00",
            "spotify_version": "1.2.3",
        }
        values.update(overrides)
        return Namespace(**values)

    def test_device_report_omits_names_and_ids(self):
        raw = json.dumps({"devices": [{
            "id": "private-device-id", "name": "PS4 Humza living room",
            "type": "PlayStation 4", "is_restricted": False,
        }]}).encode()
        device = parse_devices(raw, None)
        report = build_report(self.report_args(), device)
        serialized = json.dumps(report)
        self.assertEqual(report["product_gate"], "candidate_requires_human_review")
        self.assertEqual(report["ps4_access_assessment"], "controllable")
        self.assertNotIn("private-device-id", serialized)
        self.assertNotIn("Humza", serialized)
        self.assertEqual(report["evidence_kind"], "operator_assertions_not_independently_verified")

    def test_restricted_device_cannot_be_candidate(self):
        device = parse_devices(json.dumps({"devices": [{
            "name": "PS4", "type": "computer", "is_restricted": True,
        }]}).encode(), None)
        report = build_report(self.report_args(), device)
        self.assertEqual(report["product_gate"], "not_passed")
        self.assertIn("ps4_not_confirmed_controllable", report["reason_codes"])

    def test_custom_name_requires_operator_selection_and_human_review(self):
        device = parse_devices(json.dumps({"devices": [{
            "name": "Console in den", "type": "speaker", "is_restricted": False,
        }]}).encode(), 0)
        report = build_report(self.report_args(), device)
        self.assertEqual(report["ps4_identity_assessment"], "operator_selected_unverified")
        self.assertIn("ps4_identity_requires_human_review", report["reason_codes"])
        self.assertEqual(report["product_gate"], "not_passed")

    def test_no_name_match_is_unknown_not_proof_of_absence(self):
        device = parse_devices(json.dumps({"devices": [{
            "name": "Console", "type": "speaker", "is_restricted": False,
        }]}).encode(), None)
        self.assertEqual(device["identity_assessment"], "no_name_match")

    def test_ambiguous_matches_do_not_select_a_device(self):
        device = parse_devices(json.dumps({"devices": [
            {"name": "PS4 one", "type": "computer", "is_restricted": False},
            {"name": "PlayStation 4 two", "type": "computer", "is_restricted": False},
        ]}).encode(), None)
        self.assertEqual(device["identity_assessment"], "ambiguous_name_matches")
        self.assertEqual(device["ps4_access_assessment"], "not_identified")

    def test_sensitive_payload_is_rejected_without_echoing_value(self):
        raw = b'{"access_token":"must-never-appear","devices":[]}'
        with self.assertRaises(DiagnosticError) as caught:
            parse_devices(raw, None)
        self.assertEqual(caught.exception.code, "sensitive_fields_rejected")
        self.assertNotIn("must-never-appear", str(caught.exception))

    def test_account_linking_failure_is_never_a_candidate_fix(self):
        args = self.report_args(
            failure_code="account_link_required", auth="link_required",
            in_game="not_tested", api_fix_result="fixes_failure",
        )
        device = parse_devices(json.dumps({"devices": [{
            "name": "PS4", "type": "computer", "is_restricted": False,
        }]}).encode(), None)
        report = build_report(args, device)
        self.assertEqual(report["product_gate"], "not_passed")
        self.assertIn("account_linking_bypass_out_of_scope", report["reason_codes"])

    def test_not_discovered_connect_is_a_valid_reproduced_failure(self):
        args = self.report_args(
            failure_code="connect_control_fails", connect="not_discovered",
            in_game="not_tested", api_fix_result="unavailable",
        )
        report = build_report(args, None)
        self.assertTrue(report["failure_reproduced"])
        self.assertEqual(report["product_gate"], "not_passed")
        self.assertIn("supported_api_fix_not_observed", report["reason_codes"])


    def test_camel_case_refresh_token_is_rejected(self):
        raw = b'{"refreshToken":"never-print","devices":[]}'
        with self.assertRaises(DiagnosticError) as caught:
            parse_devices(raw, None)
        self.assertEqual(caught.exception.code, "sensitive_fields_rejected")

    def test_oversized_input_is_rejected(self):
        from tools.spotify_m0 import MAX_INPUT_BYTES
        with self.assertRaises(DiagnosticError) as caught:
            parse_devices(b" " * (MAX_INPUT_BYTES + 1), None)
        self.assertEqual(caught.exception.code, "input_too_large")

    def test_cli_stdin_outputs_only_sanitized_human_review_record(self):
        payload = json.dumps({"devices": [{
            "id": "secret-id", "name": "PS4 private name", "type": "computer",
            "is_restricted": False,
        }]})
        completed = subprocess.run(
            [sys.executable, "tools/spotify_m0.py", "--devices-json", "-"],
            input=payload, text=True, capture_output=True, check=False,
        )
        self.assertEqual(completed.returncode, 0)
        self.assertNotIn("secret-id", completed.stdout)
        self.assertNotIn("private name", completed.stdout)
        self.assertEqual(json.loads(completed.stdout)["product_gate"], "not_passed")

    def test_cli_rejects_mismatched_failure_assertion(self):
        completed = subprocess.run(
            [sys.executable, "tools/spotify_m0.py", "--failure-code", "playback_fails"],
            text=True, capture_output=True, check=False,
        )
        self.assertEqual(completed.returncode, 2)
        self.assertEqual(json.loads(completed.stdout)["reason_codes"], [
            "failure_code_and_reproduction_must_agree",
        ])


if __name__ == "__main__":
    unittest.main()
