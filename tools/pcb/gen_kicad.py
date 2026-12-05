"""Write the SHADOW ESP32 PCBs as KiCad 10 projects and run ERC + DRC on them.

Run with KiCad's bundled Python (it carries the pcbnew module):
  "C:/Program Files/KiCad/10.0/bin/python.exe" tools/pcb/gen_kicad.py

Output: artifacts/pcb/<BOARD>/<BOARD>.kicad_pro / .kicad_sch / .kicad_pcb + artifacts/pcb/BOM.md.
Schematic: generated box symbols (pin numbers = footprint pad numbers), one wire stub + net label per pin.
PCB: real KiCad library footprints (plus generated header-row footprints for the modules), board outline,
mounting holes matching the chassis standoffs, nets on every pad, GND pours on both layers. Not routed.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import uuid
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import boards  # noqa: E402

import pcbnew  # noqa: E402  (KiCad's python only)

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "hardware/pcb"
KICAD = Path(r"C:\Program Files\KiCad\10.0")
FPLIB = KICAD / "share/kicad/footprints"
CLI = KICAD / "bin/kicad-cli.exe"
G = 2.54


def uid():
    return str(uuid.uuid4())


def f(v):
    return f"{v:.4f}".rstrip("0").rstrip(".")


# ----------------------------------------------------------------------------- schematic (S-expression text)
def sym_geom(dev):
    d = boards.DEVICES[dev]
    n = max(len(d["left"]), len(d["right"]), 1)
    rows = (n + 1) // 2 + 1
    return rows * G, 10.16  # half height (on grid), half width


def lib_symbol(dev):
    d = boards.DEVICES[dev]
    hh, hw = sym_geom(dev)
    s = [f'(symbol "nm:{dev}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)',
         f'(property "Reference" "{d["prefix"]}" (at 0 {f(hh + 1.27)} 0) (effects (font (size 1.27 1.27))))',
         f'(property "Value" "{dev}" (at 0 {f(-hh - 1.27)} 0) (effects (font (size 1.27 1.27))))',
         '(property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))',
         '(property "Datasheet" "" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))',
         f'(symbol "{dev}_0_1" (rectangle (start {f(-hw)} {f(hh)}) (end {f(hw)} {f(-hh)}) (stroke (width 0.254) (type default)) (fill (type background))))',
         f'(symbol "{dev}_1_1"']
    for side, plist, x, rot in (("L", d["left"], -hw - 5.08, 0), ("R", d["right"], hw + 5.08, 180)):
        for i, p in enumerate(plist):
            y = hh - (i + 1) * G
            s.append(f'(pin passive line (at {f(x)} {f(y)} {rot}) (length 5.08) (name "{p}" (effects (font (size 1.27 1.27)))) '
                     f'(number "{boards.pad_of(dev, p)}" (effects (font (size 1.27 1.27)))))')
    s.append("))")
    return "\n".join(s)


def write_schematic(b: boards.Board, out_dir: Path, sym_uuids: dict):
    root = uid()
    devs = sorted({d for d, _, _ in b.parts.values()})
    # place symbols on a grid, 5 per row
    pos, col, x, y, row_h = {}, 0, 25.4, 25.4, 0.0
    for ref, (dev, _, _) in b.parts.items():
        hh, hw = sym_geom(dev)
        if col == 5:
            col, x, y, row_h = 0, 25.4, y + row_h + 5 * G, 0.0
        pos[ref] = (x + hw + 6 * G, y + hh)
        x += 2 * hw + 14 * G
        row_h = max(row_h, 2 * hh + 3 * G)
        col += 1
    pinxy = {}
    for ref, (dev, _, _) in b.parts.items():
        d = boards.DEVICES[dev]
        hh, hw = sym_geom(dev)
        ix, iy = pos[ref]
        for i, p in enumerate(d["left"]):
            pinxy[(ref, p)] = (ix - hw - 5.08, iy - (hh - (i + 1) * G), -1)
        for i, p in enumerate(d["right"]):
            pinxy[(ref, p)] = (ix + hw + 5.08, iy - (hh - (i + 1) * G), 1)
    body = []
    for ref, (dev, value, _) in b.parts.items():
        d = boards.DEVICES[dev]
        ix, iy = pos[ref]
        su = uid()
        sym_uuids[ref] = su
        fp = d["fp"]
        fpname = f"{fp[0]}:{fp[1]}" if fp[0] != "custom" else f"nm:{fp[1]}"
        hh, _ = sym_geom(dev)
        body.append(f'(symbol (lib_id "nm:{dev}") (at {f(ix)} {f(iy)} 0) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "{su}")')
        body.append(f'(property "Reference" "{ref}" (at {f(ix)} {f(iy - hh - 1.27)} 0) (effects (font (size 1.27 1.27))))')
        body.append(f'(property "Value" "{value}" (at {f(ix)} {f(iy + hh + 1.27)} 0) (effects (font (size 1.27 1.27))))')
        body.append(f'(property "Footprint" "{fpname}" (at {f(ix)} {f(iy)} 0) (effects (font (size 1.27 1.27)) (hide yes)))')
        body.append(f'(property "Datasheet" "" (at {f(ix)} {f(iy)} 0) (effects (font (size 1.27 1.27)) (hide yes)))')
        for p in boards.pins(dev):
            body.append(f'(pin "{boards.pad_of(dev, p)}" (uuid "{uid()}"))')
        body.append(f'(instances (project "{b.name}" (path "/{root}" (reference "{ref}") (unit 1)))))')
    for name, plist in b.nets.items():
        for ref, p in plist:
            x, y, dirn = pinxy[(ref, p)]
            x2 = x + dirn * G
            body.append(f'(wire (pts (xy {f(x)} {f(y)}) (xy {f(x2)} {f(y)})) (stroke (width 0) (type default)) (uuid "{uid()}"))')
            just = "right" if dirn < 0 else "left"
            body.append(f'(label "{name}" (at {f(x2)} {f(y)} 0) (effects (font (size 1.27 1.27)) (justify {just} bottom)) (uuid "{uid()}"))')
    sch = ["(kicad_sch (version 20250610) (generator \"eeschema\") (generator_version \"10.0\")", f'(uuid "{root}")', '(paper "A2")',
           f'(title_block (title "{b.title}") (company "SHADOW ESP32") (comment 1 "generated by tools/pcb/gen_kicad.py"))',
           "(lib_symbols", *[lib_symbol(d) for d in devs], ")", *body,
           '(sheet_instances (path "/" (page "1")))', ")"]
    (out_dir / f"{b.name}.kicad_sch").write_text("\n".join(sch) + "\n", encoding="utf-8")
    return root


# ----------------------------------------------------------------------------- pcb (pcbnew API)
def mm(x, y):
    return pcbnew.VECTOR2I_MM(x, y)


def pth(fp, number, x, y, dia=1.7, drill=1.0, square=False):
    pad = pcbnew.PAD(fp)
    pad.SetNumber(number)
    pad.SetShape(pcbnew.PAD_SHAPE_RECT if square else pcbnew.PAD_SHAPE_CIRCLE)
    pad.SetAttribute(pcbnew.PAD_ATTRIB_PTH)
    pad.SetSize(mm(dia, dia))
    pad.SetDrillSize(mm(drill, drill))
    pad.SetLayerSet(pcbnew.PAD.PTHMask())
    pad.SetPosition(mm(x, y))
    fp.Add(pad)


def silk_rect(fp, w, h):
    for (x1, y1), (x2, y2) in (((-w / 2, -h / 2), (w / 2, -h / 2)), ((w / 2, -h / 2), (w / 2, h / 2)),
                               ((w / 2, h / 2), (-w / 2, h / 2)), ((-w / 2, h / 2), (-w / 2, -h / 2))):
        s = pcbnew.PCB_SHAPE(fp)
        s.SetShape(pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(mm(x1, y1))
        s.SetEnd(mm(x2, y2))
        s.SetLayer(pcbnew.F_SilkS)
        s.SetWidth(pcbnew.FromMM(0.12))
        fp.Add(s)


def custom_footprint(board, kind, dev):
    d = boards.DEVICES[dev]
    fp = pcbnew.FOOTPRINT(board)
    fp.SetFPID(pcbnew.LIB_ID("nm", kind))
    if kind == "QTPY":  # two 1x7 rows, 15.24 mm apart
        for i, p in enumerate(d["left"]):
            pth(fp, p, -7.62, -7.62 + i * G, square=(i == 0))
        for i, p in enumerate(d["right"]):
            pth(fp, p, 7.62, -7.62 + i * G)
        silk_rect(fp, 17.8, 21.0)
    elif kind == "DEVKIT30":  # two 1x15 rows, 25.4 mm apart
        for i, p in enumerate(d["left"]):
            pth(fp, p, -12.7, -17.78 + i * G, square=(i == 0))
        for i, p in enumerate(d["right"]):
            pth(fp, p, 12.7, -17.78 + i * G)
        silk_rect(fp, 27.4, 51.0)
    elif kind == "DEVKIT38":  # ESP32-DevKitC 38-pin: two 1x19 rows, 25.4 mm apart (VERIFY: some clones are 22.86)
        for i, p in enumerate(d["left"]):
            pth(fp, p, -12.7, -22.86 + i * G, square=(i == 0))
        for i, p in enumerate(d["right"]):
            pth(fp, p, 12.7, -22.86 + i * G)
        silk_rect(fp, 28.5, 55.0)
    elif kind == "MP1584":
        for p, (x, y) in {"IN+": (-9.5, -5.5), "IN-": (-9.5, 5.5), "OUT+": (9.5, -5.5), "OUT-": (9.5, 5.5)}.items():
            pth(fp, p, x, y, dia=2.0, square=(p == "IN+"))
        silk_rect(fp, 22.0, 17.0)
    elif kind == "MAX98357A_BOB":
        for i, p in enumerate(d["left"]):
            pth(fp, p, -7.62 + i * G, 6.35, square=(i == 0))
        pth(fp, "SPK+", -1.75, -7.0, dia=2.0)
        pth(fp, "SPK-", 1.75, -7.0, dia=2.0)
        silk_rect(fp, 18.0, 16.5)
    else:
        raise SystemExit(f"unknown custom footprint {kind}")
    return fp


def courtyard_box(fp):
    """(w, h, dx, dy) mm: courtyard size (fallback: copper+silk bbox) and its centre's offset from the
    footprint anchor at the current rotation. KiCad anchors many footprints at pad 1, not the centre."""
    bb = None
    try:
        fp.BuildCourtyardCaches()  # the cache is built at load time; rebuild after rotating
    except Exception:
        pass
    try:
        cb = fp.GetCourtyard(pcbnew.F_CrtYd).BBox()
        if cb.GetWidth() > 0:
            bb = cb
    except Exception:
        pass
    if bb is None:
        bb = fp.GetBoundingBox(False, False)
    pos = fp.GetPosition()
    c = bb.GetCenter()
    return (pcbnew.ToMM(bb.GetWidth()), pcbnew.ToMM(bb.GetHeight()),
            pcbnew.ToMM(c.x - pos.x), pcbnew.ToMM(c.y - pos.y))


def relax(items, inside, margin=1.0, iters=4000):
    """items: {ref: [x, y, w, h, fixed]} centres; push overlapping boxes apart, keep inside(x, y, w, h)."""
    keys = list(items)
    for _ in range(iters):
        moved = False
        for i, a in enumerate(keys):
            for b_ in keys[i + 1:]:
                A, B = items[a], items[b_]
                dx, dy = B[0] - A[0], B[1] - A[1]
                if abs(dx) < 1e-6 and abs(dy) < 1e-6:
                    dx = 0.01 * (1 + i)  # coincident centres: break the tie deterministically
                ox = (A[2] + B[2]) / 2 + margin - abs(dx)
                oy = (A[3] + B[3]) / 2 + margin - abs(dy)
                if ox > 0 and oy > 0:
                    moved = True
                    if ox < oy:
                        sx = ox / 2 * (1 if dx >= 0 else -1)
                        sy = 0.0
                    else:
                        sx = 0.0
                        sy = oy / 2 * (1 if dy >= 0 else -1)
                    # area-weighted: small parts yield to big modules; fixed items never move
                    aA, aB = A[2] * A[3], B[2] * B[3]
                    fA = 0.0 if A[4] else (1.0 if B[4] else aB / (aA + aB))
                    fB = 0.0 if B[4] else (1.0 if A[4] else aA / (aA + aB))
                    A[0] -= 2 * sx * fA
                    A[1] -= 2 * sy * fA
                    B[0] += 2 * sx * fB
                    B[1] += 2 * sy * fB
        for it in items.values():
            if not it[4]:
                it[0], it[1] = inside(it[0], it[1], it[2], it[3])
        if not moved:
            break
    left = []
    for i, a in enumerate(keys):
        for b_ in keys[i + 1:]:
            A, B = items[a], items[b_]
            if (A[2] + B[2]) / 2 - abs(B[0] - A[0]) > 0.05 and (A[3] + B[3]) / 2 - abs(B[1] - A[1]) > 0.05:
                left.append((a, b_))
    return left


def shelf_pack(b, fps, items, m=1.0, edge=1.2, corner=7.5):
    """Deterministic placement for rectangular boards: edge-hinted parts (connectors) line their edge,
    rotated so their long side runs along it; everything else goes into shelves from the top-left of
    the remaining interior, in the order the board added them. Reports overflow instead of overlapping."""
    _, W, H = b.outline
    bands = {"top": 0.0, "bottom": 0.0, "left": 0.0, "right": 0.0}

    def size_at(ref, rot):
        fp, _, _ = fps[ref]
        fp.SetOrientationDegrees(rot)
        fp.SetPosition(mm(0, 0))
        w, h, dx, dy = courtyard_box(fp)
        fps[ref] = (fp, dx, dy)
        return w, h

    # edge bands
    for side in ("bottom", "top", "left", "right"):
        refs = [r for r, e in b.edges.items() if e == side]
        if not refs:
            continue
        along = W if side in ("top", "bottom") else H
        cursor, thick = corner, 0.0
        for ref in refs:
            rot0 = b.parts[ref][2][2]
            w, h = size_at(ref, rot0)
            # long side along the edge
            if side in ("left", "right") and w > h:
                w, h = size_at(ref, rot0 + 90)
            elif side in ("top", "bottom") and h > w:
                w, h = size_at(ref, rot0 + 90)
            L, T = (w, h) if side in ("top", "bottom") else (h, w)
            if cursor + L > along - corner:
                print(f"  {b.name}: {side} edge overflow at {ref} ({cursor + L:.1f} > {along - corner:.1f} mm)")
            c_along = cursor + L / 2
            c_across = edge + T / 2
            if side == "bottom":
                items[ref][0], items[ref][1] = c_along, H - c_across
            elif side == "top":
                items[ref][0], items[ref][1] = c_along, c_across
            elif side == "left":
                items[ref][0], items[ref][1] = c_across, c_along
            else:
                items[ref][0], items[ref][1] = W - c_across, c_along
            items[ref][2], items[ref][3] = w, h
            cursor += L + m
            thick = max(thick, T)
        bands[side] = thick + m
    # interior shelves
    x0, y0 = edge + bands["left"], edge + bands["top"]
    x1, y1 = W - edge - bands["right"], H - edge - bands["bottom"]
    if not any(b.edges.get(r) == "top" for r in b.parts):
        y0 = max(y0, corner)  # corner holes
    x, y, shelf_h = x0 + (corner if bands["left"] == 0 and bands["top"] == 0 else 0), y0, 0.0
    for ref in b.parts:
        if ref in b.edges:
            continue
        w, h = items[ref][2], items[ref][3]
        if x + w > x1 + 1e-6:
            x, y, shelf_h = x0, y + shelf_h + m, 0.0
        if y + h > y1 + 1e-6:
            print(f"  {b.name}: interior overflow at {ref}: needs {y + h - y1:.1f} mm more height")
        items[ref][0], items[ref][1] = x + w / 2, y + h / 2
        x += w + m
        shelf_h = max(shelf_h, h)


RULES = {"track": 0.35, "clearance": 0.2, "via": 0.7, "via_drill": 0.35, "min_track": 0.2, "min_via": 0.6, "edge": 0.3}


def apply_rules(board):
    """Board constraints + default netclass: Freerouting reads these from the DSN, DRC enforces them."""
    ds = board.GetDesignSettings()
    ds.m_TrackMinWidth = pcbnew.FromMM(RULES["min_track"])
    ds.m_MinClearance = pcbnew.FromMM(RULES["clearance"])
    ds.m_ViasMinSize = pcbnew.FromMM(RULES["min_via"])
    ds.m_CopperEdgeClearance = pcbnew.FromMM(RULES["edge"])
    nc = ds.m_NetSettings.GetDefaultNetclass()
    nc.SetTrackWidth(pcbnew.FromMM(RULES["track"]))
    nc.SetClearance(pcbnew.FromMM(RULES["clearance"]))
    nc.SetViaDiameter(pcbnew.FromMM(RULES["via"]))
    nc.SetViaDrill(pcbnew.FromMM(RULES["via_drill"]))


def write_pcb(b: boards.Board, out_dir: Path, sym_uuids: dict, root: str):
    board = pcbnew.BOARD()
    nets = {}
    for name in b.nets:
        ni = pcbnew.NETINFO_ITEM(board, name)
        board.Add(ni)
        nets[name] = ni
    pad_net = {}
    for name, plist in b.nets.items():
        for ref, p in plist:
            pad_net[(ref, boards.pad_of(b.parts[ref][0], p))] = name
    fps, items = {}, {}
    for ref, (dev, value, (x, y, rot)) in b.parts.items():
        lib, name = boards.DEVICES[dev]["fp"]
        if lib == "custom":
            fp = custom_footprint(board, name, dev)
        else:
            fp = pcbnew.FootprintLoad(str(FPLIB / f"{lib}.pretty"), name)
            if fp is None:
                raise SystemExit(f"{b.name}: footprint {lib}:{name} not found")
        fp.SetReference(ref)
        fp.SetValue(value)
        fp.SetPath(pcbnew.KIID_PATH(f"/{root}/{sym_uuids[ref]}"))
        board.Add(fp)
        fp.SetOrientationDegrees(rot)
        fp.SetPosition(mm(0, 0))          # measure the courtyard at the origin: offset = local centre
        w, h, dx, dy = courtyard_box(fp)
        fp.SetPosition(mm(x, y))
        fps[ref] = (fp, dx, dy)
        manual = getattr(b, "manual", False)
        # manual boards give courtyard centres and never move; packed boards relax on courtyard centres
        items[ref] = [x, y, w, h, True] if manual else [x + dx, y + dy, w, h, False]
    hole_box = 4.6 if "2.2mm" in b.hole_fp else 5.6  # courtyard of the MountingHole footprint + a little
    for i, (hx, hy) in enumerate(b.holes, 1):
        items[f"H{i}"] = [hx, hy, hole_box, hole_box, True]
    if b.outline[0] == "rect" and not getattr(b, "manual", False):
        shelf_pack(b, fps, items)
    edge = 1.2
    if b.outline[0] == "rect":
        _, W, Hh = b.outline

        def inside(x, y, w, h):
            return (min(max(x, w / 2 + edge), W - w / 2 - edge), min(max(y, h / 2 + edge), Hh - h / 2 - edge))
    else:
        _, R = b.outline
        import math

        def inside(x, y, w, h):
            for _ in range(20):
                worst = max(math.hypot(x + sx * w / 2 - R, y + sy * h / 2 - R) for sx in (-1, 1) for sy in (-1, 1))
                if worst <= R - edge:
                    break
                d = math.hypot(x - R, y - R) or 1e-6
                k = (worst - (R - edge))
                x, y = x - (x - R) / d * k, y - (y - R) / d * k
            return x, y
    residual = relax(items, inside, margin=0.6)
    if residual:
        print(f"  {b.name}: placement still overlaps: {residual}")
    for ref, (fp, dx, dy) in fps.items():
        x, y = items[ref][0] - dx, items[ref][1] - dy
        fp.SetPosition(mm(x, y))  # orientation already set (packer may have rotated edge parts)
        for pad in fp.Pads():
            n = pad_net.get((ref, pad.GetNumber()))
            if n:
                pad.SetNet(nets[n])
    for i, (hx, hy) in enumerate(b.holes, 1):
        fp = pcbnew.FootprintLoad(str(FPLIB / "MountingHole.pretty"), b.hole_fp)
        fp.SetReference(f"H{i}")
        fp.SetValue(b.hole_fp)
        board.Add(fp)
        fp.SetPosition(mm(hx, hy))
    # outline
    if b.outline[0] == "rect":
        _, w, h = b.outline
        pts = [(0, 0), (w, 0), (w, h), (0, h)]
        for (x1, y1), (x2, y2) in zip(pts, pts[1:] + pts[:1]):
            s = pcbnew.PCB_SHAPE(board)
            s.SetShape(pcbnew.SHAPE_T_SEGMENT)
            s.SetStart(mm(x1, y1))
            s.SetEnd(mm(x2, y2))
            s.SetLayer(pcbnew.Edge_Cuts)
            s.SetWidth(pcbnew.FromMM(0.1))
            board.Add(s)
        zi = RULES["edge"] + 0.3
        zone_pts = [(zi, zi), (w - zi, zi), (w - zi, h - zi), (zi, h - zi)]
    else:
        _, r = b.outline
        s = pcbnew.PCB_SHAPE(board)
        s.SetShape(pcbnew.SHAPE_T_CIRCLE)
        s.SetCenter(mm(r, r))
        s.SetEnd(mm(2 * r, r))
        s.SetLayer(pcbnew.Edge_Cuts)
        s.SetWidth(pcbnew.FromMM(0.1))
        board.Add(s)
        import math
        zi = RULES["edge"] + 0.3
        zone_pts = [(r + (r - zi) * math.cos(a), r + (r - zi) * math.sin(a)) for a in [i * math.pi / 18 for i in range(36)]]
    # keep-out rule areas (e.g. under a module antenna): no copper, tracks or vias on any copper layer
    for (kx0, ky0, kx1, ky1) in getattr(b, "keepouts", []):
        z = pcbnew.ZONE(board)
        z.SetIsRuleArea(True)
        z.SetDoNotAllowZoneFills(True)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False)
        z.SetLayerSet(pcbnew.LSET.AllCuMask())
        ol = z.Outline()
        ol.NewOutline()
        for x, y in ((kx0, ky0), (kx1, ky0), (kx1, ky1), (kx0, ky1)):
            ol.Append(pcbnew.FromMM(x), pcbnew.FromMM(y))
        board.Add(z)
    # silkscreen labels
    for (lx, ly, text, size) in getattr(b, "labels", []):
        tx = pcbnew.PCB_TEXT(board)
        tx.SetText(text)
        tx.SetPosition(mm(lx, ly))
        tx.SetLayer(pcbnew.F_SilkS)
        tx.SetTextSize(pcbnew.VECTOR2I(pcbnew.FromMM(size), pcbnew.FromMM(size)))
        tx.SetTextThickness(pcbnew.FromMM(size * 0.15))
        board.Add(tx)
    # GND pours on both layers
    if "GND" in nets:
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            z = pcbnew.ZONE(board)
            z.SetLayer(layer)
            z.SetNet(nets["GND"])
            z.SetIsFilled(False)
            z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)  # solid: no starved thermals on crowded pads
            z.SetLocalClearance(pcbnew.FromMM(0.3))
            z.SetMinThickness(pcbnew.FromMM(0.25))
            ol = z.Outline()
            ol.NewOutline()
            for x, y in zone_pts:
                ol.Append(pcbnew.FromMM(x), pcbnew.FromMM(y))
            board.Add(z)
        pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    apply_rules(board)  # last: settings applied to a fresh BOARD() before nets/footprints did not persist
    board.SynchronizeNetsAndNetClasses(False)
    tb = board.GetTitleBlock()
    tb.SetTitle(b.title)
    tb.SetComment(0, "generated by tools/pcb/gen_kicad.py - not routed")
    path = out_dir / f"{b.name}.kicad_pcb"
    pcbnew.SaveBoard(str(path), board)
    return path


def write_project(b: boards.Board, out_dir: Path):
    pro = {"board": {"design_settings": {"rules": {"min_clearance": RULES["clearance"], "min_track_width": RULES["min_track"],
                                                   "min_via_diameter": RULES["min_via"], "min_via_drill": 0.3, "min_copper_edge_clearance": RULES["edge"]}}},
           "net_settings": {"classes": [{"name": "Default", "clearance": RULES["clearance"], "track_width": RULES["track"],
                                         "via_diameter": RULES["via"], "via_drill": RULES["via_drill"], "diff_pair_width": 0.2,
                                         "diff_pair_gap": 0.25, "diff_pair_via_gap": 0.25, "microvia_diameter": 0.3,
                                         "microvia_drill": 0.1, "wire_width": 6, "bus_width": 12, "line_style": 0,
                                         "pcb_color": "rgba(0, 0, 0, 0.000)", "schematic_color": "rgba(0, 0, 0, 0.000)"}],
                            "meta": {"version": 4}},
           "meta": {"filename": f"{b.name}.kicad_pro", "version": 3}, "schematic": {"legacy_lib_dir": "", "legacy_lib_list": []},
           "text_variables": {}}
    (out_dir / f"{b.name}.kicad_pro").write_text(json.dumps(pro, indent=2), encoding="utf-8")


def run_checks(b: boards.Board, out_dir: Path):
    summary = {}
    for kind, args in (("erc", ["sch", "erc", str(out_dir / f"{b.name}.kicad_sch")]),
                       ("drc", ["pcb", "drc", str(out_dir / f"{b.name}.kicad_pcb")])):
        rep = out_dir / f"{b.name}.{kind}.json"
        r = subprocess.run([str(CLI), *args, "--format", "json", "--severity-all", "-o", str(rep)], capture_output=True, text=True)
        if r.returncode != 0 and not rep.exists():
            summary[kind] = f"FAILED: {r.stderr.strip()[:200]}"
            continue
        data = json.loads(rep.read_text(encoding="utf-8"))
        counts = {}
        for v in data.get("violations", []) + data.get("unconnected_items", []) + data.get("schematic_parity", []):
            key = f'{v.get("severity")}:{v.get("type")}'
            counts[key] = counts.get(key, 0) + 1
        if kind == "drc":
            for sheet in data.get("sheets", []):
                for v in sheet.get("violations", []):
                    key = f'{v.get("severity")}:{v.get("type")}'
                    counts[key] = counts.get(key, 0) + 1
        summary[kind] = counts
    return summary


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for mk in boards.ALL_BOARDS:
        b = mk()
        nparts, nnets = b.check()
        out_dir = OUT / b.name
        out_dir.mkdir(exist_ok=True)
        for stale in ("unrouted.kicad_pcb", "dsn", "ses"):  # a regenerated board is unrouted again
            (out_dir / f"{b.name}.{stale}").unlink(missing_ok=True)
        sym_uuids = {}
        root = write_schematic(b, out_dir, sym_uuids)
        write_pcb(b, out_dir, sym_uuids, root)
        write_project(b, out_dir)
        checks = run_checks(b, out_dir)
        print(f"{b.name:12s} {nparts:3d} parts {nnets:3d} nets  ERC {checks['erc']}  DRC {checks['drc']}")
    (OUT / "BOM.md").write_text(boards.BOM_NOTES, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
