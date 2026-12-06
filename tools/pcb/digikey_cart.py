"""Digi-Key cart (BOM Manager / "Upload a list" CSV) for the hand-soldered parts of the SHADOW ESP32 carrier.

    python tools/pcb/digikey_cart.py [--boards 10] [--spare 0.10]

Reads tools/pcb/boards.py and jlc_files.THT (the parts JLC does not fit), counts each line per board from the board
table, adds the spare fraction (rounded up, with a floor for small parts that get lost) and writes
hardware/assembly/digikey_cart_<N>boards.csv with the columns Digi-Key's upload maps automatically:
Manufacturer Part Number, Manufacturer, Quantity, Customer Reference.
"""
from __future__ import annotations

import argparse
import csv
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import boards  # noqa: E402
import jlc_files  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "hardware/assembly"

# device in boards.py -> (MPN, manufacturer, unit, min spares). unit "part" = one per ref; "pin" = per header pin
# (bought as 40-pin strips); "socket" = the DevKit, two 1x19 sockets per ref.
PARTS = {
    "TSR1": ("TSR 1-2450", "TRACO Power", "part", 1),
    "CPOL8": ("EEU-FR1H101", "Panasonic Electronic Components", "part", 1),
    "CPOL6": ("EEU-FR1C101", "Panasonic Electronic Components", "part", 1),
    "TB2": ("1715721", "Phoenix Contact", "part", 1),
    "TB3": ("1715734", "Phoenix Contact", "part", 1),
    "XH3": ("B3B-XH-A", "JST Sales America Inc.", "part", 2),
    "XH2": ("B2B-XH-A", "JST Sales America Inc.", "part", 2),
    "LED": ("LTST-C171GKT", "Lite-On Inc.", "part", 5),       # 0805: some go missing off the tweezers
    "ESP32_DEVKITC_38": ("PPTC191LFBN-RC", "Sullins Connector Solutions", "socket", 2),
}
HEADER_MPN = ("PRPC040SAAN-RC", "Sullins Connector Solutions", 40)   # 1x40 male breakaway, 2.54 mm
SHUNT_MPN = ("SPC02SYAN", "Sullins Connector Solutions")             # 2.54 mm jumper shunt
SHUNTS_PER_BOARD = 2                                                  # JP1, JP2
HEADERS = {"HDR2", "HDR3", "HDR4", "HDR5", "HDR8"}


def order_qty(per_board, nboards, spare, min_spare):
    need = per_board * nboards
    return need + max(math.ceil(need * spare), min_spare)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--boards", type=int, default=10)
    ap.add_argument("--spare", type=float, default=0.10)
    args = ap.parse_args(argv)
    b = boards.carrier()
    by_dev, header_pins, header_refs = {}, 0, []
    for ref, (dev, _, _) in b.parts.items():
        if dev not in jlc_files.THT:
            continue
        if dev in HEADERS:
            header_pins += len(boards.pins(dev))
            header_refs.append(ref)
            continue
        if dev not in PARTS:
            raise SystemExit(f"{ref}: hand-soldered device {dev} has no Digi-Key line in PARTS")
        by_dev.setdefault(dev, []).append(ref)
    rows = []
    for dev, (mpn, mfr, unit, min_spare) in PARTS.items():
        refs = by_dev.get(dev, [])
        if not refs:
            continue
        per_board = len(refs) * (2 if unit == "socket" else 1)
        rows.append((mpn, mfr, order_qty(per_board, args.boards, args.spare, min_spare),
                     f"Carrier {','.join(refs)} x{per_board}/board"))
    strips = math.ceil(header_pins / HEADER_MPN[2])
    rows.append((HEADER_MPN[0], HEADER_MPN[1], order_qty(strips, args.boards, args.spare, 1),
                 f"Carrier headers {header_pins} pins/board"))
    rows.append((SHUNT_MPN[0], SHUNT_MPN[1], order_qty(SHUNTS_PER_BOARD, args.boards, args.spare, 2),
                 "Carrier JP1,JP2 shunts"))
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"digikey_cart_{args.boards}boards.csv"
    with open(path, "w", newline="", encoding="ascii") as fh:
        w = csv.writer(fh)
        w.writerow(["Manufacturer Part Number", "Manufacturer", "Quantity", "Customer Reference"])
        w.writerows(rows)
    for r in rows:
        print(f"{r[2]:>4}  {r[0]:<16} {r[3]}")
    print(f"-> {path.relative_to(ROOT)}  (header refs: {' '.join(header_refs)})")


if __name__ == "__main__":
    main(sys.argv[1:])
