#!/usr/bin/env python3
"""Check the module power switch: the schematic's wiring in all four channels, then one channel in ngspice.

power_switch.cir names the real SOT-23 pads (1 G, 2 S, 3 D), so a symbol with another pin order, or a
swapped source and drain, fails the wiring check. The simulation then checks off, on and an undriven EN.

Usage: python3 hardware/sim/check.py   (needs kicad-cli and ngspice on PATH; exits 1 on any failure)
"""

import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

SIM = Path(__file__).resolve().parent
BUILD = SIM.parents[1] / "build"
CHANNELS = {1: "Q1 Q2 Q3 R27", 2: "Q4 Q5 Q6 R28", 3: "Q7 Q8 Q9 R29", 4: "Q10 Q11 Q12 R30"}
# Bench node -> board net; n is the node between Q1, Q2 and Q3's gate, under any name.
NETS = {"en": "/EN{c}", "v5": "+5V", "0": "GND", "sw": "/ADM3260 I2C Isolator{c}/AVCC"}
OFF, ON = ["alter rpin=25", "alter vpin dc=0"], ["alter rpin=25", "alter vpin dc=5"]
FLOAT = ["alter rpin=1e12"]
# name, setup, analysis, quantity, minimum, maximum (None: only printed)
CASES = [
    ("off_avcc", OFF, "op", "v(avcc)", None, 0.05),
    ("float_avcc", FLOAT, "op", "v(avcc)", None, 0.05),
    ("on_avcc", ON, "op", "v(avcc)", 4.4, None),  # at 100 mA and the typical on-resistance
    ("on_pin_current", ON, "op", "-i(vpin)", None, 1e-3),
    # Over the BSS84LT1G's 0.52 A pulsed rating: README, Known issues.
    ("inrush_peak", OFF, "tran 50n 1m", "vecmax(i(visw))", None, None),
]


def wiring(bench: str) -> list[str]:
    xml = BUILD / "netlist.xml"
    sch = SIM.parent / "BREAD_Slice.kicad_sch"
    subprocess.run(["kicad-cli", "sch", "export", "netlist", "--format", "kicadxml", "-o", str(xml), str(sch)], check=True)
    root = ET.parse(xml).getroot()
    parts = {c.get("ref"): (c.findtext("value"), c.findtext("footprint")) for c in root.iter("comp")}
    pins = {(p.get("ref"), p.get("pin")): n.get("name") for n in root.iter("net") for p in n.iter("node")}
    lines = {f[0].lstrip("X"): f[1:] for f in map(str.split, bench.splitlines()) if f and re.match(r"XQ|R27", f[0])}
    errors = []
    for c, refs in CHANNELS.items():
        nets = {k: v.format(c=c) for k, v in NETS.items()}
        for name, ref in zip(("Q1", "Q2", "Q3", "R27"), refs.split()):
            *nodes, value = lines[name]
            if parts[ref][0] != value or (name[0] == "Q" and parts[ref][1] != "Package_TO_SOT_SMD:SOT-23"):
                errors.append(f"{ref}: {parts[ref]} on the board, {value} in the bench")
            for pin, node in enumerate(nodes, 1):
                net = pins[ref, str(pin)]
                if nets.setdefault(node, net) != net:
                    errors.append(f"{ref} pad {pin}: {net} on the board, {nets[node]} in the bench")
    return errors


def main() -> int:
    BUILD.mkdir(exist_ok=True)
    bench = (SIM / "power_switch.cir").read_text(encoding="utf-8")
    errors = wiring(bench)
    print(f"wiring: {len(errors)} errors in 4 channels")
    control = [".control"]
    for name, setup, analysis, quantity, _, _ in CASES:
        control += [*setup, analysis, f"let {name} = {quantity}", f"print {name}"]
    path = BUILD / "power_switch.cir"
    path.write_text("\n".join([bench, *control, ".endc", ".end", ""]), encoding="utf-8")
    run = subprocess.run(["ngspice", "-b", str(path)], capture_output=True, text=True)
    if "Transient op started" in run.stdout + run.stderr:
        errors.append("ngspice found no operating point")
    for name, *_, low, high in CASES:
        found = re.search(rf"^{name} = (\S+)", run.stdout, re.MULTILINE)
        if not found:
            errors.append(f"{name}: ngspice printed no value")
            continue
        value = float(found.group(1))
        print(f"{name} = {value:.4g} (minimum {low}, maximum {high})")
        if (low is not None and value < low) or (high is not None and value > high):
            errors.append(f"{name} = {value:.4g} is out of limits")
    print(*errors, sep="\n", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
