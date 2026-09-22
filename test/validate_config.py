"""Run with Python 3.11+: validate diagram wiring and generated artifacts."""
import json
from pathlib import Path
import re
import tomllib

root = Path(__file__).resolve().parents[1]
config = (root / "include/RobotConfig.h").read_text()
diagram = json.loads((root / "diagram.json").read_text())
groups = {}
for line in config.splitlines():
    match = re.search(r"// (FL|ML|RL|FR|MR|RR)$", line)
    if match:
        groups[match[1]] = [int(pin) for pin in re.findall(r"\{(\d+),", line)]
assert list(groups) == ["FL", "ML", "RL", "FR", "MR", "RR"]
pins = [pin for group in groups.values() for pin in group]
assert len(pins) == len(set(pins)) == 18, "Duplicate/missing GPIO"
allowed = {1, 2, *range(4, 19), 21, *range(39, 43), 47}
assert set(pins) <= allowed, "Reserved/invalid GPIO"
button_pin = int(re.search(r"forwardButtonPin = (\d+)", config)[1])
assert button_pin not in pins and button_pin == 39
buttons = [p for p in diagram["parts"] if p["id"] == "walkButton"]
assert len(buttons) == 1 and buttons[0]["type"] == "wokwi-pushbutton"
assert buttons[0]["attrs"]["key"].upper() == "W"
servos = {p["id"] for p in diagram["parts"] if p["type"] == "wokwi-servo"}
assert len(servos) == 18
connections = [c[:2] for c in diagram["connections"]]
assert [f"esp:{button_pin}", "walkButton:1.l"] in connections
assert ["esp:GND.1", "walkButton:2.l"] in connections
for leg, group in groups.items():
    assert len(group) == 3
    for joint, pin in zip(("coxa", "femur", "tibia"), group):
        servo = f"{leg}_{joint}"
        assert servo in servos
        for source, suffix in ((f"esp:{pin}", "PWM"), ("esp:5V", "V+"), ("esp:GND.1", "GND")):
            assert connections.count([source, f"{servo}:{suffix}"]) == 1
        assert sum(c[1] == f"{servo}:PWM" for c in connections) == 1
for key in ("firmware", "elf"):
    path = tomllib.loads((root / "wokwi.toml").read_text())["wokwi"][key]
    assert "\\" not in path
    artifact = root / path
    assert artifact.is_file() and artifact.stat().st_size > 0
print("PASS: 18 distinct permitted GPIOs; all servo signal/power/ground wiring; firmware/ELF paths.")
