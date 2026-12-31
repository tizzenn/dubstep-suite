#!/usr/bin/env python3
"""Validate Teacher lesson metadata against the live plugin parameter IDs and preset manifest."""
import json
import re
import sys
from pathlib import Path

def fail(message):
    raise SystemExit(f"Teacher catalog validation failed: {message}")

if len(sys.argv) != 4:
    fail("usage: validate_teacher_catalog.py <plugin.cpp> <presets.json> <lessons.json>")

source = Path(sys.argv[1]).read_text(encoding="utf-8")
presets = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
catalog = json.loads(Path(sys.argv[3]).read_text(encoding="utf-8"))

# Match the stable ID passed as the first argument to addParam(...).
parameter_ids = set(re.findall(r'addParam\s*\(\s*mpc::\w+Param\s*\(\s*"([^"]+)"', source))
if len(parameter_ids) != 53:
    fail(f"expected 53 live parameter IDs, found {len(parameter_ids)}")

preset_names = {item["name"] for item in presets.get("presets", [])}
lessons = catalog.get("lessons")
if catalog.get("schema_version") != 1 or catalog.get("mode") != "teacher":
    fail("unsupported schema_version or mode")
if not isinstance(lessons, list) or not lessons:
    fail("lessons must be a non-empty array")

lesson_ids = [lesson.get("id") for lesson in lessons]
if len(lesson_ids) != len(set(lesson_ids)) or any(not item for item in lesson_ids):
    fail("lesson IDs must be present and unique")
known_lessons = set(lesson_ids)
for lesson in lessons:
    if lesson.get("preset") not in preset_names:
        fail(f"{lesson.get('id')}: unknown starting preset {lesson.get('preset')!r}")
    for prerequisite in lesson.get("prerequisites", []):
        if prerequisite not in known_lessons:
            fail(f"{lesson['id']}: unknown prerequisite {prerequisite}")
    steps = lesson.get("steps")
    if not isinstance(steps, list) or not steps:
        fail(f"{lesson['id']}: steps must be a non-empty array")
    step_ids = [step.get("id") for step in steps]
    if len(step_ids) != len(set(step_ids)) or any(not item for item in step_ids):
        fail(f"{lesson['id']}: step IDs must be present and unique")
    for step in steps:
        referenced = set(step.get("parameters", []))
        targets = set(step.get("targets", {}))
        unknown = (referenced | targets) - parameter_ids
        if unknown:
            fail(f"{lesson['id']}/{step['id']}: unknown parameter IDs {sorted(unknown)}")
        if not targets.issubset(referenced):
            fail(f"{lesson['id']}/{step['id']}: every target must also be listed in parameters")

# Detect prerequisite cycles with a depth-first traversal.
graph = {lesson["id"]: lesson.get("prerequisites", []) for lesson in lessons}
visiting, visited = set(), set()
def visit(node):
    if node in visiting:
        fail(f"prerequisite cycle includes {node}")
    if node in visited:
        return
    visiting.add(node)
    for dependency in graph[node]:
        visit(dependency)
    visiting.remove(node)
    visited.add(node)
for lesson_id in graph:
    visit(lesson_id)

print(f"Teacher catalog OK: {len(lessons)} lessons, "
      f"{sum(len(x['steps']) for x in lessons)} steps, "
      f"{len(parameter_ids)} live parameter IDs, {len(preset_names)} presets")
