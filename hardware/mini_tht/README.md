# Mini through-hole adapter

Power the RP2350-PiZero through its USB-C port. The adapter uses the module’s 3.3 V output on J1 pins 1 and 17. The 5 V pins (2 and 4) are unused. The mini schematic omits the external power connector J6 and diode D2.

Open `ttl2dvi_tht.kicad_pro` in KiCad. This variant starts from the [Rev A through-hole design](../tht/revA/).

The schematic uses one 74LVC245AN (DIP-20). VCC and DIR connect to 3.3 V, and /OE connects to ground. U1 pins 18 through 11 drive GPIO20 through GPIO27 directly. Keep these GPIOs configured as inputs.

The IR receiver U3 connects to GPIO6. R9 (100 Ω) and C4 (100 nF) filter its supply. R9 is the only resistor. The debug headers and IR activity LED are omitted.

J3 is the only video input. It uses a vertical 2×5 IDC header with 2.54 mm pitch. Direct connection requires a mating socket with the same pinout. For a DE-9 computer port, use an adapter or cable wired pin 1 to pin 1 through pin 9 to pin 9. Leave IDC pin 10 unconnected.

This is protype candidate, please wait for board physical tests.
