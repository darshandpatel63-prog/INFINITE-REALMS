#!/usr/bin/env python3
"""Strict JSON data validator for INFINITE REALMS (missions, localization, recipes, crops, solar system)."""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"

REQUIRED_MISSION_FIELDS = {
    "id",
    "version",
    "localization_key",
    "prerequisites",
    "start_condition",
    "end_condition",
    "location",
    "environment",
    "npcs",
    "objectives",
    "rewards",
    "failure_recovery",
    "checkpoints",
    "validation_rules",
}


def load_json(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as f:
        data = json.load(f)
    if not isinstance(data, dict):
        raise ValueError(f"{path}: root must be a JSON object")
    return data


def validate_localization() -> set[str]:
    loc_path = DATA / "localization" / "en.json"
    loc = load_json(loc_path)
    strings = loc.get("strings")
    if not isinstance(strings, dict) or not strings:
        raise ValueError(f"{loc_path}: 'strings' must be a non-empty object")
    for k, v in strings.items():
        if not isinstance(k, str) or not isinstance(v, str) or not v.strip():
            raise ValueError(f"{loc_path}: invalid entry {k!r}={v!r}")
    return set(strings.keys())


def validate_mission_obj(mission: dict, path: str, loc_keys: set[str]) -> str:
    missing = REQUIRED_MISSION_FIELDS - set(mission.keys())
    if missing:
        raise ValueError(f"{path}: missing required mission fields: {sorted(missing)}")
    if not isinstance(mission["id"], str) or not mission["id"]:
        raise ValueError(f"{path}: invalid mission id")
    if not isinstance(mission["version"], int) or mission["version"] < 1:
        raise ValueError(f"{path}: invalid mission version")
    if mission["localization_key"] not in loc_keys:
        raise ValueError(f"{path}: missing localization key {mission['localization_key']!r}")
    objs = mission["objectives"]
    if not isinstance(objs, list) or not objs:
        raise ValueError(f"{path}: objectives must be a non-empty list")
    checkpoints = set(mission["checkpoints"])
    seen_obj: set[str] = set()
    for obj in objs:
        oid = obj.get("id")
        if not oid or oid in seen_obj:
            raise ValueError(f"{path}: duplicate or missing objective id {oid!r}")
        seen_obj.add(oid)
        if obj.get("count", 0) < 1:
            raise ValueError(f"{path}: objective {oid!r} count must be >= 1")
        if obj.get("checkpoint") not in checkpoints:
            raise ValueError(f"{path}: objective {oid!r} references unknown checkpoint {obj.get('checkpoint')!r}")
    return mission["id"]


def validate_missions(loc_keys: set[str]) -> list[str]:
    seen_ids: set[str] = set()
    missions_dir = DATA / "missions"
    files = sorted(missions_dir.glob("*.json"))
    if not files:
        raise ValueError("No mission JSON files found in data/missions/")
    for p in files:
        mid = validate_mission_obj(load_json(p), str(p.relative_to(ROOT)), loc_keys)
        if mid in seen_ids:
            raise ValueError(f"Duplicate mission id: {mid}")
        seen_ids.add(mid)
    # Check prerequisite links
    for p in files:
        m = load_json(p)
        for pre in m["prerequisites"]:
            if pre not in seen_ids:
                raise ValueError(f"{p.name}: unknown prerequisite {pre!r}")
    return sorted(seen_ids)


def validate_recipes_if_present() -> int:
    rec_path = DATA / "recipes.json"
    if not rec_path.exists():
        return 0
    doc = load_json(rec_path)
    items = set(doc.get("items", []))
    recipes = doc.get("recipes", [])
    if not isinstance(recipes, list) or not recipes:
        raise ValueError("data/recipes.json: recipes must be a non-empty list")
    seen: set[str] = set()
    for r in recipes:
        rid = r.get("id")
        if not rid or rid in seen:
            raise ValueError(f"Duplicate/missing recipe id: {rid!r}")
        seen.add(rid)
        if r.get("output") not in items or r.get("output_count", 0) < 1:
            raise ValueError(f"Recipe {rid!r}: invalid output")
        inputs = r.get("inputs", {})
        if not isinstance(inputs, dict) or not inputs:
            raise ValueError(f"Recipe {rid!r}: inputs must be non-empty")
        for ing, qty in inputs.items():
            if ing not in items or not isinstance(qty, int) or qty < 1:
                raise ValueError(f"Recipe {rid!r}: invalid input {ing!r}={qty!r}")
    return len(recipes)


def validate_crops_if_present() -> int:
    path = DATA / "crops.json"
    if not path.exists():
        return 0
    crops = load_json(path).get("crops", [])
    if len(crops) < 3:
        raise ValueError("data/crops.json: expected at least 3 original crops")
    for c in crops:
        if not c.get("id") or c.get("grow_seconds", 0) <= 0 or c.get("yield_count", 0) < 1:
            raise ValueError(f"Invalid crop definition: {c!r}")
    return len(crops)


def validate_solar_system_if_present() -> int:
    path = DATA / "solar_system_aster.json"
    if not path.exists():
        return 0
    bodies = load_json(path).get("bodies", [])
    if len(bodies) < 5:
        raise ValueError("data/solar_system_aster.json: expected star + 3 bodies + Tessaract Station")
    seen: set[int] = set()
    for b in bodies:
        bid = b.get("id")
        if bid in seen or not b.get("name"):
            raise ValueError(f"Invalid or duplicate celestial body: {b!r}")
        seen.add(bid)
    return len(bodies)


def self_test_negative(loc_keys: set[str]) -> None:
    try:
        validate_mission_obj({"id": "broken"}, "negative_fixture", loc_keys)
    except ValueError:
        return
    raise AssertionError("Validator failed to reject invalid mission JSON!")


def main() -> int:
    loc_keys = validate_localization()
    self_test_negative(loc_keys)
    mission_ids = validate_missions(loc_keys)
    recipe_count = validate_recipes_if_present()
    crop_count = validate_crops_if_present()
    body_count = validate_solar_system_if_present()
    print(
        f"DATA_OK loc={len(loc_keys)} missions={len(mission_ids)} "
        f"recipes={recipe_count} crops={crop_count} bodies={body_count}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
