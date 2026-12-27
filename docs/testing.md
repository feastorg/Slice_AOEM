---
title: "Testing"
description: "Test procedures and results."
---

# Testing

Nothing has been measured: the board is not built. On the first board, check in this order:

1. No module fitted, 12 V on: +5V is present, and each isolated supply is off.
2. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12 V on, with an
   oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on first.
3. This step and the later ones need a small test sketch: there is no firmware yet. It drives D8 to D11 and
   leaves D2 to D5 alone (see the README). D8 to D11 HIGH, one at a time: 3.4 to 3.6 V on that module's
   supply, and nothing on the others. Then with 150 Ω (0.25 W) from VCC to GND of the module's land (pads P3
   and P8), about 23 mA: still 3.3 V or more. Do not go lower than 150 Ω: the isolator's own current comes
   on top, and 30 mA is its limit. Leave all four loaded for 30 minutes, in the case if there is one: the
   isolators' tops stay below 85 °C. Switch off and take the four resistors off before you go on.
4. Switch off and bridge JP1 and JP2 to "BUS", on a 5 V bus only (see the README). With every isolated
   supply off, the I2C bus stays high and other devices on it still answer.
5. The low level of SCL and SDA while the bus is in use. The four channels pull each line up through 1.18
   kΩ.
6. Switch the 12 V off and unplug USB before you solder or change anything on a channel, here and in the
   steps below. Modules fitted with pin 1 at the "PIN 1 SDA" mark and JP3 to JP6 bridged to one side each
   ("REG." for a probe on one cable): each answers at its address. Probes in air or in a weak solution. On
   the EC module leave the VCC pad unsoldered for step 9: tape between the pad and the land, and 1 Ω (1 %)
   on short wires from the land to the pad.
7. The low level of SDA and SCL on the isolated side, with each module fitted and an oscilloscope on its SDA
   and GND. The oscilloscope's ground joins that module to earth: do it with the probe out of the tank.
   - While the isolator pulls low (the address byte): 0.6 to 0.85 V by its datasheet. What counts is 1000
     reads of the module in a row without an error. Write the voltage down: above 0.8 V there is little
     margin.
   - While the module pulls SDA low (its acknowledge bit): below 0.5 V, or the isolator does not see it.
   - If the reads fail on a pH or ORP module: change that channel's 20k (R3, R9, R15 or R21) to 22k (3.69 V)
     and repeat them. The isolator's low level does not change; the module's threshold should rise with its
     supply. The datasheet guarantees no 30 mA at this voltage; a pH or ORP module needs about 8 mA in
     total.
   - If the reads fail on an EC module: take the 180k off, if one is fitted, and test again within the
     README's limit. If they still fail, do not use the module on this board, and open an issue. A higher
     supply would take the isolator past its 30 mA.
8. +5V while the modules start, one at a time and then all four together: it stays at 4.5 V or more.
9. Take the oscilloscope off first. Use a battery-powered meter. The EC module's supply current, before any
   strong solution, and again on a channel with the 180k: a millivoltmeter across the 1 Ω from step 6 (25 mV
   is 25 mA). An ammeter in place of the 1 Ω works too. Switch the channel off before you change it: with
   VCC open the module is fed through its I2C pins. Start with the probe in a weak solution, then go up in
   small steps. Stop at 25 mA: above that, the isolator can pass its 30 mA. VCC at the module stays at 3.0 V
   or more. The meter shows only the average, not the peaks. Write down the strongest solution that stayed
   at or below 25 mA and the probe's K. That is the limit for this channel. Then take the resistor and the
   tape out and solder the VCC pad.
10. Each module in a calibration solution, alone and then with the other probes in the same tank. The EC
    module only up to the strength measured in step 9.
