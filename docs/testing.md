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
   Then with 130 Ω (0.25 W) from VCC to GND of the module's land (pads P3 and P8), about 27 mA: still 3.3 V or more.
   Leave all four loaded for 30 minutes, in the case if there is one: the isolators' tops stay below
   85 °C.
4. With every isolated supply off, the I2C bus stays high and other devices on it still answer.
5. JP1 and JP2 on "BUS": the low level of SCL and SDA. The four channels pull each line up through 1.18 kΩ.
6. The low level of SDA and SCL on the isolated side: 0.9 V at most from the isolator, and below
   0.5 V when the module pulls SDA low (its acknowledge bit).
7. Modules fitted with pin 1 at the "PIN 1 SDA" mark and JP3 to JP6 bridged: each answers at its address.
8. +5V while the modules start, one at a time and then all four together.
9. Each module in a calibration solution, alone and then with the other probes in the same tank.
10. The EC module's supply current in its strongest solution, with an ammeter in its VCC line: 25.6 mA
    or less. Above that, the isolator can pass its 30 mA.
