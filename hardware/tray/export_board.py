r"""Export the carrier board's placement to params/board_geom.json for the tray build.

Run with KiCad's own Python (it has pcbnew):
    "C:\Program Files\KiCad\10.0\bin\python.exe" hardware\tray\export_board.py

Writes footprint positions, rotations, courtyards, 3D model paths and every through-hole pad, all in KiCad board
coordinates (mm, x right, y down, origin top-left). The tray build reads this file, so it never needs pcbnew.
"""
import json
from pathlib import Path

import pcbnew

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
PCB = REPO / "hardware" / "pcb" / "SHADOW-ESP32-CARRIER" / "SHADOW-ESP32-CARRIER.kicad_pcb"
OUT = HERE / "params" / "board_geom.json"


def mm(v):
    return round(pcbnew.ToMM(v), 3)


def main():
    b = pcbnew.LoadBoard(str(PCB))
    bb = b.GetBoardEdgesBoundingBox()
    fps, pads = [], []
    for f in sorted(b.GetFootprints(), key=lambda f: f.GetReference()):
        p = f.GetPosition()
        try:
            c = f.GetCourtyard(pcbnew.F_CrtYd).BBox()
            cy = [mm(c.GetLeft()), mm(c.GetTop()), mm(c.GetRight()), mm(c.GetBottom())]
        except Exception:
            cy = None
        if cy and cy[2] - cy[0] <= 0:
            cy = None
        fb = f.GetBoundingBox(False)
        models = []
        for m in f.Models():
            path = m.m_Filename  # keeps its ${KICADnn_3DMODEL_DIR} variable; build_tray.py resolves it
            models.append(dict(path=path.replace("\\", "/"), offset=[m.m_Offset.x, m.m_Offset.y, m.m_Offset.z],
                               rotation=[m.m_Rotation.x, m.m_Rotation.y, m.m_Rotation.z],
                               scale=[m.m_Scale.x, m.m_Scale.y, m.m_Scale.z], show=bool(m.m_Show)))
        fps.append(dict(ref=f.GetReference(), lib=str(f.GetFPID().GetLibItemName()), value=f.GetValue(),
                        x=mm(p.x), y=mm(p.y), rot=f.GetOrientationDegrees(), side="B" if f.IsFlipped() else "F",
                        courtyard=cy, bbox=[mm(fb.GetLeft()), mm(fb.GetTop()), mm(fb.GetRight()), mm(fb.GetBottom())],
                        models=models))
        for pd in f.Pads():
            if pd.GetAttribute() == pcbnew.PAD_ATTRIB_PTH:
                q, s = pd.GetPosition(), pd.GetSize(pcbnew.F_Cu)
                pads.append(dict(ref=f.GetReference(), pad=pd.GetNumber(), x=mm(q.x), y=mm(q.y),
                                 drill=mm(pd.GetDrillSize().x), size=max(mm(s.x), mm(s.y))))
    holes = [dict(ref=f["ref"], x=f["x"], y=f["y"]) for f in fps if f["lib"].startswith("MountingHole")]
    data = dict(source=str(PCB.relative_to(REPO)).replace("\\", "/"),
                board=dict(x0=mm(bb.GetX()) + 0.05, y0=mm(bb.GetY()) + 0.05, w=round(mm(bb.GetWidth()) - 0.1, 3),
                           h=round(mm(bb.GetHeight()) - 0.1, 3), thickness=mm(b.GetDesignSettings().GetBoardThickness())),
                holes=holes, footprints=fps, tht_pads=pads)
    OUT.write_text(json.dumps(data, indent=1), encoding="utf-8")
    print(f"wrote {OUT}: {len(fps)} footprints, {len(pads)} THT pads, holes {[(h['x'], h['y']) for h in holes]}")


if __name__ == "__main__":
    main()
