# SHADOW ESP32 carrier: wiring harness

Drawings, a cut list and cable flag labels for the cables that connect the SHADOW ESP32 carrier board
(`tools/pcb/boards.py`, `hardware/CARRIER_BOM.md`) to the rest of an R2-D2.

Every cable is described in one [WireViz](https://github.com/wireviz/WireViz) YAML file in `cables/`. Everything
else here is generated from those files by `render.ps1`.

## What is here

| Path | What |
|---|---|
| `cables/*.yml` | The source: one file per cable or cable group. Pin names, colours, gauges, lengths, part numbers, sources in the comments. |
| `drawings/NN_*.png`, `.svg` | One wiring drawing per YAML file |
| `drawings/system_sabertooth.*` | Overview: Sabertooth 2x25 feet + SyRen dome on the shared motor bus |
| `drawings/system_zlac.*` | Overview: ZLAC8015D hub-motor feet + SyRen alone |
| `drawings/system_hoverboard.*` | Overview: hoverboard (EFeru FOC) feet + SyRen alone |
| `cut_list.md`, `cut_list.csv` | Every cable (length, cores, gauge, colours, both ends) and the parts and wire totals per drive option |
| `labels.html`, `labels.md` | Flag labels for both ends of every cable. Open `labels.html` in a browser and print it. |
| `render.ps1`, `render.py`, `requirements.txt` | Regenerate everything |

## The cables

| Cable | File | From | To | Used with |
|---|---|---|---|---|
| W01-W05 | `01_power.yml` | Battery, main switch, fuse block | Foot driver, SyRen, carrier J1 | All (W03 not with the hoverboard) |
| W10A/B | `10_sabertooth_syren_bus.yml` | J3 ST/SYREN | Sabertooth S1/0V and SyRen S1/0V (Y cable) | Sabertooth |
| W11 | `11_syren_alone.yml` | J4 SYREN | SyRen S1/0V | ZLAC, hoverboard |
| W12 | `12_zlac_rs485.yml` | J2 RS485 A B GND | ZLAC8015D J4 (A pin 2, B pin 4) | ZLAC |
| W20/W21 L/R | `13_zlac_motor_extensions.yml` | ZLAC8015D U V W and J2/J6 feedback | Hub-motor leads | ZLAC |
| W13 | `14_hoverboard_usart.yml` | J5 HOVER | Hoverboard left sensor cable (USART2) | Hoverboard |
| W14A/B | `15_dome_marcduino.yml` | J6 DOME MD | Dome MarcDuino RX/GND via the slip ring | All |
| W15 | `16_body_marcduino.yml` | J7 BODY MD | Body MarcDuino RX/GND | All |
| W16 | `17_usb_host.yml` | J9 USB HOST | USB Host Shield mini | PS3 variant only |
| W17 | `18_coin_leds.yml` | J8 COIN | Three coin-slot LEDs | All |
| W18 | `19_i2c_optional.yml` | J10 I2C | A Qwiic / STEMMA QT device | Optional |

Jumpers on the carrier: **JP1** on 1-2 for RS485 (ZLAC), on 2-3 for the hoverboard; **JP2** fitted (120 ohm) only
with the ZLAC, because the carrier is one end of the RS485 bus.

## Things that will damage something

- **J1 is 7-30 V.** The TRACO regulator takes 36 V, but the SMBJ33A input TVS conducts above 33 V. A 36 V hoverboard
  pack (42 V full) or a 48 V ZLAC pack must not feed J1: use a 12-24 V droid battery or a DC-DC converter.
- **Never connect a Sabertooth's or SyRen's 5V terminal** to the carrier's 5 V (J18/J19) or anywhere else. It is the
  driver's own 5 V output. Only S1 and 0V are wired.
- **Never connect the hoverboard's 15V sensor wire.** Cut it back and insulate it. USART2 (left sensor cable) is not
  5 V tolerant; the carrier's J5 is direct 3.3 V, not through the 5 V buffer.
- **USB Host Shield mini:** cut the VBUS trace before feeding 5 V into VBUS, and never put 5 V on its VCC.

## Pinouts still to check on the real parts (VERIFY)

These are marked VERIFY in the YAML comments and on the drawings. Check them with the part in hand and a meter.

- Sabertooth / SyRen DIP switch positions for packetized serial at addresses 128 / 129 (they differ by model):
  use Dimension Engineering's DIP switch wizard.
- ZLAC8015D: which of J2 / J6 is the left feedback port; whether control-port pin 10 GND is common with DC GND (used
  as the RS485 reference); the DIP switch for the driver-end 120 ohm terminator (SW2 per a manual summary); the
  connector series of the J3/J4/J2/J6 plugs; whether both power blocks need DC/GND.
- ZLLG50ASM200 motor-lead connector types and wire colours (ZLTECH does not publish them). Match by function.
- Hoverboard sensor plug: pin order, colours and housing type vary by board. Find GND, TX, RX and 15V with a meter.
- MarcDuino v1 / v1.5 / v2: the name and pin order of the header that carries RX. Land the wires by the silkscreen
  marks RX and GND, using single 1-pin DuPont housings so the order does not matter.
- USB Host Shield mini: whether the MAX3421E RST is pulled up. If not, link RST to VCC (3.3 V) on the mini.

## Change a cable and re-render

1. Open the cable's file in `cables/`. The parts you will usually change:
   - `length:` under `cables:` (metres). The defaults are for a full-size R2 body; measure yours.
   - `colors:` (WireViz two-letter codes: RD BK YE GN BU WH BN OG VT GY PK; `WHOG` = white with orange stripe).
   - `gauge:` (for example `24 AWG`), `type:`, and connector `pn:` / `additional_components:` (crimps, ferrules).
   - `metadata: harness: <cable>:` holds the label text (`short`, `end_a`, `end_b`), the drive options the cable
     belongs to (`system: [sabertooth, zlac, hoverboard]`, or `ps3` / `i2c` for add-ons) and the two nodes it joins
     in the system drawings (`link`).
2. Run the renderer from the repository root:
   ```powershell
   pwsh hardware/harness/render.ps1
   ```
   The first run makes `tools/harness-venv` (gitignored) with the pinned versions in `requirements.txt`.
3. Look at the new PNG and commit the YAML together with the regenerated files.

A new cable: copy the nearest YAML, give the cable a new `W` number, add its `metadata: harness:` entry, re-render.

### YAML traps (WireViz 0.4.1)

- No `<`, `>` or `&` in any text WireViz prints (type, subtype, notes, pin labels): it does not escape them, and
  Graphviz stops with "syntax error near ...". Write "30 V max." instead of "<= 30 V". YAML comments are fine.
- A ` #` in an unquoted value starts a YAML comment and silently cuts the text. Quote it or write "No. 10".
- Each connection set must have the same number of pins in every step, and a step is one connector or cable
  (`- J3: [1, 2]`), not a list of several.

## Tools

- WireViz 0.4.1 (pip, pinned in `requirements.txt`), Graphviz 16.1.2.
- Graphviz without admin rights: download `windows_10_cmake_Release_Graphviz-<ver>-win64.zip` from
  <https://graphviz.org/download/>, check its `.sha256`, unzip to `%LOCALAPPDATA%\Programs\Graphviz`. `render.ps1`
  finds it there. (`winget install Graphviz.Graphviz` needs an elevated prompt; it has no user-scope installer.)
