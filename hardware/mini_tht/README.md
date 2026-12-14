# Mini through-hole adapter

Open `ttl2dvi_tht.kicad_pro` in KiCad. This variant starts from the [Rev A through-hole design](../tht/revA/).

The schematic uses one 74LVC245AN (DIP-20). VCC and DIR connect to 3.3 V, and /OE connects to ground. HSYNC and VSYNC pass through U1 to R8 and R3 respectively. JP1–JP4, U2 and C2 are omitted.

J3 is the only video input. It uses a vertical 2×5 IDC header with 2.54 mm pitch. Direct connection requires a mating socket with the same pinout. For a DE-9 computer port, use an adapter or cable wired pin 1 to pin 1 through pin 9 to pin 9. Leave IDC pin 10 unconnected.

**Layout pending.** The PCB is still a copy of Rev A. Update it from the schematic and check routing before fabrication.
