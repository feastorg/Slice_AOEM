---
title: "Testing"
description: "Test procedures and results."
---

# Testing

Nothing has been measured: the board is not built. On the first board, check in this order:

1. No module fitted, 12 V on: +5V is present, and each isolated supply is off.
2. D8 to D11 HIGH, one at a time: about 3.9 V on that module's supply, and nothing on the others.
3. With every isolated supply off, the I2C bus stays high and other devices on it still answer.
4. JP1 and JP2 on "BUS": the low level of SCL and SDA. The four channels pull each line up through 1.18 kΩ.
5. Modules fitted with pin 1 at the "PIN 1 SDA" mark and JP3 to JP6 bridged: each answers at its address.
6. +5V while the modules start, one at a time and then all four together.
7. Each module in a calibration solution, alone and then with the other probes in the same tank.
