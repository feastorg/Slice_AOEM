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
   between the pad and the land, and a wire from each to an ammeter.
7. The low level of SDA and SCL on the isolated side, with each module fitted and an oscilloscope on its
   SDA and GND. The oscilloscope's ground joins that module to earth: do it with the probe out of the tank.
   - While the isolator pulls low (the address byte): about 0.6 V. Good is 0.8 V or less, and 1000 reads of
     the module in a row without an error.
   - While the module pulls SDA low (its acknowledge bit): below 0.5 V, or the isolator does not see it.
   - If the first is not good on a pH or ORP module: change that channel's 20k (R3, R9, R15 or R21) to 22k.
     It then gives 3.69 V.
   - If it is not good on an EC module: take the 180k off, if one is fitted, and test again within the README's
     limit. If it still fails, do not use the module on this board, and open an issue.
     A higher supply would take the isolator past its 30 mA.
8. +5V while the modules start, one at a time and then all four together.
9. The EC module's supply current, before any strong solution: the ammeter in its VCC line, the probe first
   in a weak solution, then in stronger ones. Stop at 25 mA: above that, the isolator can pass its 30 mA.
   An ammeter shows only the average, not the peaks. Write down the strongest solution reached and the
   probe's K. That is the limit for this channel. Then take the tape out and solder the VCC pad.
10. Each module in a calibration solution, alone and then with the other probes in the same tank. The EC
    module only up to the strength measured in step 9.
