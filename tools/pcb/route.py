"""Autoroute the generated KiCad boards with Freerouting, then re-run DRC.

Run with KiCad's bundled Python:
  "C:/Program Files/KiCad/10.0/bin/python.exe" tools/pcb/route.py [BOARD ...]

For each board: export Specctra DSN (pcbnew) -> java -jar freerouting (headless, -mp passes) -> import the
.ses session back -> save as <BOARD>.kicad_pcb (the unrouted board is kept as <BOARD>.unrouted.kicad_pcb)
-> kicad-cli DRC. Freerouting JAR: tools/pcb/lib/freerouting/ (gh release download -R freerouting/freerouting).
"""
from __future__ import annotations

import glob
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gen_kicad  # noqa: E402  (shares RULES / apply_rules)

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "hardware/pcb"
JAR = sorted(glob.glob(str(ROOT / "tools/pcb/lib/freerouting/freerouting-*.jar")))
CLI = Path(r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe")
PASSES = int(os.environ.get("NM_ROUTE_PASSES", "200"))


def drc(pcb: Path):
    rep = pcb.with_suffix(".drc.json")
    subprocess.run([str(CLI), "pcb", "drc", str(pcb), "--format", "json", "--severity-all", "-o", str(rep)], capture_output=True, text=True)
    data = json.loads(rep.read_text(encoding="utf-8"))
    counts = {}
    for v in data.get("violations", []) + data.get("unconnected_items", []):
        key = f'{v.get("severity")}:{v.get("type")}'
        counts[key] = counts.get(key, 0) + 1
    return counts


def strip_zones(text: str) -> str:
    """Drop every top-level (zone ...) block from a .kicad_pcb file (balanced-paren scan)."""
    out, i, n = [], 0, len(text)
    while i < n:
        j = text.find("(zone", i)
        if j < 0 or not (j + 5 < n and text[j + 5] in " \t\r\n("):
            out.append(text[i:])
            break
        out.append(text[i:j])
        depth, k = 0, j
        while k < n:
            c = text[k]
            if c == '"':
                k = text.find('"', k + 1)
            elif c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
                if depth == 0:
                    break
            k += 1
        i = k + 1
    return "".join(out)


def stitch_islands(board, net_name="GND"):
    """After routing, pour islands cut off by tracks show as unconnected. Drop a via inside each island of
    every GND zone (clear of other-net copper on the opposite layer), then refill. Returns via count."""
    R = gen_kicad.RULES
    net = board.FindNet(net_name)
    if net is None:
        return 0
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    via_r, clr = R["via"] / 2, R["clearance"]
    others = [t for t in board.Tracks() if t.GetNetname() != net_name]
    pads = [p for fp in board.GetFootprints() for p in fp.Pads() if p.GetNetname() != net_name]
    holes = [p for fp in board.GetFootprints() for p in fp.Pads() if p.GetDrillSizeX() > 0]
    vias = [t for t in board.Tracks() if t.Type() == pcbnew.PCB_VIA_T]

    def clear_at(x, y):
        pt = pcbnew.VECTOR2I_MM(x, y)
        need = pcbnew.FromMM(via_r + clr + 0.05)
        for t in others:
            if t.HitTest(pt, need):
                return False
        for p in pads:
            if p.HitTest(pt, need):
                return False
        hole_gap = pcbnew.FromMM(R["via_drill"] / 2 + 0.5)  # hole-to-hole: stay clear of every drill and via
        for p in holes:
            if (p.GetPosition() - pt).EuclideanNorm() < hole_gap + p.GetDrillSizeX() // 2:
                return False
        for v in vias:
            if (v.GetPosition() - pt).EuclideanNorm() < hole_gap + v.GetDrill() // 2:
                return False
        return True

    added = 0
    for z in board.Zones():
        if z.GetNetname() != net_name:
            continue
        for layer in z.GetLayerSet().Seq():
            polys = z.GetFilledPolysList(layer)
            for i in range(polys.OutlineCount()):
                if i == 0 and polys.OutlineCount() == 1:
                    break  # a single outline is the main pour, nothing to stitch
                ol = polys.Outline(i)
                bb = ol.BBox()
                cx, cy = pcbnew.ToMM(bb.Centre().x), pcbnew.ToMM(bb.Centre().y)
                w, h = pcbnew.ToMM(bb.GetWidth()), pcbnew.ToMM(bb.GetHeight())
                placed = False
                for fx in (0.5, 0.4, 0.6, 0.3, 0.7, 0.2, 0.8, 0.12, 0.88):
                    for fy in (0.5, 0.4, 0.6, 0.3, 0.7, 0.2, 0.8, 0.12, 0.88):
                        x = pcbnew.ToMM(bb.GetLeft()) + fx * w
                        y = pcbnew.ToMM(bb.GetTop()) + fy * h
                        if polys.Contains(pcbnew.VECTOR2I_MM(x, y)) and clear_at(x, y):
                            via = pcbnew.PCB_VIA(board)
                            via.SetPosition(pcbnew.VECTOR2I_MM(x, y))
                            via.SetWidth(pcbnew.FromMM(R["via"]))
                            via.SetDrill(pcbnew.FromMM(R["via_drill"]))
                            via.SetNet(net)
                            via.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
                            board.Add(via)
                            vias.append(via)
                            added += 1
                            placed = True
                            break
                    if placed:
                        break
    if added:
        pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    return added


def route(name: str):
    d = OUT / name
    pcb = d / f"{name}.kicad_pcb"
    unrouted = d / f"{name}.unrouted.kicad_pcb"
    if not unrouted.exists():
        shutil.copy(pcb, unrouted)
    board = pcbnew.LoadBoard(str(unrouted))
    gen_kicad.apply_rules(board)  # the DSN rule block comes from these
    board.SynchronizeNetsAndNetClasses(False)
    dsn, ses = d / f"{name}.dsn", d / f"{name}.ses"
    # Export the DSN from a zone-less copy: KiCad exports pours as planes and Freerouting then skips GND,
    # leaving islands. With GND routed as tracks the pours only add copper.
    # Removing zones through the API corrupts pcbnew's Python wrappers for the rest of the process, so the
    # zone-less copy is made textually: top-level (zone ...) blocks stripped from the .kicad_pcb.
    bare_path = d / f"{name}.bare.kicad_pcb"
    bare_path.write_text(strip_zones(unrouted.read_text(encoding="utf-8")), encoding="utf-8")
    bare = pcbnew.LoadBoard(str(bare_path))
    gen_kicad.apply_rules(bare)
    bare.SynchronizeNetsAndNetClasses(False)
    if not pcbnew.ExportSpecctraDSN(bare, str(dsn)):
        raise SystemExit(f"{name}: DSN export failed")
    del bare
    bare_path.unlink()
    if ses.exists():
        ses.unlink()
    t0 = time.time()
    cmd = ["java", "-jar", JAR[-1], "-de", str(dsn), "-do", str(ses), "-mp", str(PASSES), "-l", "en"]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=3600)
    if not ses.exists():
        raise SystemExit(f"{name}: Freerouting produced no session\n{r.stdout[-1500:]}\n{r.stderr[-1500:]}")
    if not pcbnew.ImportSpecctraSES(board, str(ses)):
        raise SystemExit(f"{name}: SES import failed")
    pcbnew.SaveBoard(str(pcb), board)
    board = pcbnew.LoadBoard(str(pcb))  # fresh wrappers: after a session import the track container misbehaves
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    stitched = stitch_islands(board)
    pcbnew.SaveBoard(str(pcb), board)
    counts = drc(pcb)
    tracks = sum(1 for t in board.Tracks())
    print(f"{name:12s} routed in {time.time() - t0:5.0f}s, {tracks} track segments/vias, {stitched} stitch vias, DRC {counts}")


def main(argv):
    if not JAR:
        raise SystemExit("Freerouting JAR missing: gh release download -R freerouting/freerouting -p '*.jar' -D tools/pcb/lib/freerouting")
    names = argv or sorted(p.name for p in OUT.iterdir() if p.is_dir() and (p / f"{p.name}.kicad_pcb").exists())
    for n in names:
        route(n)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
