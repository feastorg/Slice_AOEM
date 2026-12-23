# Atlas Scientific OEM Carrier (AOEM)

AOEM carries up to four Atlas Scientific OEM modules (pH, DO, EC or ORP;
U3, U5, U7, U9) for water-quality experiments. Each module sits behind
its own ADM3260 isolator (U2, U4, U6, U8), which passes I2C across the
barrier and powers the module from an isolated 3.9 V supply (nets
ISO1_3V3 to ISO4_3V3). Each module has two SMA probe jacks on the front
edge. The isolators' I2C side joins either the slot bus or the Nano's
software I2C (JP1, JP2; see Use).

**Board:** L, 4 layers · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml), which also
lists the front-edge exceptions for the jacks

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_AOEM/)

## Connections

SMA jacks on the front edge, starting from the end opposite the status
LED (D1). Each jack's centre and outer contact are on its module's
isolated side.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J9 | none | Module 4 (U9), second probe: centre SIG_2 to PRB3, outer REF_2 to PRB4 |
| J8 | none | Module 4 (U9), first probe: centre SIG_1 to PRB1, outer REF_1 to JP6 |
| J7 | none | Module 3 (U7), second probe, as J9 |
| J6 | none | Module 3 (U7), first probe, as J8; outer to JP5 |
| J5 | none | Module 2 (U5), second probe, as J9 |
| J4 | none | Module 2 (U5), first probe, as J8; outer to JP4 |
| J3 | none | Module 1 (U3), second probe, as J9 |
| J2 | none | Module 1 (U3), first probe, as J8; outer to JP3 |

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_MCU | E-stop input, LOW = stop: bus pin 6 through R25 (1k), R26 (100k) to GND |
| D3 | INT | slot bus INT |
| D4 | SYNC | slot bus SYNC |
| D5 | LED | status LED D1 (WS2812B-4020) |
| D6 | SCL_SOFT | software I2C clock to the isolators, through JP1 |
| D7 | SDA_SOFT | software I2C data to the isolators, through JP2 |
| D8 | EN4 | module 4 power switch |
| D9 | EN3 | module 3 power switch |
| D10 | EN2 | module 2 power switch |
| D11 | EN1 | module 1 power switch |
| A4 / A5 | I2C_DAT / I2C_CLK | slot bus I2C |

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / Atlas Sci
  / OEM / SLC_AOEM / G3 r1 12-2026".
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits in front of D1. The hand parts are A1, D1,
  J1, the jacks J2-J9 and the modules U3, U5, U7, U9. The parts list names the
  OEM-pH for each module; buy the module each channel is for. JLC had 73 of the
  isolator (ADM3260ARSZ, C208558, four per board) on 2026-12-23: check its stock
  before ordering.
- Tested: no bench records. The power switches and the 3.9 V supply are not
  measured; one switch is checked in simulation (see Module power).
- Not confirmed: I have not read the ADM3260 datasheet. Check four things in it
  before ordering:
  - the internal reference: 3.9 V assumes the 1.23 V of its relative, the
    ADuM5010;
  - the supply and output current limits: Atlas Scientific's circuit says 3.0 to
    5.5 V in and 150 mW out, which an EC module at full reading comes near;
  - the isolation rating: the board keeps 5.69 mm between the two sides, and I
    claim no rating;
  - whether SCL2 and SDA2 tolerate the 5 V pull-ups while a module is off. Atlas
    Scientific's circuit does not answer it: it switches with PDIS and keeps the
    chip powered, while this board removes the chip's supply. Until it is
    answered, keep all four modules on when any is in use.
- Known issues: [#3](https://github.com/feastorg/Slice_AOEM/issues/3)
  (isolate the modules' INT lines, for r2; they are not connected, so firmware
  polls) and [#4](https://github.com/feastorg/Slice_AOEM/issues/4) (channel
  pitch, 0805 lands, hidden references and the front panel, for r2).

## Use

**I2C source (JP1, JP2).** Both are three-pad solder jumpers, open as
supplied, and the isolators' I2C side (SCL_5V, SDA_5V) reaches nothing
until they are bridged. Bridge the centre pad of each to the same side:

- the B side to the slot bus (I2C_CLK, I2C_DAT), so the host reads the
  modules directly;
- the A side to D6 and D7 (SCL_SOFT, SDA_SOFT), so the Nano reads them.

Use the B side only on a 5 V slot bus: the four channels together pull each
line up to +5V through 1.18 kΩ (4.3 mA when low), which would lift a 3.3 V
controller's pins.

All four isolators share SCL_5V and SDA_5V, so the four modules need
different I2C addresses. The factory addresses are 0x64 (EC), 0x65 (pH) and
0x66 (ORP). I have not checked the DO module's address, pinout or supply range
against its datasheet. To give two modules of one kind different addresses, power them
one at a time.

**Module power (EN1 to EN4).** HIGH turns a module's isolator and supply on,
LOW turns them off. R27 to R30 (100k) hold EN low, so every module stays off
until firmware drives its line. Each switch is a BSS84LT1G (0.13 A). R31 to R34
(100k) and C40 to C43 (10 nF) ramp it on over about 2.5 ms. The 100k sits in the
2N7002's drain lead, not the P-FET's gate lead: there a fast rise of +5V would
switch the module on through the 10 nF, and turn-off would take about 4 ms.

`python3 hardware/sim/check.py`, with `kicad-cli` and `ngspice` on PATH, compares
the four switches' wiring with the real SOT-23 pads and simulates one, at the
P-FET's threshold limits:

| Check | Result | Limit |
| --- | --- | --- |
| AVCC, off or EN undriven | 0 V | 0.05 V |
| AVCC on into 50 Ω (91 / 83 mA), typical / worst | 4.57 / 4.17 V | 4.4 / 3.0 V |
| Inrush peak | 0.13 A | 0.52 A, the pulsed rating |
| Gate off after EN falls | 0.08 µs | 10 µs |
| AVCC when +5V rises in 10 µs, EN undriven | 0.04 V | 0.5 V |
| Q3's peak current in that rise | 0.40 A | 0.52 A |
| AVCC when +5V rises in 4 ms, EN undriven | 0.53 V | 2.4 V |

The FET models are generic, fitted to the datasheets. After switch-off, AVCC
falls as the module's load drains 20 µF: below 2.4 V in 0.8 ms into 50 Ω, longer at
a lighter load. Drive EN from the Nano only: with EN already high while +5V rises
in 10 µs, the peak is 1.0 A, over the pulsed rating.

**12 V input.** The board has no reverse-polarity diode or bulk capacitor
on +12V, like the Slice template; +12V feeds only the buck (C1, 22 µF). D2,
C38 and C39 are not fitted: they are the template's option to feed the Nano's
VIN from +12V.

**Probe input (JP3 to JP6).** One three-pad jumper per module, on the
bottom side, ties the module's PRB2 pin either to its second jack's
centre (SIG_2, the A side) or to its first jack's outer contact (REF_1,
the B side). Bridge the side that the module's probe wiring needs, per
Atlas Scientific's datasheet for that module.

Firmware: none yet. Firmware for this board must read the e-stop (D2)
with no internal pull-up, as [Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-polarity)
requires of a G3 board.

The design notes in [docs/README.md](docs/README.md) describe the
isolator, the power switch and the layer stack.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
