# SHADOW ESP32 carrier v1: bill of materials

One board: 120 × 100 mm, 2 layers. The KiCad project is in `hardware/pcb/SHADOW-ESP32-CARRIER/`, generated from
`tools/pcb/boards.py`.

Links are store searches on the manufacturer part number (MPN). Equivalent parts with the same package and pinout are
fine. Prices are rough single-quantity figures from December 2026.

## PCB

| Item | Spec | Qty | Where |
|---|---|---|---|
| Bare PCB | 120 × 100 mm, 2-layer, 1.6 mm, 1 oz, HASL | 5 (minimum order) | [JLCPCB](https://jlcpcb.com/): upload `hardware/pcb/SHADOW-ESP32-CARRIER/SHADOW-ESP32-CARRIER-gerbers.zip` |

## Parts on the board

| Ref | Part | MPN (example) | Package | Qty | Approx. | Where |
|---|---|---|---|---|---|---|
| U1 | 5 V switching regulator, 1 A, 6.5–36 V in (pin-compatible with a 7805) | TRACO TSR 1-2450 | SIP-3 | 1 | $7 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=TSR%201-2450) |
| U3 | Quad buffer, TTL inputs, 5 V outputs (3.3 V → 5 V) | 74AHCT125D | SOIC-14 | 1 | $0.50 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=74AHCT125D) |
| U4 | RS485 transceiver, 3.3 V. SP3485EN has the same pinout. | MAX3485ESA+ | SOIC-8 | 1 | $3 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=MAX3485ESA) / [LCSC SP3485EN](https://www.lcsc.com/search?q=SP3485EN) |
| D3 | RS485 TVS | SM712-02HTG | SOT-23 | 1 | $0.50 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=SM712-02HTG) |
| D1 | Schottky diode, 40 V 3 A (reverse-polarity protection) | SS34 | SMA | 1 | $0.20 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=SS34%20SMA) |
| D2 | TVS diode, 33 V unidirectional | SMBJ33A | SMB | 1 | $0.40 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=SMBJ33A) |
| F1 | PTC resettable fuse, 0.75 A hold, 33 V | SMD1812P075TF/33 (JLC C20997), or Littelfuse 1812L075/33MR | 1812 | 1 | $0.10 | JLC assembles it. [Digi-Key](https://www.digikey.com/en/products/result?keywords=1812L075%2F33MR) |
| C1 | 100 µF 50 V electrolytic | Panasonic EEU-FR1H101 | Radial 8 mm, 3.5 mm pitch | 1 | $0.50 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=EEU-FR1H101) |
| C4 | 100 µF 16 V electrolytic | Panasonic EEU-FR1C101 | Radial 6.3 mm, 2.5 mm pitch | 1 | $0.40 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=EEU-FR1C101) |
| C2 | 10 µF 50 V X7R | any | 1206 | 1 | $0.30 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=10uF%2050V%20X7R%201206) |
| C3 | 10 µF 16 V X7R | any | 1206 | 1 | $0.15 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=10uF%2016V%20X7R%201206) |
| C5, C6 | 100 nF 50 V X7R | any | 0805 | 2 | $0.05 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=100nF%2050V%20X7R%200805) |
| R1–R5 | 100 Ω | any | 0805 | 5 | $0.02 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=100%20ohm%200805) |
| R6, R12 | 1 kΩ | any | 0805 | 2 | $0.02 | |
| R7 | 120 Ω (RS485 termination) | any | 0805 | 1 | $0.02 | |
| R8 | 10 kΩ | any | 0805 | 1 | $0.02 | |
| R9–R11 | 330 Ω (coin-slot LEDs) | any | 0805 | 3 | $0.02 | |
| D4 | Green LED, **hand-soldered** (JLC had none in stock) | Lite-On LTST-C171GKT or Kingbright APT2012SGC | 0805 | 1 | $0.20 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=LTST-C171GKT) |
| J1, J18 | 2-way screw terminal, 5.08 mm (power in, 5 V out) | Phoenix MKDS 1,5/2-5,08 (1715721) | THT | 2 | $1 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=1715721) |
| J2 | 3-way screw terminal, 5.08 mm (RS485) | Phoenix MKDS 1,5/3-5,08 (1715734) | THT | 1 | $1.30 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=1715734) |
| J3, J5, J12 | JST-XH 3-pin vertical header | B3B-XH-A | THT | 3 | $0.15 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=B3B-XH-A) |
| J4, J6, J7 | JST-XH 2-pin vertical header | B2B-XH-A | THT | 3 | $0.12 | [Digi-Key](https://www.digikey.com/en/products/result?keywords=B2B-XH-A) |
| J8–J11, J13–J17, J19, JP1, JP2 | 2.54 mm male pin header strip (break to length: 4, 8, 4, 5, 2, 2, 3, 2, 2, 2, 3, 2) | any | THT | 1 strip of 40 | $1 | [Search](https://www.amazon.com/s?k=2.54mm+male+pin+header+40+pin) |
| | Jumper shunts, 2.54 mm | any | | 2 | | (often included with headers) |
| U2 socket | 1 × 19 female header, 2.54 mm (DevKit socket) | any | THT | 2 | $1 | [Search](https://www.amazon.com/s?k=2.54mm+female+header+1x20) (cut a 1x20 to 19) |

## Modules that plug in

| Item | Notes | Qty | Approx. | Where |
|---|---|---|---|---|
| ESP32-DevKitC, 38-pin, WROOM-32 / 32E | **Check the row spacing is 25.4 mm (1.0 in).** Some clones are 22.86 mm and will not fit the socket. | 1 | $10 | [Espressif ESP32-DevKitC-32E](https://www.digikey.com/en/products/result?keywords=ESP32-DEVKITC-32E) |
| USB Host Shield **mini** (MAX3421E, 3.3 V): PS3 variant only | Wire to J9. The mini board needs its VBUS trace cut and VBUS fed with 5 V (J9 pin 8) so the Bluetooth dongle gets 5 V. | 1 | $8 | [Search](https://www.amazon.com/s?k=USB+Host+Shield+mini+MAX3421E) |
| Bluetooth USB dongle (CSR 4.0): PS3 variant only | One the USB Host Shield 2.0 library supports | 1 | $8 | [Search](https://www.amazon.com/s?k=CSR+4.0+bluetooth+dongle) |

## Cables

| Item | Qty | Where |
|---|---|---|
| JST-XH 2-pin and 3-pin pigtails (pre-crimped) | 6 | [Search](https://www.amazon.com/s?k=JST+XH+2.54+pigtail+kit) |
| Twisted pair for RS485 (or a Cat5 pair) | 1–2 m | Any |
| Dupont jumper leads, female | Set | [Search](https://www.amazon.com/s?k=dupont+jumper+wires+female) |
| M3 × 8 standoffs and screws | 4 | Any |

Board parts come to about $25, plus the PCBs, the DevKit and the USB host parts.
