# Docs

## parts dump

- Molex edge mount horizontal SMA connector: 73251-1153
  - https://www.mouser.com/ProductDetail/Molex/73251-1153?qs=vxeUf0TWHS0zlj4xWb5GCw%3D%3D
  - recommended PCB thickness: 1.60mm
- module enable
  - N-channel MOSFET 2N7002: https://www.onsemi.com/pub/Collateral/NDS7002A-D.PDF

## Engineering Notepad

Carrier for the Atlas OEM sensor boards for potential of hydrogen (pH), dissolved oxygen (DO), electrical conductivity (EC), and oxidation reduction potential (ORP).

This design builds off of:

- [github.com/skullbox305/Atlas-Scientific-pH-OEM-ADM3260](https://github.com/skullbox305/Atlas-Scientific-pH-OEM-ADM3260).
- Eagle PCB Design for Atlas Scientific OEM pH and ORP Sensors. Noise Isolation with ADM3260
  ![](ADM3260_Breakout.png)

### Schematic Overview

The schematic contains several key components and sections:

1. **I2C Isolation (U2, U4, U6, U8 - ADM3260)**

   - **Purpose**: The ADM3260 is a signal and power isolated I2C digital isolator with a voltage regulator.
   - **Connections**:
     - **Primary Side (SCL2, SDA2)**: These lines connect to the I2C bus of the non-isolated side.
     - **Secondary Side (SCL1, SDA1)**: These lines connect to the isolated I2C bus.
     - **Power**: The chip is powered from +5V on the primary side, always on, and makes 3.9 V (ISOx_3V3) on the secondary side. Decoupling follows Atlas Scientific's circuit: 10 µF at the input, two 10 µF and two 100 nF at the output.

2. **Module Enable (Q2, Q5, Q8, Q11)**

   - **Purpose**: Turns the isolated supply on and off through the ADM3260's PDIS pin.
   - **Connections**:
     - **EN**: High turns Q2 on, which pulls PDIS low and starts the supply. R31 holds PDIS at +5V otherwise.

3. **Analog Sensor (U3, U5, U7, U9)**
   - **Purpose**: This interfaces with an Atlas Scientific OEM module sensor.
   - **Connections**:
     - **SDA, SCL**: Connected to the isolated I2C bus.
     - **VCC, GND**: Power connections.
     - **PRB, PRBGND**: Probe connections, pins 4 and 5. Pin 5 is open until JP3 to JP6 are bridged (see the repository's README).

### Layer Arrangement

The arrangement of layers is crucial for signal integrity, power distribution, and minimizing noise:

1. **Top Layer (Signal Layer)**:

   - Contains components and critical signal traces.
   - Provides easy access for soldering and modifications.

2. **Inner Layers (Power and Ground Planes)**:

   | Layer | Main side | Each module's isolated side |
   | --- | --- | --- |
   | In1.Cu | +5V | its own ground (ISOx_GND) |
   | In2.Cu | GND | its own 3.9 V supply (ISOx_3V3) |

   Under the jacks, both inner layers carry the outer contacts (REF_1 and REF_2) instead.

3. **Bottom Layer (Signal Layer)**:
   - Used for additional routing if the top layer is congested.
   - Can also contain components, though it’s often less populated than the top layer.

### Key Clarifications

- **I2C Isolation**: The ADM3260 ensures that the I2C bus on the primary side is electrically isolated from the secondary side. This prevents noise and interference from affecting sensitive analog measurements.
- **Module Enable**: PDIS lets the isolated section be powered down independently, reducing power consumption when the sensor is not in use.
- **Ground and Power Planes**: The use of dedicated ground and power planes reduces noise and provides a stable reference for all signals, improving overall performance and reliability.
