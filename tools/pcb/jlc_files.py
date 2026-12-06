"""JLCPCB assembly files for the carrier: BOM (Comment, Designator, Footprint, LCSC Part #) and CPL (Designator,
Mid X, Mid Y, Layer, Rotation), from tools/pcb/boards.py and the routed .kicad_pcb.

    python tools/pcb/jlc_files.py

Only SMD parts go in the assembly BOM by default; through-hole parts (regulator, electrolytics, terminals,
JST-XH, headers, DevKit sockets) are hand-soldered. --tht adds them for JLC's through-hole assembly.
LCSC numbers are left blank on purpose: JLC's BOM tool matches each line by the MPN in "Comment".
Fill the column after matching if you want a repeatable re-order.
"""
from __future__ import annotations

import csv
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import boards  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
NAME = "SHADOW-ESP32-CARRIER"
BOARD_DIR = ROOT / "hardware/pcb" / NAME
OUT = BOARD_DIR / "jlcpcb"
CLI = Path(r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe")

# value text in boards.py -> the MPN / comment JLC should match
MPN = {
    "74AHCT125": "74AHCT125D", "MAX3485": "SP3485EN-L/TR", "SM712": "SM712-02HTG",
    "D_SMA": "SS34", "D_SMB": "SMBJ33A", "FUSE": "SMD1812P075TF/33",
    # C2 (input, 50 V needed) and C3 (5 V) share one part: Samsung 10uF 50V X5R 1206, JLC Basic C13585
    "C1206": "CL31A106KBHNNNE",
}
# Rotation corrections from JLC's placement preview (2026-12-05 order), added to KiCad's angle. JLC counts
# counter-clockwise like KiCad, so "one turn to the right" (clockwise) is -90.
ROT_FIX = {"U3": -90, "U4": -90, "D3": 180}
THT = {"ESP32_DEVKITC_38", "TSR1", "CPOL8", "CPOL6", "TB2", "TB3", "XH2", "XH3", "HDR2", "HDR3", "HDR4", "HDR5", "HDR8",
       # JLC had no 0805 green LED in stock (2026-12-05): D4 is hand-soldered
       "LED"}


def comment(dev, value):
    """ASCII only: JLC's BOM reader takes a UTF-8 file as GBK and garbles the ohm and micro signs."""
    if dev in MPN:
        return MPN[dev]
    if dev == "R":
        v = value[:-1] if value.endswith("R") else value
        return f"{v}ohm 1% 0805"
    if dev in ("C", "C1206"):
        v = value.replace("\u00b5F", "uF").replace(" X7R", "")
        v = v.replace(" uF", "uF").replace(" nF", "nF").replace(" V", "V")
        pkg = "0805" if dev == "C" else "1206"
        return f"{v} X7R {pkg}" if "50" in v or "16" in v else f"{v} 50V X7R {pkg}"
    if dev == "LED":
        return "Green LED 0805"
    return value


# JLC Basic parts (no setup fee) for the generic passives, keyed by the comment above. Check each matched part's
# detail line on JLC's BOM page; a blank LCSC number means JLC matches by the comment.
LCSC = {
    "100ohm 1% 0805": "C17408", "1kohm 1% 0805": "C17513", "120ohm 1% 0805": "C17437",
    "10kohm 1% 0805": "C17414", "330ohm 1% 0805": "C17630", "100nF 50V X7R 0805": "C49678",
    # matched and chosen on JLC's BOM page, 2026-12-05. C13585 is X5R 50V; fine for both 10uF parts.
    "CL31A106KBHNNNE": "C13585", "SS34": "C8678", "SMBJ33A": "C3019965",
    "SM712-02HTG": "C5449363", "74AHCT125D": "C155176", "SMD1812P075TF/33": "C20997",
}


def main(argv):
    tht = "--tht" in argv
    OUT.mkdir(parents=True, exist_ok=True)
    b = boards.carrier()
    pos = OUT / "pos_raw.csv"
    subprocess.run([str(CLI), "pcb", "export", "pos", "--format", "csv", "--units", "mm", "--side", "both",
                    "-o", str(pos), str(BOARD_DIR / f"{NAME}.kicad_pcb")], check=True, capture_output=True)
    rows = list(csv.DictReader(pos.read_text(encoding="utf-8").splitlines()))
    pos.unlink()
    groups = {}
    for ref, (dev, value, _) in b.parts.items():
        if dev in THT and not tht:
            continue
        lib, fp = boards.DEVICES[dev]["fp"]
        key = (comment(dev, value), fp)
        groups.setdefault(key, []).append(ref)
    with open(OUT / "BOM_JLC.csv", "w", newline="", encoding="ascii") as fh:
        w = csv.writer(fh)
        w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
        for (c, fp), refs in sorted(groups.items(), key=lambda kv: kv[1][0]):
            w.writerow([c, ",".join(sorted(refs, key=lambda r: (r.rstrip("0123456789"), int(r.lstrip("ABCDEFGHIJKLMNOPQRSTUVWXYZ") or 0)))), fp, LCSC.get(c, "")])
    placed = {r for refs in groups.values() for r in refs}
    with open(OUT / "CPL_JLC.csv", "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh)
        w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for r in rows:
            if r["Ref"] in placed:
                # KiCad y is down, JLC wants the board's y up: kicad-cli pos export already uses y up
                w.writerow([r["Ref"], f'{float(r["PosX"]):.3f}mm', f'{float(r["PosY"]):.3f}mm',
                            "Top" if r["Side"] == "top" else "Bottom", f'{(float(r["Rot"]) + ROT_FIX.get(r["Ref"], 0)) % 360:.0f}'])
    print(f"BOM lines {len(groups)}, placed parts {len(placed)} -> {OUT}")


if __name__ == "__main__":
    main(sys.argv[1:])
