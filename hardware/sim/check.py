#!/usr/bin/env python3
"""Check the module power switch: the schematic's wiring in all four channels, then one channel in ngspice.

power_switch.cir names the real SOT-23 pads (1 G, 2 S, 3 D), so a symbol with another pin order, or a
swapped source and drain, fails the wiring check. The simulation then judges off, on, an undriven EN,
the inrush, the turn-off, and a rise of +5V with EN undriven, at Q3's threshold limits.

Usage: python3 hardware/sim/check.py   (needs kicad-cli and ngspice on PATH; exits 1 on any failure)
"""

import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

SIM = Path(__file__).resolve().parent
BUILD = SIM.parents[1] / "build"
PARTS = "Q1 Q2 Q3 R27 R31 C40".split()
CHANNELS = {
    1: "Q1 Q2 Q3 R27 R31 C40",
    2: "Q4 Q5 Q6 R28 R32 C41",
    3: "Q7 Q8 Q9 R29 R33 C42",
    4: "Q10 Q11 Q12 R30 R34 C43",
}
# Bench node -> board net; g (Q3's gate) and n (Q2's drain) are matched under any name.
NETS = {"en": "/EN{c}", "v5": "+5V", "0": "GND", "d3": "/ADM3260 I2C Isolator{c}/AVCC", "avcc": "/ADM3260 I2C Isolator{c}/AVCC"}

TYP = "altermod pch3 vto=-1.82"
LOW = "altermod pch3 vto=-0.9"  # VGS(th) minimum: the most inrush, the slowest turn-off
HIGH = "altermod pch3 vto=-2.0"  # VGS(th) maximum
RMAX, RTYP = "alter r.xq3.rd=8.8", "alter r.xq3.rd=3.6"  # 10 ohm maximum and 4.7 ohm typical in all
DRIVEN, OPEN = "alter rpin=25", "alter rpin=1e12"
STEP = "alter @vu1[pwl] = [ 0 0 10u 0 20u 5 ]"  # +5V in 10 us
RAMP = "alter @vu1[pwl] = [ 0 0 10u 0 4.01m 5 ]"  # +5V in 4 ms, U1's soft start
RATING = 0.52  # A, BSS84LT1G pulsed drain current
# commands, then (name, quantity or meas, minimum, maximum) judged after them
CASES = [
    ([TYP, DRIVEN, "alter vpin dc=0", "op"], [("off_avcc", "v(avcc)", None, 0.05)]),
    ([OPEN, "op"], [("undriven_avcc", "v(avcc)", None, 0.05)]),
    ([DRIVEN, "alter vpin dc=5", "op"], [("on_avcc", "v(avcc)", 4.4, None), ("on_pin_current", "-i(vpin)", None, 1e-3)]),
    ([HIGH, RMAX, "op"], [("on_avcc_worst", "v(avcc)", 3.0, None)]),  # Atlas's ADM3260 circuit takes 3.0 to 5.5 V
    (
        [LOW, RTYP, "tran 200n 12m 0 1u"],
        [
            ("inrush_peak", "vecmax(i(visw))", None, RATING),
            ("gate_off_time", "meas trig v(en) val=2.5 fall=1 targ vgs val=0.9 fall=1", None, 10e-6),
        ],
    ),
    # AVCC must stay below the 2.4 V at which the ADuM5010 family shuts down
    ([OPEN, STEP, "tran 50n 2m 0 100n"], [("step_avcc", "vecmax(v(avcc))", None, 0.5), ("step_peak", "vecmax(i(visw))", None, RATING)]),
    ([RAMP, "tran 200n 8m 0 1u"], [("ramp_avcc", "vecmax(v(avcc))", None, 2.4)]),
]


def wiring(bench: str) -> list[str]:
    xml = BUILD / "netlist.xml"
    sch = SIM.parent / "BREAD_Slice.kicad_sch"
    subprocess.run(["kicad-cli", "sch", "export", "netlist", "--format", "kicadxml", "-o", str(xml), str(sch)], check=True)
    root = ET.parse(xml).getroot()
    parts = {c.get("ref"): (c.findtext("value"), c.findtext("footprint")) for c in root.iter("comp")}
    pins = {(p.get("ref"), p.get("pin")): n.get("name") for n in root.iter("net") for p in n.iter("node")}
    lines = {f[0].lstrip("X"): f[1:] for f in map(str.split, bench.splitlines()) if f and re.match(r"XQ|R27|R31|C40", f[0])}
    errors = []
    for c, refs in CHANNELS.items():
        nets = {k: v.format(c=c) for k, v in NETS.items()}
        for name, ref in zip(PARTS, refs.split()):
            *nodes, value = lines[name]
            value = value.removesuffix("_Q1")
            if parts[ref][0].split()[0] != value or (name[0] == "Q" and parts[ref][1] != "Package_TO_SOT_SMD:SOT-23"):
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
    for commands, measures in CASES:
        control += [*commands, "let vgs = v(v5) - v(g)"]
        for name, quantity, _, _ in measures:
            if quantity.startswith("meas "):
                control.append(quantity.replace("meas", f"meas tran {name}", 1))
            else:
                control += [f"let {name} = {quantity}", f"print {name}"]
    path = BUILD / "power_switch.cir"
    path.write_text("\n".join([bench, *control, ".endc", ".end", ""]), encoding="utf-8")
    run = subprocess.run(["ngspice", "-b", str(path)], capture_output=True, text=True)
    if "Transient op started" in run.stdout + run.stderr:
        errors.append("ngspice found no operating point")
    for name, _, low, high in [m for _, measures in CASES for m in measures]:
        found = re.search(rf"^{name} += +(\S+)", run.stdout, re.MULTILINE)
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
