# Runtime settings and the serial menu

Both sketches (`SHADOW_ESP32_PS3Controller` and `SHADOW_ESP32_Bluepad32`) can change the drive hardware, the drive
tuning and the button-to-MarcDuino map **without recompiling**. You can edit them from the USB serial port, and they
are kept in the ESP32's NVS flash.

- **Defaults** come from `Config.cpp` (`configDefaults()` and `kDefaultButtonMap[]`) and from the `FOOT_DRIVE_*`,
  `DOME_DRIVE_*` and `MD_BODY_CONNECTED` defines in `Config.h`. A board with nothing saved runs exactly those
  values, so a board flashed with this firmware behaves as it did before.
- **At boot** the firmware loads the defaults first, then whatever was saved with `save`. A stored copy from an
  incompatible firmware (another `SETTINGS_VERSION`) is ignored and reported. A stored value outside its range is
  replaced by its default and reported.
- **Changes** apply as soon as you type them, but they are kept only after `save`.

## Where the settings are stored: NVS

The settings go into NVS (`Preferences`, namespace `shadow`). `cfg` is the `Settings` struct with a magic number,
version and size. `map` is the button map header plus its rows, about 1.3 KB for the default 31 rows.

NVS was chosen over LittleFS + JSON for these reasons:

- NVS is in the default partition table of both boards (`esp32:esp32` and `esp32-bluepad32:esp32`). LittleFS needs a
  filesystem partition, which has to be formatted on first mount.
- Each `putBytes` is atomic and wear-levelled. A power cut while saving leaves the old copy.
- It adds no flash cost and no filesystem code to the Bluepad32 build, which is already the larger one.
- JSON is still available for keeping a config in git: `export` and `import` (below).

## The serial menu

Open the serial monitor at **115200** baud and send line endings (newline, CR or both). Type `help` for the list
of commands.

The menu does not block the drive loop: it reads one command per loop pass, and replies are queued and written
only as fast as the UART has room. The 25 ms motor updates and the ZLAC watchdog keep running during a long
`show` or `export`.

**Motor safety.** Several commands stop the drive and ignore the sticks for 1 s, so motor settings never change
while the droid is moving: any `set` of a setting marked *motor* below, and `save`, `load`, `defaults`, `import`,
`invert`, `maxrpm`, `drive` and `dome`. During that second the ZLAC still gets zero-speed commands, so its watchdog
stays fed.

| Command | What it does |
|---|---|
| `help` | Lists the commands |
| `show` | Shows the running drives, whether there are unsaved changes, and every setting with its range. A setting that differs from `Config.cpp` also shows its default. |
| `show <name>` | Shows one setting and its description |
| `set <name> <value>` | Changes a setting and prints `old -> new`. Out-of-range values are refused. Names are not case-sensitive. |
| `save` | Writes the settings and the map to NVS |
| `load` | Discards unsaved changes: reloads from NVS, with defaults for anything not saved |
| `defaults` | Loads the `Config.cpp` defaults for the settings and the map into RAM. `save` makes them stick (this is the factory reset); `load` undoes it. |
| `reboot` | Restarts the board. It refuses while there are unsaved changes; `reboot force` restarts anyway. |
| `drive sabertooth\|zlac\|hoverboard\|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |
| `dome syren\|none` | Sets the dome drive and saves it, along with any other unsaved changes. It takes effect after `reboot`. |
| `invert left\|right [on\|off]` | ZLAC wheel direction (`| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |InvertLeft` / `zlacInvertRight`). Without on/off it toggles the setting. |
| `invert speed\|steer [on\|off]` | Hoverboard directions |
| `invert turn` | Flips `invertTurnDirection` |
| `maxrpm [n]` | Shows or sets `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |MaxRpm` |
| `map list` | Lists the button map rows |
| `map set <i> k=v ...` | Edits row *i*. Fields you leave out keep their value. |
| `map add k=v ...` | Appends a row (at most 48) |
| `map del <i>` | Deletes row *i*. The rows after it move up one. |
| `map test <i>` | Sends row *i*'s commands now, as if its buttons were pressed |
| `map defaults` | Loads the `Config.cpp` map (then `save`) |
| `export` | Prints the settings and the map as one JSON line |
| `import <json>` | Replaces the settings and the map from an `export` line (then `save`) |

## Settings

The **Applied** column says when a change takes effect:

- *motor*: at once; the motors are stopped for 1 s while it is applied.
- *live*: at once.
- *boot*: after `save` and `reboot`.

| Name | Default | Range | Unit | Applied | Meaning |
|---|---|---|---|---|---|
| `footDrive` | `FOOT_DRIVE_*` define (sabertooth) | sabertooth, | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |, hoverboard, none | | boot | Foot drive backend |
| `domeDrive` | `DOME_DRIVE_*` define (syren) | syren, none | | boot | Dome drive backend |
| `drivespeed1` | 100 | 0..127 | of 127 | motor | Foot speed at full stick |
| `drivespeed2` | 127 | 0..127 | of 127 | motor | Foot speed at full stick with L2 held |
| `turnspeed` | 100 | 0..127 | of 127 | motor | Turn rate at full stick |
| `domespeed` | 75 | 0..127 | of 127 | motor | Dome speed at full stick |
| `ramping` | 3 | 1..127 | per 25 ms update | motor | Largest speed change per motor update. 0 is refused because the drive would never move. |
| `joystickFootDeadZoneRange` | 15 | 0..127 | stick counts from centre (of 128) | motor | Foot stick dead zone (PS3 sketch) |
| `joystickDomeDeadZoneRange` | 10 | 0..127 | stick counts from centre (of 128) | motor | Dome stick dead zone (PS3 sketch) |
| `driveDeadBandRange` | 10 | 0..127 | of 127 | motor | Below this speed/turn mix the feet get a stop |
| `invertTurnDirection` | -1 | -1 or 1 | | motor | Flips turning |
| `domeAutoSpeed` | 60 | 0..127 | of 127 | live | Reserved: no code uses it yet |
| `time360DomeTurn` | 1250 | 0..10000 | ms | live | Reserved: no code uses it yet |
| `sabertoothAddr` | 128 (`SABERTOOTH_ADDR`) | 128..135 | | boot | Sabertooth packetized-serial address |
| `syrenAddr` | 129 (`SYREN_ADDR`) | 128..135 | | boot | SyRen packetized-serial address |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |NodeId` | 1 | 1..127 | | boot | ZLAC8015D Modbus node |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |MaxRpm` | 200 | 1..300 | rpm | motor | Rpm at full stick with `drivespeed2` (200 rpm on the 131 mm wheel is 1.37 m/s; the motor is rated for 270) |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |AccelMs` | 400 | 0..10000 | ms | motor | Driver acceleration ramp (written to the driver again) |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |DecelMs` | 400 | 0..10000 | ms | motor | Driver deceleration ramp |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |WatchdogMs` | 300 | 100..2000 | ms | motor | The driver stops both motors if the ESP32 is quiet this long |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |InvertLeft` | false | true/false | | motor | Reverse the left wheel |
| `| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |InvertRight` | true | true/false | | motor | Reverse the right wheel (the feet are mirror images) |
| `hoverMaxCmd` | 600 | 0..1000 | FOC command | motor | Hoverboard command at full stick |
| `hoverInvertSpeed` | false | true/false | | motor | Reverse | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. | speed |
| `hoverInvertSteer` | false | true/false | | motor | Reverse | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. | steering |
| `mdBodyConnected` | true (`MD_BODY_CONNECTED`) | true/false | | boot | A body MarcDuino is fitted on GPIO27. When false, commands for the body board are dropped. |
| `padUsesShadowMap` | false | true/false | | live | **Bluepad32 sketch only.** Pad buttons run the button map below instead of the sketch's own stub actions. The PS3 sketch ignores it. |

### Drive selection at boot

All backends are compiled into one binary. `init()` reads `footDrive` and `domeDrive` once at boot. The motor
port (UART2, GPIO21 RX / GPIO22 TX) is shared exactly as in the compile-time version:

| footDrive | Motor port | SyRen (if domeDrive = syren) |
|---|---|---|
| sabertooth | 9600 packetized serial, Sabertooth at `sabertoothAddr`, autobaud at start | Same line, `syrenAddr` |
| none | 9600 packetized serial if the SyRen is used, otherwise not started | Same line, `syrenAddr`. As before, this combination sends no autobaud byte. |
| | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. | | RS485 Modbus 115200 (DE on GPIO33), node `zlacNodeId` | TX-only software serial on GPIO25, 9600, autobaud |
| | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. | | USART 115200 | TX-only software serial on GPIO25, 9600, autobaud |

`drive | `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |` saves the choice and prints a reminder. Type `reboot` to switch. `show` prints `After reboot: ...`
while the saved choice differs from the running one.

The `FOOT_DRIVE_*` / `DOME_DRIVE_*` defines in `Config.h` still need exactly one of each (`#error` otherwise). They
now set only the default.

## Button -> MarcDuino map

The classic SHADOW per-button variables (`btnUP_type`, `btnUP_MD_func`, `btnUP_cust_MP3_num`, ...) are now one
table. `kDefaultButtonMap[]` in `Config.cpp` holds the defaults, and the live copy is saved in NVS.

Each row has these fields:

| Field | Values | Meaning |
|---|---|---|
| `trig` | UP DOWN LEFT RIGHT CROSS CIRCLE L1 L2 PS | The button whose **click** fires the row |
| `held` | buttons joined with `+`, or `-` | Buttons that must be held down |
| `not` | buttons joined with `+`, or `-` | Buttons that must **not** be held down |
| `act` | `none`, `md`, `mp3`, `raw`, `panels` | `md`: `:NN` MarcDuino function `val` (0..99), the old type 1. `mp3`: `$N` sound `val` (1..999; 0 sends nothing), the old type 2. `raw`: sends `cmd` as it is. `panels`: sound `val` (0 for none), then a timed panel sequence `cmd`. |
| `tgt` | `dome`, `body`, `both` | Which MarcDuino gets the command |
| `val` | number | Function or sound number |
| `cmd` | text, up to 31 characters | For `raw`: the command, sent with a CR, for example `@4T1` or `:SE10`. For `panels`: `panel:delay_s:open_s` items separated by commas, panels 1..10, for example `1:0:5,3:2:4`. In `map set` / `map add`, `cmd=` must come last and takes the rest of the line, spaces included. |

Rows are checked **in order**, and **every** matching row fires. Old SHADOW worked the same way: L1+L2+UP runs the
UP, UP+L2, UP+L1 and UP+L1+L2 rows. Use `not=` to make a row exclusive, as the Cross and Circle rows are.

Examples:

```
map set 0 val=12                          UP now plays sound 12
map set 4 act=md val=15                   L2+UP runs MarcDuino function :15
map add trig=CROSS held=PS act=raw tgt=dome cmd=@0T1
map add trig=PS held=L1+L2 act=panels val=0 tgt=dome cmd=1:0:5,2:1:5
map set 4 not=L1                          L2+UP no longer fires when L1 is also held
```

### Old variables -> default rows

The default table reproduces the old button code exactly. A script checked every combination of held and clicked
buttons (2^18 cases) against a transcription of the old `PS3Controller::handleButtons()`: the commands, their
boards and their order are identical.

| Row | Old variables | trig | held | not | act | tgt | val |
|---|---|---|---|---|---|---|---|
| 0 | `btnUP_*` | UP | - | - | mp3 | dome | 1 |
| 1 | `btnLeft_*` | LEFT | - | - | md | dome | 3 |
| 2 | `btnRight_*` | RIGHT | - | - | mp3 | dome | 2 |
| 3 | `btnDown_*` | DOWN | - | - | md | dome | 7 |
| 4 | `btnUP_L2_*` | UP | L2 | - | mp3 | dome | 205 |
| 5 | `btnLeft_L2_*` | LEFT | L2 | - | md | dome | 9 |
| 6 | `btnRight_L2_*` | RIGHT | L2 | - | md | dome | 8 |
| 7 | `btnDown_L2_*` | DOWN | L2 | - | mp3 | dome | 102 |
| 8 | `btnUP_CIRCLE_*` | UP | CIRCLE | - | md | dome | 2 |
| 9 | `btnLeft_CIRCLE_*` | LEFT | CIRCLE | - | md | dome | 4 |
| 10 | `btnRight_CIRCLE_*` | RIGHT | CIRCLE | - | md | dome | 7 |
| 11 | `btnDown_CIRCLE_*` | DOWN | CIRCLE | - | md | dome | 10 |
| 12 | `btnUP_PS_*` | PS | UP | - | mp3 | dome | 183 |
| 13 | `btnLeft_PS_*` | PS | LEFT | - | mp3 | dome | 186 |
| 14 | `btnRight_PS_*` | PS | RIGHT | - | mp3 | dome | 185 |
| 15 | `btnDown_PS_*` | PS | DOWN | - | mp3 | dome | 184 |
| 16 | `btnUP_L1_*` | UP | L1 | - | md | dome | 10 |
| 17 | `btnLeft_L1_*` | LEFT | L1 | - | mp3 | dome | 190 |
| 18 | `btnRight_L1_*` | RIGHT | L1 | - | mp3 | dome | 186 |
| 19 | `btnDown_L1_*` | DOWN | L1 | - | mp3 | dome | 188 |
| 20 | `btnCross_L1_*` | CROSS | L1 | - | md | dome | 26 |
| 21 | `btnCross_*` | CROSS | - | L1 | md | body | 40 |
| 22 | `btnCircle_L1_*` | CIRCLE | L1 | - | md | dome | 27 |
| 23 | `btnCircle_L2_*` | CIRCLE | L2 | L1 | md | dome | 11 |
| 24 | `btnCircle_*` | CIRCLE | - | L1+L2 | md | body | 38 |
| 25 | `btnUP_L1_L2_*` | UP | L1+L2 | - | mp3 | dome | 5 |
| 26 | `btnRight_L1_L2_*` | RIGHT | L1+L2 | - | mp3 | dome | 184 |
| 27 | `btnDown_L1_L2_*` | DOWN | L1+L2 | - | mp3 | dome | 204 |
| 28 | `btnLeft_L1_L2_*` | LEFT | L1+L2 | - | mp3 | dome | 6 |
| 29 | `btnCross_L1_L2_*` | CROSS | L1+L2 | - | mp3 | dome | 201 |
| 30 | `btnCircle_L1_L2_*` | CIRCLE | L1+L2 | - | md | body | 30 |

These old variables have no row:

- An `MD_func` of a type 2 row: the old code ignored it.
- `*_cust_LD_type` and `*_cust_LD_text` (for example `" GARY R2D2 "` and `"DEATH STAR BITE ME"`): the old
  `buttonPush()` never sent them. Use `act=raw` with the MarcDuino text command to send one.
- `*_cust_panel` and `btnUP_use_DP1..10` with their delays: all were off. Use `act=panels`.
- `FTbtn*` (the second, foot controller of the original SHADOW): this port never read them.

### Bluepad32 pads

With `set padUsesShadowMap true`, the Bluepad32 sketch feeds the map. The buttons are read as follows:

| Map button | Pad button |
|---|---|
| UP, DOWN, LEFT, RIGHT | D-pad |
| CROSS | A (Cross on PlayStation pads) |
| CIRCLE | B (Circle) |
| L1 | L1 |
| L2 | L2 trigger past 128 of 1023 (the same threshold as the turbo) |
| PS | Home / PS |

A click is a press edge. With the default `false`, the sketch keeps its own stub actions and does not change.

## Export and import (a config file per droid)

`export` prints one line:

```
{"shadow":1,"settings":{"footDrive":"| `drive sabertooth|zlac|hoverboard|none` | Sets the foot drive **and saves it**, along with any other unsaved changes. It takes effect after `reboot`. |","domeDrive":"syren","drivespeed1":100,...},"map":[{"trig":"UP","held":"-","not":"-","act":"mp3","tgt":"dome","val":1,"cmd":""},...]}
```

To keep a droid's configuration in git:

1. Copy the line into a file such as `droids/r2-james.json`.
2. To restore it, paste `import ` followed by the line, then type `save`.

Import checks the whole line before it changes anything. A bad value leaves everything as it was and reports the
key and the reason. A setting missing from the line takes its `Config.cpp` default. A missing `map` keeps the
default map. Unknown keys are reported and skipped, so a file from a newer firmware still loads. The line may be up
to 6143 characters, and the default export is about 3 KB.

Some serial monitors cut long pastes. The Arduino IDE 2 monitor and PuTTY handle a 3 KB line. If the reply says
`line too long` or `import failed ... at character N`, send the file with a terminal that sends text files, or
shorten it by removing rows.

## Wi-Fi setup page

There is no Wi-Fi setup page. It was optional for the PS3 variant only, and it was left out. The serial menu with
export and import covers the same ground. A web page would add the Wi-Fi stack (several hundred KB of flash and
about 40 KB of RAM) and an access-point password to manage. It would also need its own safety story for editing
motor settings from a phone while the droid moves.

## Bench checks after flashing

These need hardware. Do them with the droid on blocks.

1. **First boot equals Config.cpp.** On a board with nothing saved, the boot log says `settings: nothing saved`. Type
   `show`: no line shows a `default` column, `footDrive`/`domeDrive` match the `Config.h` defines, and `map list`
   has 31 rows matching the table above.
2. **Buttons unchanged.** Spot-check a few rows on the MarcDuino: UP (`$1`), Left (`:03`), L2+UP (`$205`), Cross
   (body `:40`), L1+Cross (dome `:26`), L1+L2+Circle (dome `:27` plus body `:30`). `map test <i>` sends one row
   without the pad.
3. **Invert flips one wheel.** With the ZLAC selected, drive slowly forward. Type `invert left`: the motors stop for
   1 s, then only the left wheel turns the other way. Type `invert left` again to put it back.
4. **Live tuning.** `set drivespeed1 50` halves the normal speed straight away. `maxrpm 100` halves the ZLAC top
   speed.
5. **Survives a power cycle.** `set ramping 5`, `save`, then power off and on: `show` lists `ramping 5` with
   `default 3`, and the boot log says `settings: loaded from NVS`.
6. **Drive change after reboot.** `drive none`, then `reboot`. The boot log says `Foot drive: none`, and the sticks
   no longer move the feet. Then `drive sabertooth` (or your drive) and `reboot`.
7. **Unsaved changes.** `set turnspeed 80`, then `reboot`: it refuses. `load` puts the saved value back.
8. **Factory reset.** `defaults`, `save`, `reboot`: you are back to step 1 (the boot log says loaded, and `show`
   has no `default` column).
9. **Export / import round trip.** Copy the `export` line, then `defaults`, then paste `import <line>`: it lists the
   settings it changes back. `save`.
10. **Loop timing.** With the ZLAC and the droid on blocks, hold the stick forward and type `show`, then `export`.
    The wheels must not stutter, and the boot log must not show ZLAC faults (the watchdog must not trip).
