# SHADOW R2-D2 controller for the ESP32

This is SHADOW ported to the ESP32, in two variants that share the same drive and MarcDuino code:

- `SHADOW_ESP32_PS3Controller`: PS3 Navigation controller through a USB Host Shield (board: **esp32:esp32**).
- `SHADOW_ESP32_Bluepad32`: PS4/PS5/Xbox/Switch and other Bluetooth pads through Bluepad32 (board:
  **esp32-bluepad32:esp32**).

**Build guide:** [hardware/docs/shadow_esp32_guide.html](hardware/docs/shadow_esp32_guide.html) covers the carrier
board, its pin map and connectors, a wiring diagram for each drive option, the BOM, JLCPCB ordering (assembled or bare),
assembly, power-up tests, firmware and bring-up. Open it in a browser.

| Folder | What's in it |
|---|---|
| [hardware/assembly](hardware/assembly/README.md) | Step-by-step board maps, `assembly_checklist.html` (tick boxes for 10 boards), a Digi-Key cart CSV for the hand-soldered parts, the soldering order and bring-up |
| [hardware/selftest](hardware/selftest/CarrierSelfTest/CarrierSelfTest.ino) | `CarrierSelfTest` firmware: a serial menu that tests the 5 V outputs, coin LEDs, UART loopback, RS485 and I2C, with a PASS/FAIL summary |
| [hardware/harness](hardware/harness/README.md) | WireViz drawings for every cable, overview drawings for each drive option, cut list and printable cable labels |
| [hardware/tray](hardware/tray/README.md) | A printable mounting tray (CadQuery) with insert standoffs, cable comb and mounting slots |
| [docs/SETTINGS.md](docs/SETTINGS.md) | Every runtime setting and the button → MarcDuino map |

**Power input:** J1 takes 7–30 V. The input TVS conducts above 33 V, so do not feed it from a 36 V hoverboard pack or a
48 V pack; use a 24 V pack or a separate step-down converter.

**Board revisions:** this branch is **v1.1**: J2 and J12 moved to the right edge with their wire entries facing out, the USB plug path is clear, and + / − / A B G are printed beside the terminals. See [hardware/pcb/CHANGES.md](hardware/pcb/CHANGES.md). The boards ordered on 2026-12-05 are **v1** (tag `carrier-v1`): read [hardware/WHEN_BOARDS_ARRIVE.md](hardware/WHEN_BOARDS_ARRIVE.md) for them.

## Choosing the drive hardware

Set this in `Config.h`: exactly one foot drive and one dome drive. The build stops with an error otherwise.

| Define | Hardware | Connection |
|---|---|---|
| `FOOT_DRIVE_SABERTOOTH` | Sabertooth 2x12/2x25/2x32 (classic SHADOW) | Motor port, packetized serial 9600, address 128 |
| `FOOT_DRIVE_ZLAC8015D` | ZLTECH hub motors and a ZLAC8015D driver ([r2d2 foot drive](https://github.com/jlvandusen/r2d2/tree/main/motor_drives)) | Motor port through a TTL-RS485 module, Modbus RTU 115200, node 1 |
| `FOOT_DRIVE_HOVERBOARD` | Hoverboard main board with the EFeru `hoverboard-firmware-hack-FOC` firmware, USART control | Motor port, 115200, 3.3 V logic |
| `FOOT_DRIVE_NONE` | No foot drive | |
| `DOME_DRIVE_SYREN` | SyRen 10/25/50 | With a Sabertooth: shares the motor port (address 129). With the ZLAC or hoverboard: its own TX-only software serial on GPIO25. |
| `DOME_DRIVE_NONE` | No dome motor | |

All backends take the same stick input (speed and turn, −127..127), so the drive settings in `Config.cpp` (drive
speeds, turn speed, ramping, dead bands) work for all of them. Motor updates go out every `motorSerialLatency`
(25 ms, the classic SHADOW value), with `ramping` applied once per update.

### ZLAC8015D settings (`Config.cpp`)

| Setting | Default | |
|---|---|---|
| `zlacMaxRpm` | 200 | Rpm at full stick with `drivespeed2`. 200 rpm on the 131 mm ZLTECH wheel is 1.37 m/s; the motor is rated for 270. |
| `zlacAccelMs`, `zlacDecelMs` | 400 | The driver's own ramps, on top of SHADOW's `ramping` |
| `zlacWatchdogMs` | 300 | The driver stops both motors by itself if the ESP32 stops talking for this long |
| `zlacInvertLeft`, `zlacInvertRight` | false, true | The feet are mirror images. Flip these if a wheel runs backwards. |

The driver is retried every second until it answers, because it may boot after the ESP32. When a controller connects
or disconnects, faults are cleared and the wheels ramp to zero. With `SHADOW_DEBUG` on, driver faults (for example
under-voltage or over-current) are printed every 2 s. Check the wiring and motors with the bench-test sketch in
`r2d2/motor_drives/firmware` first.

### Hoverboard settings

`hoverMaxCmd` (600 of 1000) sets the command at full stick. `hoverInvertSpeed` and `hoverInvertSteer` fix
direction. The firmware stops the wheels by itself if commands stop arriving.

### Direction

Classic SHADOW sends stick-forward as a negative speed, and Sabertooth droids are wired to match. The ZLAC and
hoverboard backends flip it, so stick-forward drives forward. Set the invert options on the bench, with the droid
on blocks.

## Changing settings without recompiling (serial menu)

Every backend is compiled into one binary. The `FOOT_DRIVE_*` / `DOME_DRIVE_*` defines and the values in
`Config.cpp` are only the **defaults**. Open the serial monitor at 115200 and type `help`. The menu can:

- `show` the settings and `set <name> <value>`, then `save` them to NVS. They survive a power cycle. `load` reloads
  the saved copy and `defaults` returns to `Config.cpp`.
- Switch the drive: `drive sabertooth|zlac|hoverboard|none` and `dome syren|none`. Both are saved, and the new drive
  is used after `reboot`.
- Do the common bench jobs quickly: `invert left|right` (ZLAC wheel), `maxrpm 150`, `invert turn`.
- Edit the button -> MarcDuino map with `map list` and `map set <i> act=mp3 val=205`. The classic `btnXXX_*`
  variables are now the table `kDefaultButtonMap` in `Config.cpp`, with the same behaviour.
- `export` / `import` the settings and the map as one JSON line, to keep each droid's config in git.

The drive loop keeps running while you type. Any change that affects the motors stops them for one second first.
A board with nothing saved behaves exactly as `Config.cpp` says. The full list of settings, units and ranges, the
map format and bench checks are in [docs/SETTINGS.md](docs/SETTINGS.md).

## Pin map (ESP32-WROOM-32 / HUZZAH32)

The pins are kept clear of the USB Host Shield (SPI SCK 18, MISO 19, MOSI 23, SS 5, INT 17), the flash pins (6–11),
the input-only pins (34–39) and UART0 (1, 3). They are all `#define`s in `Config.h`.

| Pins | Use |
|---|---|
| UART2: GPIO21 RX, GPIO22 TX | **Motor port**: Sabertooth + SyRen, *or* the RS485 module to the ZLAC8015D, *or* the hoverboard USART |
| UART1: GPIO16 RX, GPIO26 TX | Dome MarcDuino |
| GPIO27 (software serial TX) | Body MarcDuino (`MD_BODY_CONNECTED`) |
| GPIO25 (software serial TX) | SyRen, when the motor port belongs to the ZLAC or hoverboard |
| GPIO2, GPIO4, GPIO32 | Coin-slot LEDs |
| GPIO33 (`RS485_DE_PIN`) | RS485 driver enable (DE + /RE) on the carrier board MAX3485. Harmless with an auto-direction module. |

### Changes from the previous pin use

The old pin use had four conflicts:

- The body MarcDuino and the Sabertooth both started **UART2**, so whichever started last won.
- The body MarcDuino sat on GPIO18/19, which is the USB Host Shield's SPI bus.
- The dome MarcDuino's TX was GPIO17, the shield's interrupt pin.
- A coin-slot LED was on GPIO3, which is UART0 RX.

**Rewire the dome MarcDuino to GPIO26 and the body MarcDuino to GPIO27.**

The Bluepad32 variant targets several chips. The pin map above is for the classic ESP32. An ESP32-C3 has only two
UARTs, so edit the pins and `MOTOR_UART_NUM` for other chips.

## Libraries

- Sabertooth for ESP32
- EspSoftwareSerial (8.x)
- USB Host Shield 2.0 (PS3 variant)
- Bluepad32 board package (Bluepad32 variant)

`src/ZlacDrive` is a copy of the `ZlacDrive` library from `r2d2/motor_drives/firmware`, kept in the sketch so the
sketch builds on its own.
