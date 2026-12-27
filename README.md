# Atlas Scientific OEM Carrier (AOEM)

AOEM carries up to four Atlas Scientific OEM modules (pH, DO, EC or ORP;
U3, U5, U7, U9) for water-quality experiments. Each module sits behind
its own ADM3260 isolator (U2, U4, U6, U8), which passes I2C across the
barrier and powers the module from an isolated 3.5 V supply (nets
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
| J9 | M4 2ND | Module 4 (U9), second probe: centre SIG_2 to PRB3, outer REF_2 to PRB4 |
| J8 | M4 PROBE | Module 4 (U9), first probe: centre SIG_1 to PRB1, outer REF_1 to JP6 |
| J7 | M3 2ND | Module 3 (U7), second probe, as J9 |
| J6 | M3 PROBE | Module 3 (U7), first probe, as J8; outer to JP5 |
| J5 | M2 2ND | Module 2 (U5), second probe, as J9 |
| J4 | M2 PROBE | Module 2 (U5), first probe, as J8; outer to JP4 |
| J3 | M1 2ND | Module 1 (U3), second probe, as J9 |
| J2 | M1 PROBE | Module 1 (U3), first probe, as J8; outer to JP3 |

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_MCU | E-stop input, LOW = stop, through the buffer U10 |
| D3 | INT | slot bus INT |
| D4 | SYNC | slot bus SYNC |
| D5 | LED | status LED D1 (WS2812B-4020) |
| D6 | SCL_SOFT | software I2C clock to the isolators, through JP1 |
| D7 | SDA_SOFT | software I2C data to the isolators, through JP2 |
| D8 | EN4 | module 4 enable |
| D9 | EN3 | module 3 enable |
| D10 | EN2 | module 2 enable |
| D11 | EN1 | module 1 enable |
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
- **Fit each module with its pin 1 at the "PIN 1 SDA" mark.** The mark is beside the pad and stays visible.
  On the pH, ORP, EC and DO modules pin 1 is SDA, at the end with the large square chip that sits at 45°, as
  the outline inside the pads shows. The EC module has a second, smaller chip at 45° at the other end: go by
  the large one. All four kinds have 10 pins and the land has 12 pads: line up the pin 1 end, and the last
  two pads (PRB3 and PRB4, for the second jack) stay empty. A module turned by 180° also fits, at the same
  end, but wrongly: its GND pin then lies on SDA, its SCL pin on the 3.5 V supply and its SDA pin on GND. It
  cannot work, and it is fed through its I2C pins, for which Atlas Scientific gives no rating. Do not power
  it: turn it first, and do not trust one that has been powered that way.
- Tested: no bench records. The first board must show: each module's supply off and on, and under
  load; that the I2C bus stays free while modules are off; that a real module reads the isolated
  side's low level; the EC module's current; the isolators' temperature; +5V while all four start.
  The steps are in [docs/testing.md](docs/testing.md).
- The isolator is checked against its datasheet (ADM3260, Rev. G): the pinout matches, and a module that is
  off leaves the I2C bus free, because the isolator holds its bus side high until both of its supplies are
  up (page 16). The circuit is the one Atlas Scientific prints in its OEM datasheets (pH OEM V4.7, page 30),
  with two differences: a lower module supply (see Module power), and modules that stay off until the
  firmware asks.
- INT: each module's interrupt pin is left open, as Atlas Scientific asks when it
  is not used, so nothing but the isolator joins the two sides. Firmware reads the
  module's "new reading available" register instead
  ([#3](https://github.com/feastorg/Slice_AOEM/issues/3)).
- Known issues: [#4](https://github.com/feastorg/Slice_AOEM/issues/4) (channel
  pitch, 0805 lands, two hidden references per channel and the front panel, for r2).

## Use

**I2C source (JP1, JP2).** Both are three-pad solder jumpers, open as
supplied, and the isolators' I2C side (SCL_5V, SDA_5V) reaches nothing
until they are bridged. Bridge the centre pad of each to the same side:

- "BUS", the slot bus (I2C_CLK, I2C_DAT), so the host reads the modules
  directly;
- "NANO", D6 and D7 (SCL_SOFT, SDA_SOFT), so the Nano reads them.

Use "BUS" only on a 5 V slot bus: the four channels together pull each
line up to +5V through 1.18 kΩ (4.3 mA when low), which would lift a 3.3 V
controller's pins. The 4.3 mA is also above the 3 mA that standard I2C parts are
specified to sink: check the bus's low level with every part that shares it.

All four isolators share SCL_5V and SDA_5V, so the four modules need different
I2C addresses. The factory addresses are 0x64 (EC), 0x65 (pH), 0x66 (ORP) and
0x67 (DO). To give two modules of one kind different addresses, power them one
at a time.

**Module power (EN1 to EN4).** HIGH turns a module's isolated supply on, LOW turns
it off. R27 to R30 (100k) hold EN low, so every module stays off until firmware
drives its line. EN drives a 2N7002 (Q2, Q5, Q8, Q11) that pulls the isolator's
PDIS pin low; R31 to R34 (100k) pull PDIS to +5V when it is off. The isolators
stay powered from +5V, so their I2C pins never see the 5 V pull-ups with the
chip's supply off.

Four isolators starting together can draw about 1.1 A from +5V for a moment (0.28 A each at 5 V,
datasheet Figure 8). Power the board from 12 V, not from the Nano's USB, whenever modules are on, and
let the firmware start them one at a time.

The module supply is set by 20k over 11.0k: 3.47 V from the isolator's 1.23 V reference, 3.42 to 3.51 V with
1 % resistors. The datasheet gives no tolerance for the reference, and up to 3 % of change with the load.
The modules take 3.0 to 5.5 V by their current datasheets (pH V4.7, ORP V3.3, EC V3.4, DO V3.5); the pH V3.7
of 2020 still asked for 3.3 V. Atlas Scientific's EC circuit runs at 3.9 V. This board runs lower because
the EC module then draws less, and because the datasheet specifies the isolator's 30 mA only from 3 to 3.6 V
and above 4.5 V. The voltage itself may be set from 3.15 to 5.25 V.

The lower supply costs margin on the isolated I2C lines. The isolator's low level there is up to 0.85 V
(datasheet, at 0.5 mA; the pull-ups here give 0.6 mA). If a module takes 0.3 x VCC as low, that is 1.03 V
at the lowest supply (3.42 V): 0.18 V of margin, where 3.94 V nominal had 0.33 V. Atlas Scientific
prints no threshold, so [docs/testing.md](docs/testing.md) checks it with a real module.

**EC module: with a K 1.0 probe stay below 50,000 µS until the supply current is measured. With
another probe multiply by its K: 5,000 µS for K 0.1. Do not short the probe: the module then draws
its maximum.** The isolator's output is rated for 30 mA, and that is also its absolute maximum. It includes
the isolator's own 2 to 3.2 mA and the pull-ups' 1.2 mA (datasheet table 13, note 2):

| Conductivity, K 1.0 | EC module at 3.47 V | Total, typical | Total, highest |
| --- | --- | --- | --- |
| 20,000 µS | 24.1 mA | 26.8 mA | 28.6 mA |
| 50,000 µS (seawater) | 25.6 mA | 28.3 mA | 30.1 mA |
| Atlas Scientific's maximum | 27.1 mA | 29.8 mA | 31.6 mA |

The module's figures are Atlas Scientific's for 3.3 V and 5 V, interpolated. Its datasheet names no probe
for them; I take them as K 1.0, the module's default. A pH or ORP module draws about 4 mA, a DO module about
2.5 mA.

**To take an EC module further,** solder 180k (1 %, 0603) by hand on top of that channel's
20k resistor:

| Module | Resistor |
| --- | --- |
| 1 (U3) | R3 |
| 2 (U5) | R9 |
| 3 (U7) | R15 |
| 4 (U9) | R21 |

The channel then gives 3.24 V (3.20 to 3.28 V). The EC module needs 3.0 V, and the total is 28.2 mA typical
and 29.8 mA at the highest. That extends Atlas Scientific's figures below 3.3 V. If the module's maximum
stays at 26 mA, the total is 30.2 mA. So measure the current on this channel too, and stop at 25 mA. The
low-level margin drops to 0.11 V, so do the low-level check in docs/testing.md on this channel too. **Never
fit a pH module there:** its datasheet asked for 3.3 V before it said 3.0 V, and I have not tested one at
3.24 V. Write "EC ONLY 3.24 V" with a permanent marker on the bare board beside the module and beside its
"PROBE" jack.

**Isolation.** Each module, its two jacks and their outer contacts float on their
own ground. No copper of one side lies over copper of the other on any layer, so the
board adds no stitching capacitance. Smallest gaps, measured on the filled board:

| Between | F.Cu | In1.Cu | In2.Cu | B.Cu |
| --- | --- | --- | --- | --- |
| Main side and each module | 5.69 mm | 6.61 mm | 6.27 mm | 5.98 mm |
| Modules 1 and 2 | 4.88 mm | 4.88 mm | 4.88 mm | 4.88 mm |
| Modules 2 and 3 | 4.21 mm | 4.21 mm | 4.21 mm | 4.21 mm |
| Modules 3 and 4 | 3.69 mm | 3.69 mm | 3.69 mm | 3.69 mm |

DRC holds 5.6 mm and 3.6 mm on each layer (`hardware/BREAD_Slice.kicad_dru`, net
classes ISO1 to ISO4). The rules do not cover unplated holes or copper on different
layers: check those by hand after a layout change. The isolation is for measurement, to break ground loops
between probes. It is not a safety barrier: keep mains and other hazardous voltages
off the probes. The isolator itself is rated for 2500 V rms for one minute and 600 V peak of working
voltage. Its body has 5.1 mm of creepage, and its datasheet gives 5.5 mm of clearance in the plane of the
board: the 5.69 mm above keeps that too. I have not tested the board, so I claim no rating for it.

**Radio noise.** The isolators switch at 125 MHz. Their datasheet recommends a grounded enclosure,
and a printed case is not one. I have not measured the emissions.

**Cleaning.** Clean the flux from under and around each module after soldering;
Atlas Scientific warns that residue spoils the readings. It also warns that humidity
above 65 % can affect the pH readings (pH OEM V4.7, page 37).

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

**12 V input.** The board has no reverse-polarity diode or bulk capacitor
on +12V, like the Slice template; +12V feeds only the buck (C1, 22 µF) and
its enable divider (R35, R36). D2,
C38 and C39 are not fitted: they are the template's option to feed the Nano's
VIN from +12V.

**Probe input (JP3 to JP6).** One three-pad jumper per module, on the
bottom side, for modules 1 to 4 in that order. It connects the module's
fifth pin (PRB2), the return of the probe signal:

| Bridge | PRB2 goes to | Use it for |
| --- | --- | --- |
| "REG." (centre pad to pad 3) | outer contact of the first jack (REF_1) | a probe on one coaxial cable |
| "SPLIT" (centre pad to pad 1) | centre of the second jack (SIG_2) | a probe whose return has a cable of its own |

**Bridge one side before the first reading.** All four are open as supplied. PRB2 and the first jack's outer
contact then go nowhere, and the module reads wrong without reporting an error. For a pH, ORP, EC or DO
probe on one cable, bridge "REG." and use the first jack ("M1 PROBE" to "M4 PROBE"): Atlas Scientific
connects pin 4 to the connector's centre and pin 5 to its outer contact (pH OEM V4.7, pages 33 and 34).
Never bridge both sides.

Firmware: `firmware/` holds a test sketch for the bench. It switches the module supplies, scans the I2C bus
and reads a pH, an ORP, an EC and a DO module at their factory addresses; [Testing](docs/testing.md) uses
it. It uses the slot bus only, not D6 and D7, it does no calibration, and it has not run on hardware.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U10 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

The design notes in [docs/README.md](docs/README.md) describe the
isolator, the module enable and the layer stack.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>
