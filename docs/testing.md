---
title: "Testing"
description: "Test procedures and results."
---

# Testing

Nothing has been measured: the board is not built.

## The test sketch

It is in `firmware/`, for steps 3 to 10. Load it from the repo's root: `pio run -d firmware -t upload`, then
`pio device monitor -d firmware`, 115200 baud. It has not run on a board.

- Single characters: `1` to `4` switch that module's supply on, `a` all four in the same moment, and `x` all
  four off. `s` scans the I2C bus. `r` reads each module that answers 1000 times and counts the errors.
- Once a second it prints a line such as `D2=1 ON=12-- SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH 7.012, 0x66
  ORP no answer, 0x67 DO no answer`: the e-stop input, where 0 is stop, the supplies that are on, the level
  of the bus lines between two transfers, and the four kinds of module at their factory addresses. It does
  not calibrate. A DO value only shows that the module measures: it means nothing before a calibration in
  air, and the module also needs the water's temperature, the salinity and the air pressure, which the
  sketch does not send.
- In place of a value: `starting` in the first second after a supply comes on, `no answer`, `wrong type`
  (another kind of module at that address), `no new reading` (it answers, but it measures nothing), or `BUS
  STUCK`: a line of the bus is held low, or nothing pulls it up. None of these is a reading.
- **The supplies stay off while D2 is 0, and a stop switches them off.** After its release only a new `1` to
  `4` or `a` switches one on. So the Loaf's e-stop must be released for every step here. The sketch does not
  measure the 12 V: with USB in and the 12 V gone, the supplies stay on, fed from USB. Send `x` first. Never
  send `a` on USB alone: four supplies starting together can draw about 1.1 A.
- D1 is blue for a second after a reset, then red while D2 is 0 and green while it is 1. Opening the monitor
  usually resets the Nano, and that switches the supplies off.
- On the desk, with the Nano alone, every input is open, so any `D2`, `SDA` and `SCL` are right, and `no
  answer` or `BUS STUCK`. In the board with JP1 and JP2 open it is the same for the bus.

## First power-up

On the first board, check in this order:

1. No module fitted, 12 V on: +5V is present, and each isolated supply is off.
2. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12 V on, with an
   oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on first.
3. Load the test sketch. Loaf on, then USB. Press the e-stop: red, `D2=0`, and `1` switches nothing on.
   Release it: green, `D2=1`, and still nothing on. `1`, `x`, `2`, `x`, `3`, `x`, `4`: 3.4 to 3.6 V on that
   module's supply, and nothing on the others. Then switch off, and repeat with 150 Ω (0.25 W) from VCC to GND
   of each module's land (pads P3 and P8), about 23 mA: still 3.3 V or more. Do not go lower than 150 Ω: the
   isolator's own current comes on top, and 30 mA is its limit. Switch all four on, `1` to `4`, and leave them
   loaded for 30 minutes, in the case if there is one: the isolators' tops stay below 85 °C. Switch off and
   take the four resistors off before you go on.
4. Switch off, USB out, and bridge JP1 and JP2 to "BUS", on a 5 V bus only (see the README). With every
   isolated supply off, the I2C bus stays high (`SDA=1 SCL=1`), and `s` still finds the other devices on it.
   Without any, `scan: no answer at any address` is right. No other controller may use the bus meanwhile.
5. The low level of SCL and SDA while the bus is in use, here by `s`. The four channels pull each line up
   through 1.18 kΩ.
6. Switch the 12 V off and unplug USB before you solder or change anything on a channel, here and in the
   steps below. Modules fitted with pin 1 at the "PIN 1 SDA" mark and JP3 to JP6 bridged to one side each
   ("REG." for a probe on one cable): switch its supply on, and each answers at its address, with a value
   from the second or third line on. Probes in air or in a weak solution. On the EC module leave the VCC pad
   unsoldered for step 9: tape between the pad and the land, and 1 Ω (1 %) on short wires from the land to
   the pad. Trust no value before step 7 has shown `errors=0` for that module.
7. The low level of SDA and SCL on the isolated side, with each module fitted and an oscilloscope on its SDA
   and GND. The oscilloscope's ground joins that module to earth: do it with the probe out of the tank.
   - While the isolator pulls low (the address byte): 0.6 to 0.85 V by its datasheet. What counts is 1000
     reads of the module in a row without an error: `r`, and a few seconds later `errors=0` behind its
     address, as in `1000 reads: 0x65 errors=0`. Write the voltage down: above 0.8 V there is little margin.
   - While the module pulls SDA low (its acknowledge bit): below 0.5 V, or the isolator does not see it.
   - If the reads fail on a pH, ORP or DO module: change that channel's 20k (R3, R9, R15 or R21) to 22k
     (3.69 V) and repeat them. The isolator's low level does not change; the module's threshold should rise
     with its supply. The datasheet guarantees no 30 mA at this voltage; these modules need 8 mA or less in
     total.
   - If the reads fail on an EC module: take the 180k off, if one is fitted, and test again within the
     README's limit. If they still fail, do not use the module on this board, and open an issue. A higher
     supply would take the isolator past its 30 mA.
8. With the 12 V on: +5V while the modules start, one at a time and then, after `x`, all four together with
   `a`: it stays at 4.5 V or more.
9. Take the oscilloscope off first. Use a battery-powered meter. The EC module's supply current, before any
   strong solution, and again on a channel with the 180k: a millivoltmeter across the 1 Ω from step 6 (25 mV
   is 25 mA). An ammeter in place of the 1 Ω works too. Switch the channel off with `x` before you change it:
   with VCC open the module is fed through its I2C pins. Start with the probe in a weak solution, then go up
   in small steps. Stop at 25 mA: above that, the isolator can pass its 30 mA. VCC at the module stays at 3.0
   V or more. The meter shows only the average, not the peaks. Write down the strongest solution that stayed
   at or below 25 mA and the probe's K. That is the limit for this channel. Then take the resistor and the
   tape out and solder the VCC pad.
10. Each module in a calibration solution, alone and then with the other probes in the same tank. The EC
    module only up to the strength measured in step 9. The DO probe goes in air-saturated water instead:
    without a calibration only a change counts, between alone and with the other probes.
