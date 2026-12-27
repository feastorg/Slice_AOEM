---
title: "Testing"
description: "Test procedures and results."
---

# Testing

Nothing has been measured: the board is not built. On the first board, check in this order:

1. No module fitted, 12 V on: +5V is present, and each isolated supply is off.
2. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12 V on,
   with an oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on
   first.
3. D8 to D11 HIGH, one at a time: 3.4 to 3.6 V on that module's supply, and nothing on the others.
   Then with 150 Ω (0.25 W) from VCC to GND of the module's land (pads P3 and P8), about 23 mA: still 3.3 V
   or more. Do not go lower than 150 Ω: the isolator's own current comes on top, and 30 mA is its limit.
   Leave all four loaded for 30 minutes, in the case if there is one: the isolators' tops stay below
   85 °C.
4. With every isolated supply off, the I2C bus stays high and other devices on it still answer.
5. JP1 and JP2 on "BUS": the low level of SCL and SDA. The four channels pull each line up through 1.18 kΩ.
6. Modules fitted with pin 1 at the "PIN 1 SDA" mark and JP3 to JP6 bridged: each answers at its address.
   Probes in air or in a weak solution. On the EC module leave the VCC pad unsoldered for step 9: tape
   between the pad and the land, and 1 Ω (1 %) on short wires from the land to the pad.
7. The low level of SDA and SCL on the isolated side, with each module fitted and an oscilloscope on its
   SDA and GND. The oscilloscope's ground joins that module to earth: do it with the probe out of the tank.
   - While the isolator pulls low (the address byte): 0.6 to 0.85 V by its datasheet. What counts is 1000
     reads of the module in a row without an error. Write the voltage down: above 0.8 V there is little
     margin. There is no firmware yet, so the reads need a small test sketch.
   - While the module pulls SDA low (its acknowledge bit): below 0.5 V, or the isolator does not see it.
   - If the reads fail on a pH or ORP module: change that channel's 20k (R3, R9, R15 or R21) to 22k (3.69 V)
     and repeat them. The isolator's low level does not change; the module's threshold should rise with its
     supply. The datasheet guarantees no 30 mA at this voltage; a pH or ORP module needs about 8 mA in total.
   - If the reads fail on an EC module: take the 180k off, if one is fitted, and test again within the README's
     limit. If they still fail, do not use the module on this board, and open an issue.
     A higher supply would take the isolator past its 30 mA.
8. +5V while the modules start, one at a time and then all four together.
9. The EC module's supply current, before any strong solution, and again on a channel with the 180k: a
   millivoltmeter across the 1 Ω from step 6 (25 mV is 25 mA). An ammeter in place of the 1 Ω works too.
   Start with the probe in a weak solution, then go to stronger ones. Stop at 25 mA: above that, the
   isolator can pass its 30 mA. VCC at the module stays at 3.0 V or more. The meter shows only the average,
   not the peaks. Write down the strongest solution reached and the probe's K. That is the limit for this
   channel. Then take the resistor and the tape out and solder the VCC pad.
10. Each module in a calibration solution, alone and then with the other probes in the same tank. The EC
    module only up to the strength measured in step 9.
