# SHADOW ESP32 carrier tray

A 3D-printed tray that holds the SHADOW ESP32 carrier board (120 x 100 mm) inside the R2-D2 body. The board screws
down onto four standoffs with M3 heat-set inserts. A comb along the bottom connector row and the right-edge terminals
holds the cables with zip ties, and a grid of slots in the base lets you screw or zip-tie the tray to your droid's
frame. The top is open, so the ESP32's USB port stays reachable for flashing with the tray installed.

![Tray and board placeholder](out/assembly_iso.png)

| Tray alone | Top view |
|---|---|
| ![iso](out/tray_iso.png) | ![top](out/tray_top.png) |

## Files

| Path | What it is |
|---|---|
| `params/tray.json` | Every tray dimension. Edit this file, then rebuild. |
| `params/board_geom.json` | The carrier's placement, exported from the KiCad board: footprint positions, rotations, courtyards, 3D model paths, THT pads and mounting holes. |
| `export_board.py` | Rewrites `board_geom.json`. Run it with KiCad's Python after the PCB layout changes. |
| `build_tray.py` | The CadQuery build. Writes everything in `out/`. |
| `out/carrier_tray.stl`, `out/carrier_tray.step` | The printed part, already in print orientation (base on the bed). |
| `out/*.png` | Renders: the tray alone (iso, top) and the assembly with the board placeholder (iso, front). |
| `out/report.md` | Sizes, the interference and clearance table, the printability check and board-level notes. |
| `out/carrier_assembly.step` | Tray + board placeholder with the KiCad 3D models. Not committed (14 MB): the build regenerates it. |

## Build

You need a Python with CadQuery 2.8 (VTK comes with it). The renders use VTK off-screen.

```powershell
# one-time: a venv in this folder (gitignored)
uv venv -p 3.13 hardware\tray\.venv
uv pip install -p hardware\tray\.venv\Scripts\python.exe -r hardware\tray\requirements.txt

hardware\tray\.venv\Scripts\python.exe hardware\tray\build_tray.py          # full build with renders
hardware\tray\.venv\Scripts\python.exe hardware\tray\build_tray.py --fast   # no renders
```

On James's machine the existing CadQuery venv at `C:\Users\james\repos\personal\r2d2\motor_drives\.venv` (Python 3.13,
CadQuery 2.8.0) runs it as well.

The build exits non-zero if the tray touches the board placeholder (other than the board resting on the standoffs),
if a wall is thinner than the minimum, or if there is an overhang over 45 degrees or a bridge over 10 mm.

If the PCB layout changes, re-export the board first:

```powershell
& "C:\Program Files\KiCad\10.0\bin\python.exe" hardware\tray\export_board.py
```

The board placeholder uses the real KiCad 3D models for the connectors, regulator and capacitors. They are found
through `KICAD10_3DMODEL_DIR`, or under `C:\Program Files\KiCad\10.0\share\kicad\3dmodels`. If KiCad isn't
installed, the build falls back to courtyard boxes of typical heights. The ESP32 DevKitC has no model, so the build
draws it: two 1x19 sockets 8.5 mm tall, the 28 x 55 mm DevKit 2.5 mm above them, the WROOM module at the antenna end,
and the USB connector at the other end.

## Key dimensions (defaults)

- Tray 159 x 139 mm, 19 mm tall. Base 3 mm.
- Standoffs: 9 mm diameter, 8 mm tall. This gives 8 mm under the board for THT leads (6 mm was the minimum).
  The board sits at Z 11 to 12.6 above the bed.
- Insert holes: Ø4.0 x 6 mm for standard M3 heat-set inserts (M3 x 5.7 x 4.6 mm OD class), plus a Ø3.2 x 2 mm
  relief under each one. Screws can be up to 9.6 mm long under the head: use M3 x 6 or M3 x 8.
- Comb: 3 mm thick, 16 mm above the base (top at Z 19, 6.4 mm above the board's top face). The inner face is
  **18 mm** outside the board's bottom and right edges. The JST-XH bodies end 2.6 mm inside the edge, so there is
  20.6 mm between a plug and the comb: room for a thumb and finger to press XH plugs home and to feed wires into the
  screw terminals. The screw-terminal screws face up, and nothing of the tray is above the board. Notches are 6 mm
  deep, one per cable group. Under each notch is a 5.5 x 2.6 mm tunnel through the comb's foot, so a zip tie
  (up to 4.8 mm wide) goes through the tunnel and over the bundle lying in the notch.
- Labels MOTOR, DOME and BODY (bottom row) and PWR and I2C (right edge) are raised 0.6 mm on the base outside the comb.
- Low lip (2.4 mm thick, 5 mm tall) along the back (antenna) and left edges. It stays below the board.
- Mounting: 4.5 x 12 mm slots for M3/M4 on a 25 x 25 mm grid, and zip-tie slot pairs (5.5 x 2.8 mm, 12 mm apart)
  on the half-pitch grid between them.

The minimum clearances from the last build are in `out/report.md`. With the defaults:

| Item | Clearance |
|---|---|
| Component bodies (KiCad 3D models) to the tray | 1.85 mm |
| DevKit + sockets | 2.22 mm |
| THT lead tails (2.5 mm below the board) to the standoffs | 1.34 mm (J8 pin 4 next to the H4 standoff) |
| USB plug + cable stub to the tray | 15 mm |
| Wire-entry zones of the right terminals (15 mm out) to the comb | 3.8 to 4 mm |
| Finger zones (15 mm in front of the plugs) | 2.2 mm, to the standoffs under the board; the comb is 5.5 mm past the end of the zone |

## Printing

- Orientation: as exported, base flat on the bed. No supports are needed. The only bridges are the six 3 mm
  zip-tie tunnels in the comb.
- PETG recommended: it is stiffer when warm inside a droid body, and it holds heat-set inserts better than PLA. PLA works.
- Layer height 0.2 mm, 4 walls, 25 % infill (gyroid or grid), 4 top and 4 bottom layers.
- Fits the Flashforge 256 mm bed with plenty of room.
- Rough estimate: 78 cm3 of part, about 70 g of PETG (about 23 m of 1.75 mm filament), about 2 to 2.5 h. Your
  slicer will give the real figure.

## Heat-set inserts and board fitting

1. Use standard M3 heat-set inserts about 5.7 mm long with a 4.6 to 5.0 mm OD (the "M3 x 5.7 x 4.6" kind). The
   Ø4.0 x 6 mm holes are sized for these.
2. Set the soldering iron to about 220 °C for PLA or about 245 °C for PETG, with an insert tip if you have one.
   Press each insert in straight down until it sits flush with, or 0.2 mm below, the standoff top. Before it cools,
   press the top flat with a metal plate or the flat of a spare tip so the board seats evenly.
3. Lay the carrier on the standoffs, component side up, with the DevKit at the back left and the screw terminals
   facing the comb. Fit 4 x M3 x 6 (or M3 x 8) screws, with nylon washers if you want to protect the solder mask.
   Tighten gently.

## Adapting the mounting to your droid

The slot grid is a starting point. Measure your frame and set these in `params/tray.json`, then rebuild:

- `mount.origin_x`, `mount.origin_y`: one grid node, in the tray frame. X is board x. Y is minus board y, so the
  board's top edge is Y = 0 and its bottom edge is Y = -100.
- `mount.pitch_x`, `mount.pitch_y`: the grid pitch. Set them to your frame's hole spacing, for example the spacing
  of the holes in a body skirt, or the 20 mm pitch of aluminium extrusion. The slots are 12 mm long in X, so each one
  takes up ±3.75 mm of misalignment.
- `mount.slot_width`: 4.5 for M4, 3.4 for a tight M3 fit.
- `mount.tie_*`: zip-tie slot pairs for strapping to a tube or rib. The pair spacing should be your tube's diameter
  plus about 4 mm.
- `base.margin_left`, `base.margin_back`, `comb.outer_margin`: the plate margins. `comb.gap` sets the finger room.

Slots that would hit a standoff, the lip or the comb are dropped automatically. Mounting screws come up from below
through the base under the board: use pan heads no taller than 6 mm above the base (the lead clearance is 8 mm), or
put nuts on top.

The tray needs these measured on James's droid before it is final:

- the frame or mounting surface: hole spacing, or tube diameter and position. The default grid is generic.
- the space available: the tray is 159 x 139 mm and 19 mm tall at the comb. The DevKit's top is about
  28 mm above the bed, or more with plugs and cables (allow 25 mm above the board for XH and dupont plugs).
- where the cables run to: the comb assumes cables leave toward the front (bottom row) and the right (power). If
  they leave elsewhere, move the notches (`comb.bottom.notches`, `comb.right.notches`).
- how you reach the ESP32's USB port inside the body: it faces into the board, not out of an edge (see below).

## Board-level findings from the clearance check

The tray itself passes. These notes are about the carrier PCB, and `out/report.md` lists them every build:

- **J2 (RS485 screw terminal) faces inward.** It is placed at 180°, which puts its wire openings toward the board
  centre. They sit about 3 mm from J12 (the RS485 JST-XH alternative), so you can't feed wires into J2 easily, and
  not at all with a plug in J12. Rotating J2 to 0° in `tools/pcb/boards.py` turns the openings to the bottom edge.
  The wire then exits toward the comb, as J1 and J18 do on the right edge.
- **The ESP32 USB plug points into the board.** The DevKit's USB end is at board y = 56, pointing down the board. A
  straight micro-USB or USB-C plug held level runs into J2's screw heads (13.8 mm tall) and the J12 plug zone. In
  practice, angle the cable up over J2, or use a right-angle (up-angled) USB cable for flashing in the droid. The tray
  doesn't block it: the plug zone is 15 mm from any tray part.
