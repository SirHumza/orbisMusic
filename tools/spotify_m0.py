#!/usr/bin/env python3
"""Offline, credential-free triage for the orbisMusic Spotify M0 gate."""

import argparse
import json
import re
import sys
from typing import Any, Optional

SCHEMA = "orbisMusic-spotify-m0/1"
MAX_INPUT_BYTES = 1_048_576
MAX_DEVICES = 64
SENSITIVE_KEYS = {
    "accesstoken", "refreshtoken", "token", "tokentype", "authorization",
    "authorizationcode", "codeverifier", "idtoken", "clientsecret",
    "password", "email", "emailaddress",
}
FAILURES = (
    "none", "app_launch", "account_link_required", "playback_fails",
    "playback_stops_in_game", "quick_menu_control_missing",
    "connect_control_fails", "other",
)
OBSERVATION_FIELDS = {
    "launch": ("not_tested", "works", "blocked"),
    "auth": ("not_tested", "accepted", "link_required", "declined"),
    "playback": ("not_tested", "works", "failed"),
    "in_game": ("not_tested", "mixes", "stops"),
    "quick_menu": ("not_tested", "controls", "partial", "missing"),
    "connect": ("not_tested", "controls", "discovered_only", "not_discovered"),
}
FAILURE_OBSERVATION = {
    "app_launch": ("launch", ("blocked",)),
    "account_link_required": ("auth", ("link_required",)),
    "playback_fails": ("playback", ("failed",)),
    "playback_stops_in_game": ("in_game", ("stops",)),
    "quick_menu_control_missing": ("quick_menu", ("missing", "partial")),
    "connect_control_fails": ("connect", ("discovered_only", "not_discovered")),
}


class DiagnosticError(Exception):
    def __init__(self, code: str):
        super().__init__(code)
        self.code = code


def _has_sensitive_key(value: Any) -> bool:
    if isinstance(value, dict):
        for key, child in value.items():
            normalized = re.sub(r"[^a-z0-9]", "", key.lower())
            if normalized in SENSITIVE_KEYS or _has_sensitive_key(child):
                return True
    elif isinstance(value, list):
        return any(_has_sensitive_key(item) for item in value)
    return False


def _looks_like_ps4(device: dict[str, Any]) -> bool:
    label = f"{device.get('name', '')} {device.get('type', '')}".lower()
    return bool(re.search(r"\bplaystation\s*4\b|\bps[- ]?4\b", label))


def parse_devices(data: bytes, ps4_index: Optional[int]) -> dict[str, Any]:
    if len(data) > MAX_INPUT_BYTES:
        raise DiagnosticError("input_too_large")
    try:
        payload = json.loads(data.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        raise DiagnosticError("invalid_json") from None
    if _has_sensitive_key(payload):
        raise DiagnosticError("sensitive_fields_rejected")
    if not isinstance(payload, dict) or not isinstance(payload.get("devices"), list):
        raise DiagnosticError("invalid_devices_response")
    devices = payload["devices"]
    if len(devices) > MAX_DEVICES:
        raise DiagnosticError("too_many_devices")
    for device in devices:
        if not isinstance(device, dict):
            raise DiagnosticError("invalid_device_record")
        if not isinstance(device.get("name", ""), str) or not isinstance(device.get("type", ""), str):
            raise DiagnosticError("invalid_device_record")

    candidates = [i for i, device in enumerate(devices) if _looks_like_ps4(device)]
    if ps4_index is not None:
        if ps4_index < 0 or ps4_index >= len(devices):
            raise DiagnosticError("ps4_index_out_of_range")
        if len(candidates) == 1 and candidates[0] != ps4_index:
            raise DiagnosticError("ps4_index_conflicts_with_name_match")
        selected = ps4_index
        identity = "operator_selected_unverified"
    elif len(candidates) == 1:
        selected = candidates[0]
        identity = "unique_name_match"
    elif len(candidates) > 1:
        selected = None
        identity = "ambiguous_name_matches"
    else:
        selected = None
        identity = "no_name_match"

    access = "not_identified"
    if selected is not None:
        restricted = devices[selected].get("is_restricted")
        access = "restricted" if restricted is True else "controllable" if restricted is False else "unknown"
    return {
        "device_count": len(devices),
        "identity_assessment": identity,
        "ps4_access_assessment": access,
    }


def _version(value: Optional[str], field: str) -> Optional[str]:
    if value is None:
        return None
    if len(value) > 32 or not re.fullmatch(r"\d+(?:\.\d+){0,3}", value):
        raise DiagnosticError(f"invalid_{field}")
    return value


def build_report(args: argparse.Namespace, device: Optional[dict[str, Any]]) -> dict[str, Any]:
    failure = args.failure_code
    reproduced = args.failure_reproduced
    if (failure == "none") == reproduced:
        raise DiagnosticError("failure_code_and_reproduction_must_agree")
    expected = FAILURE_OBSERVATION.get(failure)
    if expected and getattr(args, expected[0]) not in expected[1]:
        raise DiagnosticError("failure_does_not_match_observation")

    reasons = []
    if not reproduced:
        reasons.append("native_failure_not_reproduced")
    if failure == "account_link_required":
        reasons.append("account_linking_bypass_out_of_scope")
    if not args.pkce_authorized:
        reasons.append("documented_pkce_not_confirmed")
    if not args.owner_consent:
        reasons.append("owner_consent_not_confirmed")
    if args.api_fix_result != "fixes_failure":
        reasons.append("supported_api_fix_not_observed")
    if device is None:
        reasons.append("device_response_not_supplied")
        access = "unknown"
        identity = "not_assessed"
        count = None
    else:
        access = device["ps4_access_assessment"]
        identity = device["identity_assessment"]
        count = device["device_count"]
        if identity in ("no_name_match", "ambiguous_name_matches"):
            reasons.append("ps4_identity_not_resolved")
        if identity == "operator_selected_unverified":
            reasons.append("ps4_identity_requires_human_review")
        if access != "controllable":
            reasons.append("ps4_not_confirmed_controllable")
    if args.quota_mode == "unknown":
        reasons.append("quota_mode_unknown")
    if args.quota_mode == "development" and args.developer_premium != "yes":
        reasons.append("development_owner_premium_not_confirmed")
    if args.listener_premium != "yes":
        reasons.append("listener_premium_not_confirmed")

    candidate = not reasons
    if candidate:
        reasons.append("operator_assertions_require_independent_review")
    observations = {name: getattr(args, name) for name in OBSERVATION_FIELDS}
    return {
        "schema": SCHEMA,
        "diagnostic": "valid",
        "evidence_kind": "operator_assertions_not_independently_verified",
        "firmware": _version(args.firmware, "firmware"),
        "spotify_version": _version(args.spotify_version, "spotify_version"),
        "native_observations": observations,
        "failure_code": failure,
        "failure_reproduced": reproduced,
        "pkce_authorized": args.pkce_authorized,
        "owner_consent": args.owner_consent,
        "api_fix_result": args.api_fix_result,
        "quota_mode": args.quota_mode,
        "developer_premium": args.developer_premium,
        "listener_premium": args.listener_premium,
        "device_count": count,
        "ps4_identity_assessment": identity,
        "ps4_access_assessment": access,
        "product_gate": "candidate_requires_human_review" if candidate else "not_passed",
        "reason_codes": reasons,
        "personal_fields_emitted": False,
    }


def parser() -> argparse.ArgumentParser:
    result = argparse.ArgumentParser(
        description="Sanitize and assess an M0 record; never authenticates or contacts Spotify."
    )
    result.add_argument("--devices-json", metavar="FILE", help="sanitized Get Available Devices JSON; use - for stdin")
    result.add_argument("--ps4-index", type=int, help="operator-selected row for a custom device name")
    result.add_argument("--firmware", help="console firmware, numeric version only")
    result.add_argument("--spotify-version", help="native app version, numeric version only")
    result.add_argument("--launch", choices=OBSERVATION_FIELDS["launch"], default="not_tested")
    result.add_argument("--auth", choices=OBSERVATION_FIELDS["auth"], default="not_tested")
    result.add_argument("--playback", choices=OBSERVATION_FIELDS["playback"], default="not_tested")
    result.add_argument("--in-game", choices=OBSERVATION_FIELDS["in_game"], default="not_tested")
    result.add_argument("--quick-menu", choices=OBSERVATION_FIELDS["quick_menu"], default="not_tested")
    result.add_argument("--connect", choices=OBSERVATION_FIELDS["connect"], default="not_tested")
    result.add_argument("--failure-code", choices=FAILURES, default="none")
    result.add_argument("--failure-reproduced", action="store_true")
    result.add_argument("--pkce-authorized", action="store_true")
    result.add_argument("--owner-consent", action="store_true")
    result.add_argument("--api-fix-result", choices=("not_tested", "fixes_failure", "no_effect", "unavailable"), default="not_tested")
    result.add_argument("--quota-mode", choices=("unknown", "development", "extended"), default="unknown")
    result.add_argument("--developer-premium", choices=("unknown", "yes", "no"), default="unknown")
    result.add_argument("--listener-premium", choices=("unknown", "yes", "no"), default="unknown")
    return result


def _read_devices(source: str, ps4_index: Optional[int]) -> dict[str, Any]:
    try:
        if source == "-":
            data = sys.stdin.buffer.read(MAX_INPUT_BYTES + 1)
        else:
            with open(source, "rb") as stream:
                data = stream.read(MAX_INPUT_BYTES + 1)
    except OSError:
        raise DiagnosticError("device_input_unreadable") from None
    return parse_devices(data, ps4_index)


def main(argv: Optional[list[str]] = None) -> int:
    args = parser().parse_args(argv)
    try:
        _version(args.firmware, "firmware")
        _version(args.spotify_version, "spotify_version")
        if args.ps4_index is not None and args.devices_json is None:
            raise DiagnosticError("ps4_index_requires_devices_json")
        device = _read_devices(args.devices_json, args.ps4_index) if args.devices_json is not None else None
        report = build_report(args, device)
    except DiagnosticError as error:
        report = {
            "schema": SCHEMA,
            "diagnostic": "invalid_input",
            "reason_codes": [error.code],
            "personal_fields_emitted": False,
        }
        print(json.dumps(report, sort_keys=True))
        return 2
    print(json.dumps(report, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
