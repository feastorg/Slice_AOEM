# Atlas Scientific OEM Carrier (AOEM)

AOEM carries up to four Atlas Scientific OEM modules (pH, DO, EC or ORP;
U3, U5, U7, U9) for water-quality experiments. Each module sits behind
its own ADM3260 isolator (U2, U4, U6, U8), which passes I2C across the
barrier and powers the module from an isolated 3.3 V supply. Each module
has two SMA probe jacks on the front edge. The isolators' I2C side joins
either the slot bus or the Nano's software I2C (JP1, JP2; see Use).

**Board:** L, 4 layers · **MCU:** Arduino Nano, socketed ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml), which also
lists the outline and hole exceptions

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

- Built: not yet built. The silkscreen title reads "R1 11-2026".
- Tested: no bench records.
- Known issues: [#12](https://github.com/feastorg/Slice_AOEM/issues/12)
  (buck values, 0805 lands, part numbers, input protection and the silk
  title, left after core v1), [#2](https://github.com/feastorg/Slice_AOEM/issues/2)
  (outline and `slice.yaml` dimensions against the L format),
  [#3](https://github.com/feastorg/Slice_AOEM/issues/3) (isolate the INT
  lines, for r2) and [#4](https://github.com/feastorg/Slice_AOEM/issues/4)
  (channel pitch, square outline and hidden references, for r2).

## Use

**I2C source (JP1, JP2).** Both are three-pad solder jumpers, open as
supplied, and the isolators' I2C side (SCL_5V, SDA_5V) reaches nothing
until they are bridged. Bridge the centre pad of each to the same side:

- the B side to the slot bus (I2C_CLK, I2C_DAT), so the host reads the
  modules directly;
- the A side to D6 and D7 (SCL_SOFT, SDA_SOFT), so the Nano reads them.

All four isolators share SCL_5V and SDA_5V, so the four modules need
different I2C addresses.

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
