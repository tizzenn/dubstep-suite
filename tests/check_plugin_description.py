#!/usr/bin/env python3
"""Check the MPC SDK's own parameter/program description against the prototype contract."""

import json
import sys

EXPECTED_PARAMS = [
    "master",
    "osc_a_wave", "osc_a_oct", "osc_a_level",
    "osc_b_wave", "osc_b_oct", "osc_b_level",
    "sub_wave", "sub_oct", "sub_level",
    "lfo_rate", "lfo_depth", "lfo_shape", "lfo_target",
    "lfo_sync", "lfo_division",
    "lfo2_rate", "lfo2_depth", "lfo2_shape", "lfo2_target", "lfo2_sync", "lfo2_division",
    "fm_amount", "fm_ratio",
    "attack", "decay", "sustain", "release",
    "filter_a_mode", "filter_a_cutoff", "filter_a_res",
    "filter_b_mode", "filter_b_cutoff", "filter_b_res",
    "bend_range", "drive", "drive_character",
    "macro_weight", "macro_bite", "macro_motion", "macro_growl",
    "macro_space", "macro_grit", "macro_sub", "macro_shape",
    "wah_mode", "wah_pedal", "wah_sensitivity", "wah_release",
    "formant_mode", "formant_vowel", "formant_morph", "formant_mix",
    "phaser_mode", "phaser_depth", "phaser_feedback", "phaser_mix",
    "flanger_mode", "flanger_depth", "flanger_feedback", "flanger_mix",
    "bitcrush_mode", "bitcrush_bits", "bitcrush_rate", "bitcrush_mix",
    "ring_mod_mode", "ring_mod_frequency", "ring_mod_bias", "ring_mod_mix",
    "stutter_mode", "stutter_division", "stutter_mix",
]

if len(sys.argv) != 4:
    raise SystemExit("usage: check_plugin_description.py <description.json> <ui.json> <presets.json>")

with open(sys.argv[1], "r", encoding="utf-8") as handle:
    data = json.load(handle)
with open(sys.argv[2], "r", encoding="utf-8") as handle:
    ui = json.load(handle)
with open(sys.argv[3], "r", encoding="utf-8") as handle:
    preset_manifest = json.load(handle)

params = data.get("params")
programs = data.get("programs")
vst = data.get("vst", {})
if not isinstance(params, list) or not isinstance(programs, list):
    raise SystemExit("FAIL: SDK description is missing params/programs arrays")

actual_ids = [item.get("id") for item in params]
actual_names = [item.get("name") for item in params]
if any(not isinstance(name, str) or len(name) > 12 for name in actual_names):
    long_names = [name for name in actual_names if not isinstance(name, str) or len(name) > 12]
    raise SystemExit(f"FAIL: MPC parameter names must be <=12 characters: {long_names!r}")
if actual_ids != EXPECTED_PARAMS:
    raise SystemExit(f"FAIL: parameter ID/order mismatch: {actual_ids!r}")
if vst.get("numParams") != len(EXPECTED_PARAMS):
    raise SystemExit(f"FAIL: host sees {vst.get('numParams')} params, expected {len(EXPECTED_PARAMS)}")

by_id = {item.get("id"): item for item in params}
expected_choices = {
    "osc_a_wave": ["Sine", "Triangle", "Saw", "Square"],
    "osc_b_wave": ["Sine", "Triangle", "Saw", "Square"],
    "sub_wave": ["Sine", "Triangle"],
    "lfo_shape": ["Sine", "Triangle", "Saw", "Square"],
    "lfo_target": ["Off", "Filter A", "Filter B", "A Morph", "B Morph"],
    "lfo_division": ["1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/4D", "1/8D"],
    "lfo2_shape": ["Sine", "Triangle", "Saw", "Square"],
    "lfo2_target": ["Off", "Pitch", "Filter B", "B Morph"],
    "lfo2_division": ["1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/4D", "1/8D"],
    "filter_a_mode": ["LP", "BP", "HP", "Notch"],
    "filter_b_mode": ["Off", "LP", "BP", "HP", "Notch"],
    "drive_character": ["Smooth", "Tube", "Round", "Hard"],
    "wah_mode": ["Off", "Manual", "Auto", "LFO"],
    "formant_mode": ["Off", "On"],
    "formant_vowel": ["A", "E", "I", "O", "U"],
    "phaser_mode": ["Off", "On"],
    "flanger_mode": ["Off", "On"],
    "bitcrush_mode": ["Off", "On"],
    "ring_mod_mode": ["Off", "On"],
    "stutter_mode": ["Off", "On"],
    "stutter_division": ["1/16", "1/8", "1/4"],
}
for param_id, choices in expected_choices.items():
    if by_id[param_id].get("choices") != choices:
        raise SystemExit(
            f"FAIL: {param_id} choices are {by_id[param_id].get('choices')!r}, expected {choices!r}"
        )
if abs(by_id["lfo_rate"].get("min", 0) - 0.05) > 1e-6 or abs(by_id["lfo_rate"].get("max", 0) - 20.0) > 1e-6:
    raise SystemExit("FAIL: LFO Rate range must be 0.05–20 Hz")
if abs(by_id["lfo2_rate"].get("min", 0) - 0.05) > 1e-6 or abs(by_id["lfo2_rate"].get("max", 0) - 20.0) > 1e-6:
    raise SystemExit("FAIL: LFO 2 Rate range must be 0.05–20 Hz")
if by_id["phaser_depth"].get("min") != 0 or by_id["phaser_depth"].get("max") != 100:
    raise SystemExit("FAIL: Phaser Depth range must be 0–100%")
if by_id["phaser_feedback"].get("min") != 0 or by_id["phaser_feedback"].get("max") != 95:
    raise SystemExit("FAIL: Phaser Feedback range must be 0–95%")
if by_id["phaser_mix"].get("min") != 0 or by_id["phaser_mix"].get("max") != 100:
    raise SystemExit("FAIL: Phaser Mix range must be 0–100%")
if by_id["flanger_depth"].get("min") != 0 or by_id["flanger_depth"].get("max") != 100:
    raise SystemExit("FAIL: Flanger Depth range must be 0–100%")
if by_id["flanger_feedback"].get("min") != 0 or by_id["flanger_feedback"].get("max") != 85:
    raise SystemExit("FAIL: Flanger Feedback range must be 0–85%")
if by_id["flanger_mix"].get("min") != 0 or by_id["flanger_mix"].get("max") != 100:
    raise SystemExit("FAIL: Flanger Mix range must be 0–100%")
if by_id["bitcrush_bits"].get("min") != 4 or by_id["bitcrush_bits"].get("max") != 16:
    raise SystemExit("FAIL: Bitcrush Bits range must be 4–16")
if abs(by_id["bitcrush_rate"].get("min", 0) - 500.0) > 1e-6 or abs(by_id["bitcrush_rate"].get("max", 0) - 48000.0) > 1e-6:
    raise SystemExit("FAIL: Bitcrush Rate range must be 500–48000 Hz")
if by_id["bitcrush_mix"].get("min") != 0 or by_id["bitcrush_mix"].get("max") != 100:
    raise SystemExit("FAIL: Bitcrush Mix range must be 0–100%")
if abs(by_id["ring_mod_frequency"].get("min", 0) - 20.0) > 1e-6 or abs(by_id["ring_mod_frequency"].get("max", 0) - 2000.0) > 1e-6:
    raise SystemExit("FAIL: Ring Mod frequency range must be 20–2000 Hz")
if by_id["ring_mod_bias"].get("min") != 0 or by_id["ring_mod_bias"].get("max") != 100:
    raise SystemExit("FAIL: Ring Mod bias range must be 0–100%")
if by_id["ring_mod_mix"].get("min") != 0 or by_id["ring_mod_mix"].get("max") != 100:
    raise SystemExit("FAIL: Ring Mod mix range must be 0–100%")
if by_id["stutter_mix"].get("min") != 0 or by_id["stutter_mix"].get("max") != 100:
    raise SystemExit("FAIL: Stutter mix range must be 0–100%")
if by_id["lfo2_depth"].get("min") != 0 or by_id["lfo2_depth"].get("max") != 100:
    raise SystemExit("FAIL: LFO 2 Depth range must be 0–100%")
if by_id["lfo_depth"].get("min") != 0 or by_id["lfo_depth"].get("max") != 100:
    raise SystemExit("FAIL: LFO Depth range must be 0–100%")
if by_id["fm_amount"].get("min") != 0 or by_id["fm_amount"].get("max") != 100:
    raise SystemExit("FAIL: FM Amount range must be 0–100%")
if by_id["drive"].get("min") != 0 or by_id["drive"].get("max") != 100:
    raise SystemExit("FAIL: Drive range must be 0–100%")
if abs(by_id["fm_ratio"].get("min", 0) - 0.25) > 1e-6 or abs(by_id["fm_ratio"].get("max", 0) - 8.0) > 1e-6:
    raise SystemExit("FAIL: FM Ratio range must be 0.25–8.0x")

# The SDK exposes one inert VST2 "Default" slot when no addProgram() calls exist.
# The authoritative built-in-program list is the SDK description array above.
if programs:
    raise SystemExit("FAIL: built-in programs must be absent when MPC .xpl presets are used")

manifest_presets = preset_manifest.get("presets")
if not isinstance(manifest_presets, list) or len(manifest_presets) != 30:
    raise SystemExit(f"FAIL: expected exactly 30 MPC factory presets, got {len(manifest_presets) if isinstance(manifest_presets, list) else 'no manifest'}")
manifest_names = [p.get("name") for p in manifest_presets]
if len(set(manifest_names)) != 30:
    raise SystemExit("FAIL: factory preset names must be unique")
if [p.get("number") for p in manifest_presets] != list(range(30)):
    raise SystemExit("FAIL: factory preset numbering must be consecutive from 0 to 29")
if any(not p.get("folder") or p.get("group") != "Factory" for p in manifest_presets):
    raise SystemExit("FAIL: every factory preset must have Factory group and a sound-family folder")
if manifest_presets[0].get("name") != "Init" or len(manifest_presets[0].get("values", {})) != len(EXPECTED_PARAMS):
    raise SystemExit("FAIL: first factory preset must retain the complete original Init patch")

if data.get("mpe") is not False:
    raise SystemExit("FAIL: MPE must remain disabled in the MVP")

if ui.get("qlinkGroups") != "columns":
    raise SystemExit("FAIL: MPC UI must use the shared column-oriented Q-Link convention")

pages = ui.get("pages", [])
if not pages or any(len(page.get("name", "")) > 8 for page in pages):
    raise SystemExit("FAIL: UI pages must have short, visible function-key labels")

def slot_name(control):
    if control == "empty":
        return "empty"
    if not isinstance(control, dict) or "param" not in control:
        raise SystemExit("FAIL: invalid MPC UI control slot")
    return control["param"]

def page_columns(page):
    controls = page.get("controls", [])
    if len(controls) != 16:
        raise SystemExit(f"FAIL: {page.get('name')} must define the complete 4x4 grid")
    return [[slot_name(controls[row * 4 + col]) for row in range(4)] for col in range(4)]

empty_column = ["empty", "empty", "empty", "empty"]
expected_layout = {
    "MIX": [
        ["Master", "A Level", "B Level", "Sub Level"],
        ["Stutter", "Stut Div", "Stut Mix", "empty"], empty_column, empty_column,
    ],
    "OSC": [
        ["A Wave", "A Oct", "B Wave", "B Oct"],
        ["Sub Wave", "Sub Oct", "empty", "empty"],
        ["Formant", "Vowel", "Morph", "Fmnt Mix"],
        ["Ring Mod", "Ring Freq", "Ring Bias", "Ring Mix"],
    ],
    "FILTER": [
        ["A Mode", "A Cutoff", "A Res", "empty"],
        ["B Mode", "B Cutoff", "B Res", "empty"],
        ["Wah Mode", "Wah Pedal", "Wah Sens", "Wah Rel"],
        ["Phaser", "Phs Depth", "Phs Fdbk", "Phs Mix"],
    ],
    "ENV": [
        ["Attack", "Decay", "Sustain", "Release"],
        ["Bend Range", "empty", "empty", "empty"],
        empty_column, empty_column,
    ],
    "MOTION": [
        ["LFO Rate", "LFO Depth", "LFO Shape", "LFO Target"],
        ["LFO 2 Rate", "LFO 2 Depth", "LFO 2 Shape", "LFO 2 Target"],
        ["FM Amount", "FM Ratio", "Drive", "Drive Char"],
        ["LFO Sync", "LFO Division", "LFO 2 Sync", "LFO2 Div"],
    ],
    "PLAY": [
        ["Weight", "Bite", "Motion", "Growl"],
        ["Space", "Grit", "Sub", "Shape"],
        ["Flanger", "Flng Depth", "Flng Fdbk", "Flng Mix"],
        ["Bitcrush", "Crush Bits", "Crush Rate", "Crush Mix"],
    ],
}
if [page["name"] for page in pages] != list(expected_layout):
    raise SystemExit("FAIL: MPC UI page order or names changed unexpectedly")

ui_controls = []
for page in pages:
    columns = page_columns(page)
    if columns != expected_layout[page["name"]]:
        raise SystemExit(f"FAIL: {page['name']} column Q-Link groups differ: {columns!r}")
    for control in page["controls"]:
        if isinstance(control, dict) and "param" in control:
            ui_controls.append(control)

ui_names = [control["param"] for control in ui_controls]
if len(ui_names) != len(set(ui_names)):
    raise SystemExit("FAIL: a UI parameter is mapped more than once")
if set(ui_names) != set(actual_names):
    missing = sorted(set(actual_names) - set(ui_names))
    unknown = sorted(set(ui_names) - set(actual_names))
    raise SystemExit(f"FAIL: UI mapping mismatch; missing={missing}, unknown={unknown}")

widgets = {control["param"]: control for control in ui_controls}
for name in ("Master", "A Level", "B Level", "Sub Level", "Attack", "Decay", "Sustain", "Release"):
    if widgets[name].get("widget") != "fader":
        raise SystemExit(f"FAIL: {name} must use a fader")
if widgets["B Mode"].get("widget") != "knob" or widgets["B Mode"].get("overlay") != "menu":
    raise SystemExit("FAIL: five-choice B Mode must use a menu knob")

# Keep the visual control type consistent with the number of discrete choices.
# MPC SDK guidance: 2–4 choices use labelled segments; 5+ use a menu overlay.
for param in params:
    name = param.get("name")
    choices = param.get("choices") or []
    control = widgets[name]
    if len(choices) >= 5:
        if control.get("widget") != "knob" or control.get("overlay") != "menu":
            raise SystemExit(f"FAIL: {name} has {len(choices)} choices and must use a menu knob")
    elif 2 <= len(choices) <= 4:
        if control.get("widget") != "switch":
            raise SystemExit(f"FAIL: {name} has {len(choices)} choices and must use labelled segments")

# The first Q-Link column is the main performance block and must be
# directly adjustable, not discrete switches.
first_group = expected_layout[pages[0]["name"]][0]
if any(
    name != "empty" and widgets[name].get("widget") not in ("knob", "fader")
    for name in first_group
):
    raise SystemExit("FAIL: first Q-Link column must use continuous knobs/faders")

print(
    f"PASS: SDK reports {len(params)} ordered parameters, "
    f"{len(manifest_presets)} MPC-native factory presets, all {len(ui_names)} UI mappings, "
    "and MPE disabled"
)
