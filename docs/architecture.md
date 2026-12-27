---
title: "Architecture"
description: "Hardware and firmware architecture overview."
---

# Architecture

## Hardware

The board carries four Atlas Scientific OEM modules, each on its own isolated side.

| Block | Parts | What it does |
| --- | --- | --- |
| Supply | U1 | 12 V from the slot bus to 5 V |
| Controller | A1 | Arduino Nano: reads the modules, or only switches them |
| I2C source | JP1, JP2 | join the isolators to the slot bus ("BUS") or to D6 and D7 ("NANO") |
| Isolators | U2, U4, U6, U8 | ADM3260: I2C across the barrier, and 3.5 V for the module |
| Module switches | Q2, Q5, Q8, Q11 | D8 to D11 start or stop each isolated supply |
| Modules | U3, U5, U7, U9 | pH, ORP, EC or DO |
| Probe input | JP3 to JP6, J2 to J9 | two SMA jacks per module |

The README has the pin map, the jumper settings and the isolation gaps. The layer stack is in the
[design notes](README.md).

## Firmware

`firmware/` holds only a test sketch for the bench ([Testing](testing.md)). The product firmware must:

- read the e-stop on D2 with no internal pull-up;
- start the modules one at a time, with D8 to D11 HIGH;
- read each module's "new reading available" register, since the interrupt pins are open.
