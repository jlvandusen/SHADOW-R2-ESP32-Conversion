# SHADOW ESP32 carrier: assembly and test kit

JLCPCB fits every SMD part except D4. Everything else is hand-soldered: D4 (0805 LED), the pin headers, the DevKit
sockets, the JST-XH headers, the screw terminals, C1, C4 and the TRACO regulator. This folder has what you need to
build and test a batch of boards:

| File | What it is |
|---|---|
| `assembly_checklist.html` | One page per batch, works offline: one section per soldering step with its placement map, part list, polarity notes and a tick box per board (ticks are kept in the browser). Open it on the bench laptop. |
| `img/stepNN_*.png` | The same placement maps as PNGs, for printing. |
| `digikey_cart_10boards.csv` | Digi-Key cart for the hand-soldered parts of 10 boards plus about 10 % spares. |
| `../selftest/CarrierSelfTest/` | Self-test sketch: serial menu that checks every block of the board, PASS/FAIL per test. |

Generators (re-run them after any board change):

```powershell
& "C:\Program Files\KiCad\10.0\bin\python.exe" tools\pcb\assembly_maps.py   # maps + checklist (needs pcbnew, Pillow)
python tools\pcb\digikey_cart.py --boards 10                                  # cart CSV
```

`assembly_maps.py` stops with an error if the hand-soldered parts in `boards.py` and its step list disagree.

## Ordering

1. Digi-Key: BOM Manager > Upload a list > `digikey_cart_10boards.csv`. The columns map themselves (Manufacturer
   Part Number, Manufacturer, Quantity, Customer Reference). Accept the cut-tape quantities it offers.

   | MPN | Part | Per board | 10 boards + spares |
   |---|---|---|---|
   | TSR 1-2450 | TRACO 5 V 1 A regulator (U1) | 1 | 11 |
   | EEU-FR1H101 | 100 uF 50 V electrolytic (C1) | 1 | 11 |
   | EEU-FR1C101 | 100 uF 16 V electrolytic (C4) | 1 | 11 |
   | 1715721 | Phoenix MKDS 1,5/2-5,08 (J1, J18) | 2 | 22 |
   | 1715734 | Phoenix MKDS 1,5/3-5,08 (J2) | 1 | 11 |
   | B3B-XH-A | JST-XH 3-pin vertical (J3, J5, J12) | 3 | 33 |
   | B2B-XH-A | JST-XH 2-pin vertical (J4, J6, J7) | 3 | 33 |
   | LTST-C171GKT | Green LED 0805 (D4) | 1 | 15 |
   | PPTC191LFBN-RC | 1x19 female socket, 2.54 mm (DevKit) | 2 | 22 |
   | PRPC040SAAN-RC | 1x40 male breakaway header (39 pins used) | 1 | 11 |
   | SPC02SYAN | Jumper shunt (JP1, JP2) | 2 | 22 |

   If PPTC191LFBN-RC is out of stock, PPTC201LFBN-RC (1x20) cut down to 19 works; cut through the 20th contact, not
   between pins.
2. Cable side (not in the cart):
   - JST-XH housings: XHP-2 (JST) for J4/J6/J7 and XHP-3 for J3/J5/J12, crimps SXH-001T-P0.6 (26-28 AWG) or
     SXH-002T-P0.6 (22-26 AWG). A proper XH crimper is needed for these.
   - Easier: a pre-crimped JST-XH pigtail kit, 2-pin and 3-pin, 2.54 mm pitch:
     [Amazon search "JST XH 2.54 pre-crimped pigtail kit"](https://www.amazon.com/s?k=JST+XH+2.54mm+pre-crimped+pigtail+kit+2+pin+3+pin).
     Check the pitch says 2.5/2.54 mm XH (not PH 2.0 mm or SH 1.0 mm).
   - Female-female dupont leads for the header alternatives, a USB-RS485 dongle (FTDI or CH340 based) for the
     optional RS485 test.

## Tools for the bench

Temperature-controlled iron (330-350 C for the headers, 370 C for the terminals and TRACO ground pins), 0.5-0.8 mm
flux-core solder, flux pen, fine tweezers, flush cutters, a loupe, isopropyl alcohol and a brush, a multimeter, a
bench supply with current limit, and a piece of foam or a header jig to hold parts flush when the board is flipped.

## Batch rule

Do each step on **all ten boards** before starting the next. Same part, same orientation, same iron setting ten times
in a row is faster and you notice the odd one out. Tick each board in `assembly_checklist.html` as you go. Number the
boards (silver marker on the bottom side, 1-10) before you start so the ticks and the self-test results match.

## Soldering order (lowest first)

The placement map for each step is in the checklist (and `img/`). Red circles mark pin 1 or polarity.

| Step | Parts | Notes |
|---|---|---|
| 0 | Inspect JLC SMD | Under a loupe: no bridges on U3 (SOIC-14) and U4 (SOIC-8), pin-1 dots at the top-left; D1/D2 bands on the left; every 0805 flat on both pads. |
| 1 | **D4** green LED, 0805 | **Cathode to the LEFT pad** (pad 1, towards R12). Confirm the cathode end with the meter's diode test before placing (the LED glows with the red probe on the anode). Tin the left pad, slide the LED in, tack, solder the right pad, re-flow the left. |
| 2 | Male headers | Break one 40-pin strip into J9 8, J11 5, J8 4, J10 4, J15 3, JP1 3 and 2 each for J13, J14, J16, J17, J19, JP2. Solder one pin, square the header up, then the rest. Fit the shunts now: **JP1 on 2-3** (needed by the loopback test), JP2 parked on one pin (termination off). |
| 3 | U2 DevKit sockets (2x 1x19) | Plug both sockets onto a DevKit, drop it into the board, tack the four corner pins with the DevKit fitted so the rows sit exactly 25.4 mm apart. Pull the DevKit out and solder the remaining pins. |
| 4 | JST-XH: J3, J5, J12 (3-pin), J4, J6, J7 (2-pin) | Housing square on its silkscreen outline, pin 1 on the left on all six, the slotted wall towards the board edge as drawn. Tape the row and solder in one pass. |
| 5 | Screw terminals: J1, J18 (2-way), J2 (3-way) | Wire entries face out over the edge. **J1 and J18: + is the LOWER screw** (pin 1, by the small triangle); the "7-30V +" and "5V OUT" text above them is only a label. **J2: A on the right, GND on the left** (the block is turned 180 degrees); J12 above it runs the other way (A on the left). The terminal ground pins sit in planes: use the hotter tip and give each pin 3-4 s. |
| 6 | Electrolytics C1, C4 | **C1 = 100 uF 50 V (8 mm)** on the input side, **C4 = 100 uF 16 V (6.3 mm)** on the 5 V side; do not swap them. **Long lead (+) in the LEFT, square pad; the stripe faces RIGHT.** |
| 7 | U1 TRACO TSR 1-2450, last | **Pin 1 (VIN) in the LEFT, square pad**; pin 1 is marked on the printed face. Body over the silkscreen outline. Solder the middle pin, check it stands straight, then the outer pins. |

After step 7: clean the flux off with IPA, look over the bottom side for bridges between header pins and for
unsoldered pins (hold the board against a light).

## Bring-up, no ESP32 fitted

Map: checklist step 8. Do this on every board before a DevKit goes near it.

1. **Ohms first, supply off:** J1 + (lower screw) to GND (upper screw), and J18 + to GND. A reading that climbs
   as the capacitors charge is normal; a steady reading near 0 Ohm is a bridge: find it before powering.
2. Bench supply set to **12 V, current limit 100 mA**, off. Connect to J1: **+ to the lower screw**.
3. Switch on. **D4 lights.** The supply stays in constant-voltage mode. Note the **idle current**: expect roughly
   5-15 mA at 12 V (TRACO no-load current, D4 at about 3 mA, U3 quiescent; U4 is unpowered without the DevKit because
   it runs from the DevKit's 3.3 V). Write it down per board; boards should agree within a few mA.
4. Meter **J18** (+ lower screw, - upper) or J19: **4.9-5.1 V**.
5. Optional reverse-polarity check (still at 100 mA limit): swap the leads at J1. D1 blocks; D4 stays dark and the
   current is near zero. Put the leads back.

| Symptom | Likely cause |
|---|---|
| Supply goes into current limit, D4 dark | C1 or C4 reversed, TRACO in backwards, solder bridge on a terminal or header, D2 shorted |
| Current normal, D4 dark, 5 V present | D4 reversed (cathode must be on the left pad) or not soldered; R12 |
| D4 dark, no 5 V, almost no current | F1 open, D1 reversed/open, TRACO pin not soldered, supply on J1 the wrong way round |
| 5 V present but low (4.5 V) under 100 mA limit | A load on 5 V: bridge on U3, J9 pin 8, J19 |
| Idle current 30-50 mA, nothing hot | U3 damaged or a partial short on +5 V; feel for a warm part (U3, C4) |

## Self-test with the ESP32

1. Power off. Insert the DevKit: **antenna end to the top edge** (pin 1, 3V3, square pad), USB socket pointing down
   to the "ESP32 USB" label. Check no pin is folded under.
2. Power from J1 at 12 V with the current limit raised to 300 mA, and plug the DevKit's USB in for the serial link
   (the DevKit's Schottky diode stops the carrier's 5 V feeding back into the PC). Test with J1 powered: on USB alone
   the 5 V rail is the USB supply less the diode drop and test (b) reads low.
3. Build and flash (Arduino IDE: board "ESP32 Dev Module", or arduino-cli; keep the build folder out of the repo):

   ```powershell
   arduino-cli compile --fqbn esp32:esp32:esp32 --build-path $env:TEMP\carrier_selftest_build hardware\selftest\CarrierSelfTest
   arduino-cli upload  --fqbn esp32:esp32:esp32 --build-path $env:TEMP\carrier_selftest_build -p COM5 hardware\selftest\CarrierSelfTest
   arduino-cli monitor -p COM5 -c baudrate=115200
   ```

   The DevKit needs to be flashed only once for the whole batch: move the same DevKit from board to board, press its
   EN button after inserting it, and press **x** to clear the results for the next board.
4. Press **r** to run every test in order, or a letter for one test. Answer the prompts with **y** (pass), **n**
   (fail) or **s** (skip). Map of the probe points: checklist step 9.

| Key | Test | Set-up and expected result |
|---|---|---|
| a | Chip info | Automatic: model, revision, flash size (4 MB or more = PASS), MAC. |
| b | 5 V buffered outputs | One at a time, each toggles every second: GPIO26 -> **J6 pin 1** (dome), GPIO27 -> **J7 pin 1** (body), GPIO22 -> **J3 pins 1+2** (Sabertooth/SyRen bus), GPIO25 -> **J4 pin 1** (SyRen alone). Meter to GND swings 0 V <-> 4.8-5.1 V. The dupont twins J16, J17, J13, J14 pin 1 show the same. |
| c | Coin LEDs | GPIO2, 4, 32 blink J8 pins 1, 2, 3 (330R on board, pin 4 GND). LED fitted: blinks; meter open circuit: 0 <-> 3.3 V. |
| d | UART loopback | **JP1 on 2-3** and a shunt across **J15 pins 2-3** (or a wire from J5 pin 2 to J5 pin 3). Sends 4 strings at 9600 and 115200 on GPIO22, reads them on GPIO21 through R5, the link, R6 and JP1. Automatic PASS when all 8 match. |
| e | RS485 | DE/RE are tied, so the chip cannot hear itself; the test uses a meter on **J2 A (lowest screw) to B**: DE high + DI high = +1.5..+3.3 V; DE high + DI low = -1.5..-3.3 V; DE low = about 0 V with JP2 fitted. Optional part 2 with a USB-RS485 dongle (PC terminal 115200 8N1, A-A, B-B, GND-GND, **JP1 moved to 1-2**): the board sends "SHADOW carrier RS485 says hello 0123456789" with DE high, then listens 15 s with DE low and prints what you type. Put JP1 back on 2-3 after. |
| f | I2C scan | SDA GPIO13, SCL GPIO14 on J10. First checks neither line is stuck low, then scans. The carrier has no pull-ups: attach a breakout that has them. No module attached = SKIP. |
| g | Summary | Table of PASS / FAIL / SKIP for the board. Photograph or copy it into your batch log with the board number and MAC. |

## When a test fails

| Test | Failure | Check, in this order |
|---|---|---|
| a | No serial output at all | DevKit orientation; USB cable is data-capable; COM port; press EN. Flash size under 4 MB: odd DevKit, use another. |
| a | Boot loop / brown-out messages | 5 V rail sagging: measure J18 with the DevKit fitted; TRACO pins; C4. |
| b | One output stuck at 0 V | Socket pin for that GPIO (IO26/27/22/25) not soldered; U3 pin for that channel (1A/2A/3A/4A input, 1Y..4Y output) bridged or open; R1-R4 open; connector pin 1 not soldered. |
| b | Stuck at 5 V or at 3.3 V | U3 output bridged to its neighbour or to VCC (pin 14). 3.3 V: U3 has no 5 V on pin 14. |
| b | Two outputs move together | Bridge between neighbouring U3 pins or neighbouring socket pins (IO25/IO26/IO27 are adjacent on the DevKit's left row). |
| b | Only ~2.5 V | Meter on the wrong pin, or U3 is a 74HC125 instead of 74AHCT125 (HC with 3.3 V inputs on a 5 V supply is marginal). |
| c | One LED dead | R9/R10/R11 open, J8 pin, LED reversed on the harness. GPIO2 also drives the DevKit's blue LED on some boards: that one blinking too is normal. |
| d | Nothing received | JP1 not on 2-3; J15/J5 link missing; R5 or R6 open; IO21/IO22 socket pins. |
| d | Garbled at 115200 only | Wrong resistor values at R5/R6 (both should be 100R / 1k), flux residue on J5/J15: clean with IPA. |
| e | A-B stays ~0 V with DE high | GPIO33 socket pin; U4 pins 2/3; U4 has no 3.3 V (pin 8; the 3.3 V comes from the DevKit); A/B pins of U4 or D3 bridged to GND. |
| e | A-B ~0 V with DE low but correct with DE high | Fine: that is the receive state. Without JP2 the bus floats; any reading is acceptable. |
| e | Dongle sees nothing / garbage | A and B swapped (J2: A is the lowest screw, marked A); dongle baud; JP1 must be on 1-2 for the receive half. Garbage on every message start is a missing common GND. |
| f | "line stuck LOW" | Bridge on J10 pins 3/4 to GND; faulty module. |
| f | No device with a module attached | SDA/SCL swapped (J10: 3V3, GND, SDA, SCL), module without pull-ups. |
| any | Board fails after rework | Re-run from (a); a hot iron near the sockets can lift a pad: check continuity socket pin -> track. |

Boards that fail go in a separate tray with a note of the failing test, and get reworked after the good ones are
done.
