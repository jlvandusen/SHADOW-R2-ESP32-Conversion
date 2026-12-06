# SHADOW ESP32 carrier: board revisions

## v1.1 (branch `feature/carrier-v1.1`, not ordered yet)

Placement and silkscreen changes only. The schematic, nets, parts list (`BOM_JLC.csv`) and the SMD positions are the
same as v1, so the JLC part choices carry over unchanged.

| Change | v1 | v1.1 | Why |
|---|---|---|---|
| **J2** RS485 screw terminal | Bottom left (18, 92), rotated 180° | **Right edge (113.5, 79), rotated 90°**, below J11 | On v1 its wire openings faced into the board, 3 mm from J12, and sat in the ESP32 USB plug's path. On v1.1 the openings face the board edge, like J1 and J18. |
| **J12** RS485 JST-XH | Bottom left (18, 80), above J2 | **Beside J2 (101.5, 73), rotated 90°**, pin 1 (A) lowest like J2 | Moved out of the USB plug's path and kept next to J2. |
| Polarity silkscreen | "7-30V +" printed beside the GND screw | **"+" and "−" beside each screw** on J1 and J18, and **A, B, G** beside J2 | On v1 it was easy to wire J1 or J18 backwards. |
| Labels | "RS485 A B GND" at the bottom left | "RS485" above J2, "485" above J12 | They follow the connectors. |
| Title | carrier v1 | carrier v1.1 | |

Unchanged: the 120 × 100 mm outline, the mounting holes, every SMD part, the DevKit sockets, J1, J3–J11 and J13–J19.
The board was autorouted again (504 segments and vias, 6 stitch vias). It has no unconnected nets and no DRC errors.
The only warnings are the silkscreen ones v1 already had: reference text overlapping on R1–R4 and R9–R11, the H1 and
H2 references near the edge, and the J8 reference near a J9 pad.

The tray was updated to match: the RS485 cable notch and the "485" label moved from the bottom comb to the right comb.
The ESP32 USB plug zone is clear of all parts, and every build check passes.

### Ordering v1.1 at JLCPCB
Upload `SHADOW-ESP32-CARRIER-gerbers.zip`, `jlcpcb/BOM_JLC.csv` and `jlcpcb/CPL_JLC.csv` from this branch, using the
same settings as the v1 order:
- Green, 1.6 mm, lead-free HASL, Economic PCBA, top side.
- The CPL already has U3 and U4 at 270° and D3 at 180°. Still check pin 1 in the placement preview.
- D4 is still hand-soldered.

## v1 (tag `carrier-v1`, ordered 2026-12-05: 10 PCBs, 10 assembled)

The first board. Its placement traps and workarounds are in [../WHEN_BOARDS_ARRIVE.md](../WHEN_BOARDS_ARRIVE.md).
