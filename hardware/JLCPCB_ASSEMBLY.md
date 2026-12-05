# Ordering the carrier board assembled (JLCPCB PCBA)

JLCPCB fits the 23 small surface-mount parts:
- the 74AHCT125 and MAX3485 chips;
- the SM712 RS485 protection;
- the SS34 and SMBJ33A diodes;
- the PTC fuse;
- the 0805 and 1206 resistors, capacitors and LED.

You solder the through-hole parts yourself: the TRACO regulator, the two electrolytics, the screw terminals, the
JST-XH connectors, the pin headers and the DevKit sockets. They are all large and easy to solder. JLC can fit them
too (see step 7), but it costs more.

## Files

All files are in `hardware/pcb/SHADOW-ESP32-CARRIER/`:

| File | Use |
|---|---|
| `SHADOW-ESP32-CARRIER-gerbers.zip` | The board itself (Gerbers and drill file) |
| `jlcpcb/BOM_JLC.csv` | The assembly BOM. The Comment column holds each part's MPN, and the LCSC column is left blank. |
| `jlcpcb/CPL_JLC.csv` | Pick-and-place positions and rotations |

Regenerate the BOM and CPL with `python tools/pcb/jlc_files.py`. Add `--tht` to include the through-hole parts as
well.

## Steps

1. Go to [jlcpcb.com](https://jlcpcb.com/) → **Order now** and upload `SHADOW-ESP32-CARRIER-gerbers.zip`. Check that
   the size reads **120 × 100 mm** and **2 layers**.
2. Set the board options so **Economic** PCBA stays selectable. Economic only allows certain combinations, and a
   different colour or finish greys it out:
   - FR-4, 2 layers, **1.6 mm**, standard stack-up (no impedance control);
   - colour **Green** (Black also works with HASL);
   - **HASL** (lead-free or leaded) or ENIG;
   - delivery **Single PCB**, not a V-cut panel; **no** gold fingers, castellated holes or edge plating;
   - quantity 5 (Economic allows 2–50).
   Blue and Purple need at least 5 boards and HASL. Red and White need leaded HASL. If Economic is still greyed out,
   go back to Green, 1.6 mm, lead-free HASL, Single PCB.
3. Turn on **PCB Assembly**:
   - **Top side**
   - **Economic** (standard) PCBA
   - assembly quantity 2–5
   - "Confirm parts placement": **yes**
4. Upload `BOM_JLC.csv` and `CPL_JLC.csv`. On the BOM page, JLC searches its catalog for each line:
   - Check that every match has the right **package** (0805, 1206, SOIC-14, SOIC-8, SOT-23, SMA, SMB, 1812) and
     the right value or voltage.
   - **Basic** parts have no setup fee. **Extended** parts cost about $3 each to set up; the chips, fuse, TVS and
     SM712 will likely be Extended.
   - If the MAX3485ESA+ is out of stock, choose the **SP3485EN-L/TR** (same pinout) or another 3.3 V SOIC-8 RS485
     chip with the same pin order. If the 1812L075/33MR is out, any 1812 PTC with about 0.75 A hold and ≥30 V works.
   - Write the matched LCSC numbers into the CSV so a re-order matches the same way.
5. On the **placement preview**, check that each chip's pin-1 dot matches the silkscreen dot. Check the diode
   cathode bands too:
   - D1 and D2: the band toward the regulator side (the `K` pad).
   - D4: the green LED.
   KiCad and JLC sometimes disagree by 90° or 180° on SOIC, SOT-23 and diode rotations. Correct any part that is
   off in the preview; that's what "confirm placement" is for.
6. Order. Expect roughly $30–50 for 5 bare boards with 2 assembled, plus shipping. Extended-part fees are most of
   the assembly cost.
7. Optional: to have the through-hole parts fitted too, regenerate with `--tht` and choose **Standard** PCBA with
   through-hole assembly. JLC stocks the JST-XH and pin headers. The TRACO TSR 1-2450 may need to be a consigned
   part. Hand-soldering these parts is quicker and cheaper.

## When the boards arrive

Continue with the assembly and power-up checks in the SHADOW ESP32 guide (`hardware/docs/shadow_esp32_guide.html`):
the through-hole parts first, then **5 V and 3V3 checked before the ESP32 goes in its socket**.
