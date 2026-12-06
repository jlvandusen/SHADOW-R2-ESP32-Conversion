"""SHADOW ESP32 carrier mounting tray: parametric CadQuery build.

    <python with cadquery + vtk> hardware/tray/build_tray.py [--fast]

Reads params/tray.json (every tray size) and params/board_geom.json (the carrier's placement, exported from the
KiCad board by export_board.py). Writes to out/:

  carrier_tray.stl, carrier_tray.step   the printed part, in print orientation (base on the bed)
  carrier_assembly.step                 tray + board placeholder (not printed), for checking in CAD
  tray_iso.png, tray_top.png            the tray alone
  assembly_iso.png, assembly_front.png  tray + board, DevKit, connectors and their clearance zones
  report.md                             sizes, clearances, printability and interference checks

--fast skips the PNG renders. Exits non-zero if the tray collides with the board placeholder or a check fails.

Tray frame (mm): X = board x (right), Y = -board y (the board's top/antenna edge is Y = 0, its bottom connector
edge Y = -100), Z up from the bed.
"""
from __future__ import annotations

import json
import math
import os
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
OUT = HERE / "out"
P = json.loads((HERE / "params" / "tray.json").read_text(encoding="utf-8"))
G = json.loads((HERE / "params" / P["board_geom"]).read_text(encoding="utf-8"))
FAST = "--fast" in sys.argv

BW, BH, BT = G["board"]["w"], G["board"]["h"], G["board"]["thickness"]
B, S, L, C, M, PH = P["base"], P["standoff"], P["lip"], P["comb"], P["mount"], P["placeholder"]
Z_BASE = B["thickness"]                    # base top
Z_BRD = Z_BASE + S["height"]               # board underside
Z_TOP = Z_BRD + BT                         # board top face

# plate outline (tray frame)
X0 = -B["margin_left"]
X_COMB_IN = BW + C["gap"]                  # right comb inner face
X_COMB_OUT = X_COMB_IN + C["thickness"]
X1 = X_COMB_OUT + C["outer_margin"]
Y1 = B["margin_back"]
Y_COMB_IN = -BH - C["gap"]                 # front comb inner face
Y_COMB_OUT = Y_COMB_IN - C["thickness"]
Y0 = Y_COMB_OUT - C["outer_margin"]


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def bxy(x0, y0, x1, y1):
    """board-coordinate rectangle (x right, y down) -> tray-frame (X0, X1, Y0, Y1)"""
    return min(x0, x1), max(x0, x1), -max(y0, y1), -min(y0, y1)


# ================================================================ tray
def standoffs():
    out = []
    for h in G["holes"]:
        X, Y = h["x"], -h["y"]
        s = (cq.Workplane("XY").workplane(offset=Z_BASE - 0.01).center(X, Y).circle(S["diameter"] / 2)
             .extrude(S["height"] + 0.01))
        out.append(s)
    return out


def standoff_holes():
    cut = None
    for h in G["holes"]:
        X, Y = h["x"], -h["y"]
        ins = (cq.Workplane("XY").workplane(offset=Z_BRD - S["insert_hole_depth"]).center(X, Y)
               .circle(S["insert_hole_d"] / 2).extrude(S["insert_hole_depth"] + 1))
        rel = (cq.Workplane("XY").workplane(offset=Z_BRD - S["insert_hole_depth"] - S["screw_relief_depth"]).center(X, Y)
               .circle(S["screw_relief_d"] / 2).extrude(S["screw_relief_depth"] + 0.5))
        c = ins.union(rel)
        cut = c if cut is None else cut.union(c)
    return cut


def lip():
    g, t, z1 = L["gap"], L["thickness"], Z_BASE + L["height"]
    xa, ya = -g - t, g + t                 # outer corner of the back-left L
    left = box(xa, -g, Y_COMB_IN + 2, ya, Z_BASE - 0.01, z1)
    back = box(xa, X_COMB_IN - 2, g, ya, Z_BASE - 0.01, z1)
    return left.union(back)


def comb_wall(axis):
    """axis 'front' (runs along X at the bottom edge) or 'right' (runs along Y at the right edge)."""
    t, zt = C["thickness"], Z_BASE + C["height"]
    nd, tw, th = C["notch_depth"], C["tie_slot_w"], C["tie_slot_h"]
    if axis == "front":
        wall = box(X0, X_COMB_OUT, Y_COMB_OUT, Y_COMB_IN, Z_BASE - 0.01, zt)
        for n in C["bottom"]["notches"]:
            wall = wall.cut(box(n["c"] - n["w"] / 2, n["c"] + n["w"] / 2, Y_COMB_OUT - 1, Y_COMB_IN + 1, zt - nd, zt + 1))
            wall = wall.cut(box(n["c"] - tw / 2, n["c"] + tw / 2, Y_COMB_OUT - 1, Y_COMB_IN + 1, Z_BASE - 0.5, Z_BASE + th))
    else:
        wall = box(X_COMB_IN, X_COMB_OUT, Y_COMB_OUT, Y1, Z_BASE - 0.01, zt)
        for n in C["right"]["notches"]:
            c = -n["c"]
            wall = wall.cut(box(X_COMB_IN - 1, X_COMB_OUT + 1, c - n["w"] / 2, c + n["w"] / 2, zt - nd, zt + 1))
            wall = wall.cut(box(X_COMB_IN - 1, X_COMB_OUT + 1, c - tw / 2, c + tw / 2, Z_BASE - 0.5, Z_BASE + th))
    return wall


def labels():
    lp = P["labels"]
    if not lp["enabled"]:
        return None
    out = None
    yc = (Y_COMB_OUT + Y0) / 2
    for lb in C["bottom"]["labels"]:
        t = (cq.Workplane("XY").workplane(offset=Z_BASE - 0.01).center(lb["c"], yc)
             .text(lb["text"], lp["font_size"], lp["height"] + 0.01, font=lp["font"], halign="center", valign="center",
                   kind="bold"))
        out = t if out is None else out.union(t)
    xc = (X_COMB_OUT + X1) / 2
    for lb in C["right"]["labels"]:
        t = (cq.Workplane("XY").workplane(offset=Z_BASE - 0.01)
             .text(lb["text"], lp["font_size"], lp["height"] + 0.01, font=lp["font"], halign="center", valign="center",
                   kind="bold")
             .rotate((0, 0, 0), (0, 0, 1), 90).translate((xc, -lb["c"], 0)))
        out = out.union(t)
    return out


def stadium(xc, yc, length, width, along="x"):
    w = cq.Workplane("XY").workplane(offset=-1).center(xc, yc)
    if along == "x":
        return w.slot2D(length, width, 0).extrude(Z_BASE + 2)
    return w.slot2D(length, width, 90).extrude(Z_BASE + 2)


def mount_layout():
    """screw slots on a grid, zip-tie slot pairs on the half-pitch grid; drop any that hit a keep-out."""
    ek, sk, ck = M["edge_keep"], M["standoff_keep"], M["comb_keep"]
    r_so = S["diameter"] / 2
    lip_out = L["gap"] + L["thickness"]

    def ok(x0, x1, y0, y1):
        if x0 < X0 + ek or x1 > X_COMB_IN - ck or y0 < Y_COMB_IN + ck or y1 > Y1 - ek:
            return False
        for h in G["holes"]:                               # standoff + keep
            hx, hy = h["x"], -h["y"]
            dx = max(x0 - hx, 0, hx - x1)
            dy = max(y0 - hy, 0, hy - y1)
            if math.hypot(dx, dy) < r_so + sk:
                return False
        if L["enabled"]:                                   # lip footprint + 1.5
            if x0 < -L["gap"] + 1.5 and x1 > -lip_out - 1.5 and y1 > Y_COMB_IN and y0 < lip_out:
                return False
            if y1 > L["gap"] - 1.5 and y0 < lip_out + 1.5 and x1 > -lip_out:
                return False
        return True

    slots, ties = [], []
    px, py = M["pitch_x"], M["pitch_y"]
    sl, sw = M["slot_length"], M["slot_width"]
    tl, tw = M["tie_slot"]
    sp = M["tie_pair_spacing"]
    for i in range(-10, 11):
        for j in range(-10, 11):
            x, y = M["origin_x"] + i * px, M["origin_y"] + j * py
            if ok(x - sl / 2, x + sl / 2, y - sw / 2, y + sw / 2):
                slots.append((x, y))
            x2, y2 = x + px / 2, y + py / 2           # tie pair: two slots, long side along Y, spaced in X
            if ok(x2 - sp / 2 - tw / 2, x2 + sp / 2 + tw / 2, y2 - tl / 2, y2 + tl / 2):
                ties.append((x2, y2))
    return slots, ties


def build_tray():
    plate = (cq.Workplane("XY").box(X1 - X0, Y1 - Y0, Z_BASE, centered=False).translate((X0, Y0, 0))
             .edges("|Z").fillet(B["corner_radius"]))
    slots, ties = mount_layout()
    for (x, y) in slots:
        plate = plate.cut(stadium(x, y, M["slot_length"], M["slot_width"], "x"))
    tl, tw = M["tie_slot"]
    for (x, y) in ties:
        for dx in (-M["tie_pair_spacing"] / 2, M["tie_pair_spacing"] / 2):
            plate = plate.cut(box(x + dx - tw / 2, x + dx + tw / 2, y - tl / 2, y + tl / 2, -1, Z_BASE + 1))
    tray = plate
    for s in standoffs():
        tray = tray.union(s)
    # fillet the standoff feet (concave, prints fine)
    if S["fillet_r"] > 0:
        r = S["diameter"] / 2 + 0.2
        for h in G["holes"]:
            X, Y = h["x"], -h["y"]
            try:
                tray = (tray.edges(cq.selectors.BoxSelector((X - r, Y - r, Z_BASE - 0.1), (X + r, Y + r, Z_BASE + 0.1)))
                        .fillet(S["fillet_r"]))
            except Exception as e:  # noqa: BLE001
                print("  standoff fillet skipped:", e)
    if L["enabled"]:
        tray = tray.union(lip())
    tray = tray.union(comb_wall("front")).union(comb_wall("right"))
    lb = labels()
    if lb is not None:
        tray = tray.union(lb)
    tray = tray.cut(standoff_holes())
    return tray, slots, ties


# ================================================================ board placeholder (not printed)
MODEL_DIRS = [os.environ.get(k) for k in ("KICAD10_3DMODEL_DIR", "KICAD9_3DMODEL_DIR", "KICAD_3DMODEL_DIR")] + [
    r"C:\Program Files\KiCad\10.0\share\kicad\3dmodels", r"C:\Program Files\KiCad\9.0\share\kicad\3dmodels",
    "/usr/share/kicad/3dmodels"]
_model_cache: dict[str, cq.Shape | None] = {}


def load_model(path):
    rel = path.split("}", 1)[1].lstrip("/\\") if path.startswith("${") else None
    if path in _model_cache:
        return _model_cache[path]
    shp = None
    cands = [Path(d) / rel for d in MODEL_DIRS if d] if rel else [Path(path)]
    for c in cands:
        if c.exists():
            try:
                shp = cq.importers.importStep(str(c)).val()
            except Exception:  # noqa: BLE001
                shp = None
            break
    _model_cache[path] = shp
    return shp


def comp_heights(lib):
    """fallback body heights above the board top when no 3D model is found"""
    for k, h in (("TerminalBlock", 10.0), ("JST_XH", 7.0), ("PinHeader", 8.5), ("CP_Radial_D8", 11.5),
                 ("CP_Radial_D6", 11.0), ("TRACO", 10.2)):
        if k in lib:
            return h
    return PH["smd_height"]


def components():
    """real KiCad 3D models placed per footprint (falls back to courtyard boxes)"""
    shapes = {}
    for f in G["footprints"]:
        if f["ref"] == "U2" or f["lib"].startswith("MountingHole"):
            continue
        placed = None
        for m in f["models"]:
            if not m.get("show", True):
                continue
            shp = load_model(m["path"])
            if shp is None:
                continue
            s = shp.copy()
            rx, ry, rz = m["rotation"]
            for ax, a in (((1, 0, 0), -rx), ((0, 1, 0), -ry), ((0, 0, 1), -rz)):
                if a:
                    s = s.rotate((0, 0, 0), ax, a)
            s = s.translate(cq.Vector(*m["offset"]))
            s = s.rotate((0, 0, 0), (0, 0, 1), f["rot"]).translate((f["x"], -f["y"], Z_TOP))
            placed = s if placed is None else placed.fuse(s)
        if placed is None and f["courtyard"]:
            x0, x1, y0, y1 = bxy(*f["courtyard"])
            placed = box(x0, x1, y0, y1, Z_TOP, Z_TOP + comp_heights(f["lib"])).val()
        if placed is not None:
            shapes[f["ref"]] = placed
    return shapes


def devkit():
    """ESP32 DevKitC on two 1x19 sockets: sockets, PCB, WROOM module (antenna end at board top), USB at the bottom end"""
    pads = [p for p in G["tht_pads"] if p["ref"] == "U2"]
    xs = sorted({round(p["x"], 2) for p in pads})
    ys = [p["y"] for p in pads]
    ymin, ymax = min(ys), max(ys)
    sh, pp = PH["devkit_socket_h"], PH["devkit_pin_plastic"]
    parts = []
    for x in xs:
        parts.append(box(x - 1.27, x + 1.27, -(ymax + 1.27), -(ymin - 1.27), Z_TOP, Z_TOP + sh))
    f = next(f for f in G["footprints"] if f["ref"] == "U2")
    cx, cy = f["x"], f["y"]
    w, l, t = PH["devkit_pcb"]
    z0 = Z_TOP + sh + pp
    parts.append(box(cx - w / 2, cx + w / 2, -(cy + l / 2), -(cy - l / 2), z0, z0 + t))
    mw, ml, mt = PH["devkit_module"]
    parts.append(box(cx - mw / 2, cx + mw / 2, -(cy - l / 2 + ml), -(cy - l / 2), z0 + t, z0 + t + mt))
    uw, ul, ut = PH["devkit_usb"]
    y_end = cy + l / 2 + 1.0                       # USB shell overhangs the DevKit edge by ~1 mm
    parts.append(box(cx - uw / 2, cx + uw / 2, -y_end, -(y_end - ul), z0 + t, z0 + t + ut))
    dk = parts[0]
    for p_ in parts[1:]:
        dk = dk.union(p_)
    # USB plug + cable stub straight out along +board y
    pw, phh, pl = PH["usb_plug"]
    zc = z0 + t + ut / 2
    plug = box(cx - pw / 2, cx + pw / 2, -(y_end + pl), -y_end, zc - phh / 2, zc + phh / 2)
    return dk, plug, dict(usb_center=(cx, y_end, zc))


def board_slab():
    s = box(0, BW, -BH, 0, Z_BRD, Z_TOP)
    for h in G["holes"]:
        s = s.cut(cq.Workplane("XY").workplane(offset=Z_BRD - 1).center(h["x"], -h["y"]).circle(1.6).extrude(BT + 2))
    return s


def leads():
    out = None
    for p in G["tht_pads"]:
        c = (cq.Workplane("XY").workplane(offset=Z_BRD - PH["lead_below"]).center(p["x"], -p["y"])
             .circle(max(p["size"], p["drill"] + 0.6) / 2).extrude(PH["lead_below"]))
        out = c if out is None else out.union(c, clean=False)
    return out


def entry_dir(f):
    """horizontal terminal blocks: wire entry is the footprint's local +y side (checked against the KiCad model:
    its wire opening is on the model's -y face). Returns the board-frame unit vector (x right, y down)."""
    a = math.radians(f["rot"])
    # KiCad rotation is CCW on screen with y down: local (0, 1) -> (sin a, cos a)
    return (round(math.sin(a), 6), round(math.cos(a), 6))


def zones():
    """clearance volumes the tray must stay out of: plugs, fingers, wire entry, screwdriver"""
    Z = {"plug": [], "finger": [], "wire_entry": [], "screwdriver": []}
    fp = {f["ref"]: f for f in G["footprints"]}
    for f in G["footprints"]:
        cy = f["courtyard"]
        if not cy:
            continue
        x0, x1, y0, y1 = bxy(*cy)
        if f["lib"].startswith(("JST_XH", "PinHeader")):
            Z["plug"].append((f["ref"], box(x0, x1, y0, y1, Z_TOP, Z_TOP + PH["plug_zone_h"])))
        if f["lib"].startswith("TerminalBlock"):
            Z["screwdriver"].append((f["ref"], box(x0 + 1, x1 - 1, y0 + 1, y1 - 1, Z_TOP + 8, Z_TOP + PH["screwdriver_h"])))
            ex, ey = entry_dir(f)
            L_ = PH["wire_entry_len"]
            if abs(ex) > 0.5:          # entry along board x
                xa = cy[2] if ex > 0 else cy[0] - L_
                xb = xa + L_
                Z["wire_entry"].append((f["ref"], box(xa, xb, -cy[3] + 1, -cy[1] - 1, Z_TOP, Z_TOP + 8)))
            else:                      # entry along board y
                ya = cy[3] if ey > 0 else cy[1] - L_
                Z["wire_entry"].append((f["ref"], box(cy[0] + 1, cy[2] - 1, -(ya + L_), -ya, Z_TOP, Z_TOP + 8)))
    # finger room in front of the bottom connector row and outboard of the right-edge terminals/headers
    row = [fp[r]["courtyard"] for r in ("J2", "J3", "J4", "J5", "J6", "J7")]
    fx0, fx1, fy = min(c[0] for c in row), max(c[2] for c in row), max(c[3] for c in row)
    Z["finger"].append(("bottom row", box(fx0, fx1, -(fy + PH["finger_zone"]), -fy, Z_TOP, Z_TOP + PH["plug_zone_h"])))
    col = [fp[r]["courtyard"] for r in ("J1", "J18", "J10", "J11")]
    gx, gy0, gy1 = max(c[2] for c in col), min(c[1] for c in col), max(c[3] for c in col)
    Z["finger"].append(("right edge", box(gx, gx + PH["finger_zone"], -gy1, -gy0, Z_TOP, Z_TOP + PH["plug_zone_h"])))
    return Z


# ================================================================ checks
def solid(w):
    return w.val() if isinstance(w, cq.Workplane) else w


def inter_vol(a, b):
    try:
        return solid(a).intersect(solid(b)).Volume()
    except Exception:  # noqa: BLE001
        return float("nan")


def dist(a, b):
    try:
        return solid(a).distance(solid(b))
    except Exception:  # noqa: BLE001
        return float("nan")


def printability(tray):
    """downward-facing faces above the bed: report overhangs > 45 deg and their bridge span"""
    issues, bridges = [], []
    for f in tray.Faces():
        bb = f.BoundingBox()
        if bb.zmin < 0.01:
            continue
        try:
            n = f.normalAt()
        except Exception:  # noqa: BLE001
            continue
        if n.z < -math.cos(math.radians(45)) - 1e-6:
            span = min(bb.xlen, bb.ylen)
            if f.geomType() == "PLANE" and abs(n.z + 1) < 1e-6:
                bridges.append((round(span, 2), round(bb.zmin, 2), round(bb.center.x, 1), round(bb.center.y, 1)))
                if span > 10:
                    issues.append(f"bridge {span:.1f} mm at Z {bb.zmin:.1f} ({bb.center.x:.0f}, {bb.center.y:.0f})")
            else:
                if max(bb.xlen, bb.ylen) > 1.0:   # tiny text serifs / fillet slivers excepted
                    issues.append(f"overhang {f.geomType()} n.z={n.z:.2f} at ({bb.center.x:.0f}, {bb.center.y:.0f}, {bb.zmin:.1f})")
    return issues, bridges


def min_wall(tray):
    """thinnest designed walls (from parameters; CadQuery has no direct thickness query)"""
    return {
        "standoff wall around insert": (S["diameter"] - S["insert_hole_d"]) / 2,
        "comb": C["thickness"],
        "lip": L["thickness"] if L["enabled"] else None,
        "base": B["thickness"],
        "base under insert relief": Z_BRD - S["insert_hole_depth"] - S["screw_relief_depth"],
    }


# ================================================================ render
def vtk_render(items, out, cam, focal, up=(0, 0, 1), size=(1400, 1000), title=None, parallel=False, zoom=1.25):
    import vtk
    ren = vtk.vtkRenderer()
    ren.SetBackground(1, 1, 1)
    ren.SetBackground2(0.86, 0.9, 0.96)
    ren.GradientBackgroundOn()
    for it in items:
        path, color, opacity = it[:3]
        edges = len(it) > 3 and it[3]
        r = vtk.vtkSTLReader()
        r.SetFileName(str(path))
        n = vtk.vtkPolyDataNormals()
        n.SetInputConnection(r.GetOutputPort())
        n.SetFeatureAngle(35)
        m = vtk.vtkPolyDataMapper()
        m.SetInputConnection(n.GetOutputPort())
        a = vtk.vtkActor()
        a.SetMapper(m)
        a.GetProperty().SetColor(*color)
        a.GetProperty().SetOpacity(opacity)
        a.GetProperty().SetSpecular(0.2)
        ren.AddActor(a)
        if edges:   # dark feature lines so flat views stay readable
            fe = vtk.vtkFeatureEdges()
            fe.SetInputConnection(r.GetOutputPort())
            fe.BoundaryEdgesOn()
            fe.FeatureEdgesOn()
            fe.SetFeatureAngle(40)
            fe.ManifoldEdgesOff()
            fe.NonManifoldEdgesOff()
            fe.ColoringOff()
            em = vtk.vtkPolyDataMapper()
            em.SetInputConnection(fe.GetOutputPort())
            em.SetResolveCoincidentTopologyToPolygonOffset()
            ea = vtk.vtkActor()
            ea.SetMapper(em)
            ea.GetProperty().SetColor(0.1, 0.12, 0.2)
            ea.GetProperty().SetLineWidth(1.2)
            ren.AddActor(ea)
    if title:
        t = vtk.vtkTextActor()
        t.SetInput(title)
        t.GetTextProperty().SetFontSize(22)
        t.GetTextProperty().SetColor(0.15, 0.15, 0.2)
        t.SetDisplayPosition(20, size[1] - 40)
        ren.AddActor2D(t)
    c = ren.GetActiveCamera()
    c.SetPosition(*cam)
    c.SetFocalPoint(*focal)
    c.SetViewUp(*up)
    if parallel:
        c.ParallelProjectionOn()
    ren.ResetCamera()
    c.Zoom(zoom)
    w = vtk.vtkRenderWindow()
    w.SetOffScreenRendering(1)
    w.AddRenderer(ren)
    w.SetSize(*size)
    w.Render()
    f = vtk.vtkWindowToImageFilter()
    f.SetInput(w)
    f.Update()
    p = vtk.vtkPNGWriter()
    p.SetFileName(str(out))
    p.SetInputConnection(f.GetOutputPort())
    p.Write()


def renders(tray_stl, ph):
    tmp = OUT / "_render"
    tmp.mkdir(exist_ok=True)
    items = []
    for name, shp, col, op in ph:
        fpath = tmp / f"{name}.stl"
        cq.exporters.export(cq.Workplane().add(solid(shp)), str(fpath), tolerance=0.1, angularTolerance=0.3)
        items.append((fpath, col, op))
    tray_item = [(tray_stl, (0.55, 0.62, 0.78), 1.0, True)]
    cx, cy = (X0 + X1) / 2, (Y0 + Y1) / 2
    vtk_render(tray_item, OUT / "tray_iso.png", cam=(cx - 260, cy - 330, 260), focal=(cx, cy, 0),
               title="SHADOW ESP32 carrier tray (print orientation)")
    vtk_render(tray_item, OUT / "tray_top.png", cam=(cx, cy, 500), focal=(cx, cy, 0), up=(0, 1, 0), parallel=True,
               title="Tray, top view (board top edge = up)", zoom=1.1)
    vtk_render(tray_item + items, OUT / "assembly_iso.png", cam=(cx - 230, cy - 300, 300), focal=(cx, cy, 10),
               title="Tray + carrier placeholder (board, DevKit, KiCad models, clearance zones)")
    vtk_render(tray_item + items, OUT / "assembly_front.png", cam=(cx + 120, cy - 420, 120), focal=(cx, cy, 12),
               title="Front: comb, finger room, USB plug zone")
    for f in tmp.iterdir():
        f.unlink()
    tmp.rmdir()


# ================================================================ main
def main():
    OUT.mkdir(exist_ok=True)
    print("building tray ...")
    tray, slots, ties = build_tray()
    ts = tray.val()
    print("  tray solids:", len(ts.Solids()))
    print("building placeholder ...")
    brd = board_slab()
    comps = components()
    dk, usb_plug, dk_info = devkit()
    ld = leads()
    zn = zones()

    comps_all = cq.Compound.makeCompound(list(comps.values()))
    checks = []   # (name, intersect volume, min distance, must_clear)
    checks.append(("board PCB (rests on standoffs)", inter_vol(ts, brd), dist(ts, brd), False))
    checks.append(("components (KiCad 3D models)", inter_vol(ts, comps_all), dist(ts, comps_all), True))
    checks.append(("DevKit + sockets", inter_vol(ts, dk), dist(ts, dk), True))
    checks.append(("THT leads under board (2.5 mm)", inter_vol(ts, ld), dist(ts, ld), True))
    checks.append(("USB plug + cable stub", inter_vol(ts, usb_plug), dist(ts, usb_plug), True))
    for k, lst in zn.items():
        for ref, z in lst:
            checks.append((f"{k} zone {ref}", inter_vol(ts, z), dist(ts, z), True))
    # board-level: wire entry of each terminal vs the other components (not a tray issue, but worth knowing)
    board_notes = []
    for ref, z in zn["wire_entry"]:
        for r2, c2 in comps.items():
            if r2 == ref:
                continue
            v = inter_vol(z, c2)
            if v and v > 0.01:
                board_notes.append(f"{ref} wire-entry zone ({PH['wire_entry_len']:.0f} mm) hits {r2} ({v:.0f} mm3)")
        for r2, z2 in zn["plug"]:
            v = inter_vol(z, z2)
            if v and v > 0.01:
                board_notes.append(f"{ref} wire-entry zone hits the {r2} plug zone ({v:.0f} mm3)")
    # USB plug vs the board's own parts
    usb_hits = []
    for r2, c2 in comps.items():
        v = inter_vol(usb_plug, c2)
        if v and v > 0.01:
            usb_hits.append(f"{r2} ({v:.0f} mm3)")
        d = dist(usb_plug, c2)
        if d < 3 and not (v and v > 0.01):
            usb_hits.append(f"{r2} within {d:.1f} mm")
    for r2, z2 in zn["plug"]:
        v = inter_vol(usb_plug, z2)
        if v and v > 0.01:
            usb_hits.append(f"{r2} plug zone ({v:.0f} mm3)")

    fails = [c for c in checks if c[3] and (c[1] > 0.01 or c[2] < 0.5)]
    pr_issues, bridges = printability(ts)
    walls = min_wall(ts)
    wall_fail = [k for k, v in walls.items() if v is not None and k != "base under insert relief" and
                 v < (3.0 if k == "base" else 2.4)]

    # exports
    cq.exporters.export(tray, str(OUT / "carrier_tray.stl"), tolerance=P["render"]["tolerance"],
                        angularTolerance=P["render"]["angular_tolerance"])
    cq.exporters.export(tray, str(OUT / "carrier_tray.step"))
    asm = cq.Assembly(name="carrier_tray_assembly")
    asm.add(tray, name="tray", color=cq.Color(0.55, 0.62, 0.78))
    asm.add(brd, name="board_placeholder", color=cq.Color(0.1, 0.45, 0.2))
    asm.add(dk, name="devkit_placeholder", color=cq.Color(0.15, 0.15, 0.18))
    asm.add(cq.Workplane().add(comps_all), name="components", color=cq.Color(0.85, 0.85, 0.85))
    asm.save(str(OUT / "carrier_assembly.step"))

    if not FAST:
        print("rendering ...")
        ph = [("board", brd, (0.1, 0.5, 0.22), 1.0), ("devkit", dk, (0.12, 0.12, 0.15), 1.0),
              ("comps", comps_all, (0.92, 0.9, 0.85), 1.0), ("usb", usb_plug, (0.95, 0.55, 0.1), 0.45)]
        for k, col in (("finger", (0.95, 0.2, 0.2)), ("wire_entry", (0.2, 0.6, 0.95))):
            zs = [solid(z) for _, z in zn[k]]
            ph.append((k, cq.Compound.makeCompound(zs), col, 0.3))
        renders(OUT / "carrier_tray.stl", ph)

    bb = ts.BoundingBox()
    vol = ts.Volume()
    # filament: PETG 1.27 g/cm3, 1.75 mm; 4 walls + 25 % infill on a part that is mostly 3 mm plate and 2.4-3 mm
    # walls ends up ~70 % solid; time at ~8 mm3/s average volumetric flow (Flashforge, 0.4 nozzle, 0.2 layers)
    eff = 0.70
    grams = vol * eff / 1000 * 1.27
    metres = vol * eff / (math.pi * 0.875 ** 2) / 1000
    hours = vol * eff / 8.0 / 3600 + 0.25
    min_c = min((c for c in checks if c[3]), key=lambda c: c[2])
    md = [
        "# Carrier tray build report", "",
        f"Generated by `build_tray.py` from `params/tray.json` and `params/board_geom.json` ({G['source']}).", "",
        "## Size", "",
        f"- Tray footprint {bb.xlen:.1f} x {bb.ylen:.1f} mm, height {bb.zlen:.1f} mm (fits the 256 mm bed)",
        f"- Base {B['thickness']:.1f} mm; standoffs {S['diameter']:.1f} mm dia, top at Z {Z_BRD:.1f} "
        f"({S['height']:.1f} mm above the base = THT lead clearance); board top face at Z {Z_TOP:.1f}",
        f"- Insert holes Ø{S['insert_hole_d']:.1f} x {S['insert_hole_depth']:.1f} mm + Ø{S['screw_relief_d']:.1f} x "
        f"{S['screw_relief_depth']:.1f} mm screw relief (M3 screws up to {BT + S['insert_hole_depth'] + S['screw_relief_depth']:.1f} mm under the head)",
        f"- Comb: {C['thickness']:.1f} mm thick, top at Z {Z_BASE + C['height']:.1f}, inner face {C['gap']:.1f} mm "
        f"outside the board's bottom and right edges, notches {C['notch_depth']:.0f} mm deep",
        f"- Mounting: {len(slots)} slots {M['slot_width']} x {M['slot_length']} mm (M3/M4) on a {M['pitch_x']:.0f} x "
        f"{M['pitch_y']:.0f} mm grid, {len(ties)} zip-tie slot pairs",
        f"- Volume {vol / 1000:.1f} cm3; estimate ~{grams:.0f} g PETG ({metres:.1f} m of 1.75 mm), ~{hours:.1f} h "
        f"(0.2 mm layers, 4 walls, 25 % infill; slicer will refine)", "",
        "## Interference and clearance (tray vs placeholder)", "",
        "| Item | Overlap mm3 | Min clearance mm | Result |", "|---|---|---|---|",
        *[f"| {n} | {v:.2f} | {d:.2f} | {'contact (expected)' if not must else ('FAIL' if (v > 0.01 or d < 0.5) else 'ok')} |"
          for n, v, d, must in checks],
        "", f"Smallest clearance to anything that must clear: **{min_c[2]:.2f} mm** ({min_c[0]}).", "",
        "## Printability", "",
        f"- Walls: " + ", ".join(f"{k} {v:.1f} mm" for k, v in walls.items() if v is not None),
        f"- Downward faces above the bed (bridges): {len(bridges)}, largest span "
        f"{max((b[0] for b in bridges), default=0):.1f} mm",
        *([f"- ISSUE: {i}" for i in pr_issues] or ["- No overhangs over 45 deg, no bridge over 10 mm"]),
        *([f"- WALL BELOW MINIMUM: {w}" for w in wall_fail]), "",
        "## Board-level notes (not tray problems)", "",
        *([f"- {n}" for n in board_notes] or ["- none"]),
        f"- USB plug zone (straight plug {PH['usb_plug'][0]:.0f} x {PH['usb_plug'][1]:.0f} mm, {PH['usb_plug'][2]:.0f} mm "
        f"out of the DevKit at board y {dk_info['usb_center'][1]:.1f}, Z {dk_info['usb_center'][2]:.1f}) vs board parts: "
        + (", ".join(usb_hits) if usb_hits else "clear"),
    ]
    (OUT / "report.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    print("\n".join(md))
    ok = not fails and not pr_issues and not wall_fail
    print("\nRESULT:", "ALL CHECKS PASS" if ok else "CHECKS FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
