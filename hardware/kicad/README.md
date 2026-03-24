# AlcoLock Hardware Design

KiCad schematic and PCB files for the AlcoLock system.

## Files to create in KiCad

### Main Unit PCB
- ESP32-S3 N16R8 module footprint
- 2.8" TFT display header (14-pin)
- MQ-3 sensor header (4-pin: VCC, GND, AOUT, DOUT)
- Buzzer pad
- Power input (USB-C or barrel jack)
- SPI header for display + touch

### Engine ECU Simulator PCB
- ESP32 WROOM module footprint
- IRLZ44N MOSFET (TO-220)
- 10kΩ gate pull-down resistor
- 1N4007 flyback diode
- Motor screw terminal (2-pin)
- Power screw terminal (2-pin: 5V, GND)

## Generating Gerber files

In KiCad PCB editor:
1. File → Plot → Select Gerber format
2. Include: F.Cu, B.Cu, F.SilkS, B.SilkS, F.Mask, B.Mask, Edge.Cuts
3. Generate drill file separately (Excellon format)
4. Zip all files → upload to JLCPCB/PCBWay
