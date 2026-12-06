"""Render the SHADOW ESP32 carrier wiring harness: every cables/*.yml (WireViz) to drawings/*.svg + *.png, the three
system overviews, cut_list.md / cut_list.csv and labels.md / labels.html.

The YAML files are the only source. Edit a YAML (lengths, colours, part numbers, the `metadata: harness:` label
text) and run this again; never edit the generated files by hand.

Run it through render.ps1 (makes the venv and finds Graphviz), or directly:
    tools/harness-venv/Scripts/python.exe hardware/harness/render.py
"""
from __future__ import annotations

import csv
import html
import os
import shutil
import sys
from collections import defaultdict
from pathlib import Path

import yaml
import graphviz
from wireviz import wireviz

HERE = Path(__file__).resolve().parent
CABLES = HERE / "cables"
DRAWINGS = HERE / "drawings"

# drive options (system drawings) and add-ons (dashed in every system drawing, own column in the totals)
SYSTEMS = {
    "sabertooth": "Sabertooth 2x25 feet + SyRen dome (shared motor bus)",
    "zlac": "ZLTECH ZLAC8015D hub-motor feet + SyRen dome",
    "hoverboard": "Hoverboard (EFeru FOC firmware) feet + SyRen dome",
}
ADDONS = {"ps3": "+ PS3 USB host (PS3 variant)", "i2c": "+ I2C device (optional)"}

# system-drawing nodes: link tokens used in each YAML's metadata.harness.<cable>.link
NODES = {
    "BAT": "Droid battery\n12-24 V (30 V max. for the carrier)",
    "MAINSW": "Main switch / e-stop",
    "FUSE": "Fuse block\nF1 foot 30 A, F2 dome 15 A, F3 carrier 2 A",
    "SYREN": "SyRen 10/25/50\ndome motor, address 129",
    "SLIP": "Dome slip ring",
    "MD_DOME": "Dome MarcDuino master",
    "MD_BODY": "Body MarcDuino",
    "USBHOST": "USB Host Shield mini\n(MAX3421E) + BT dongle",
    "COIN": "Coin-slot LEDs x3",
    "I2CDEV": "Qwiic / STEMMA QT device",
    "MOTOR_L": "Left foot hub motor\nZLLG50ASM200",
    "MOTOR_R": "Right foot hub motor\nZLLG50ASM200",
}
FOOT = {
    "sabertooth": "Sabertooth 2x12/2x25/2x32\nfeet, address 128",
    "zlac": "ZLAC8015D\ndual hub-servo driver (Modbus node 1)",
    "hoverboard": "Hoverboard main board\nEFeru FOC, USART2 (left sensor cable)",
}
# context that is not a carrier cable, drawn grey and dotted
EXTRA_EDGES = {
    "sabertooth": [("FOOT", "Foot motors\n(M1A/M1B, M2A/M2B)", "motor leads, 12 AWG (not in this harness)")],
    "zlac": [],
    "hoverboard": [("HBAT", "FOOT", "own 10S 36 V pack, fuse and switch\n(never to the carrier J1)"),
                   ("FOOT", "Hoverboard hub motors\n(built-in leads)", "")],
}
EXTRA_NODES = {"HBAT": "Hoverboard battery 36 V"}

CARRIER_PORTS = [
    ("J1", "J1 POWER IN 7-30 V"), ("J2", "J2 RS485 A B GND (screw)"), ("J3", "J3 ST/SYREN bus (XH3)"),
    ("J4", "J4 SYREN alone (XH2)"), ("J5", "J5 HOVER USART 3.3 V (XH3)"), ("J6", "J6 DOME MD (XH2)"),
    ("J7", "J7 BODY MD (XH2)"), ("J8", "J8 COIN LEDS (1x4)"), ("J9", "J9 USB HOST (1x8)"), ("J10", "J10 I2C (1x4)"),
]
JUMPERS = {
    "sabertooth": "JP1: either (RX unused). JP2: off.",
    "zlac": "JP1: 1-2 (RS485). JP2: ON (120R).",
    "hoverboard": "JP1: 2-3 (HOVERBOARD). JP2: off.",
}

WIRE_COLOUR = {"RD": "red", "BK": "black", "YE": "gold3", "BU": "blue", "GN": "green4", "WH": "gray60", "BN": "brown",
               "OG": "darkorange", "VT": "purple", "GY": "gray40", "PK": "pink3"}


def find_dot() -> None:
    """Put Graphviz `dot` on PATH for this process (PATH, Program Files, or the per-user zip install)."""
    if shutil.which("dot"):
        return
    for cand in (Path(os.environ.get("ProgramFiles", r"C:\Program Files")) / "Graphviz" / "bin",
                 Path(os.environ.get("LOCALAPPDATA", "")) / "Programs" / "Graphviz" / "bin"):
        if (cand / "dot.exe").exists() or (cand / "dot").exists():
            os.environ["PATH"] = str(cand) + os.pathsep + os.environ["PATH"]
            return
    sys.exit("Graphviz `dot` not found. Install it (winget install --id Graphviz.Graphviz -e) or put its bin on PATH.")


def fmt_num(x: float) -> str:
    try:
        return f"{float(x):g}"
    except (TypeError, ValueError):
        return str(x)


def connector_desc(c) -> str:
    parts = [str(c.type)] if c.type else []
    if c.subtype:
        parts.append(str(c.subtype))
    if c.pn:
        parts.append(f"P/N {c.pn}")
    extra = [ac.description + (f" ({ac.pn})" if ac.pn else "") for ac in c.additional_components]
    s = ", ".join(parts)
    if extra:
        s += "; + " + "; ".join(extra)
    return s


def main() -> None:
    find_dot()
    DRAWINGS.mkdir(exist_ok=True)
    rows, labels = [], []
    totals = defaultdict(lambda: defaultdict(float))   # system -> item -> qty
    units = {}
    links = []    # (cable, short, systems, optional, a, b, desc)

    for yml in sorted(CABLES.glob("*.yml")):
        print(f"render {yml.name}")
        data = yaml.safe_load(yml.read_text(encoding="utf-8"))
        meta = (data.get("metadata") or {}).get("harness", {})
        h = wireviz.parse(yml, return_types="harness", output_formats=("svg", "png"),
                          output_dir=DRAWINGS, output_name=yml.stem)

        # which systems use each connector: union over the cables that touch it
        cable_sys = {}
        for cname in h.cables:
            m = meta.get(cname)
            if m is None:   # pigtail/jumper without its own label: inherits the systems of the file's labelled cables
                cable_sys[cname] = sorted({s for v in meta.values() for s in v.get("system", [])})
            else:
                cable_sys[cname] = list(m.get("system", []))
        conn_sys = defaultdict(set)
        for cname, cab in h.cables.items():
            for con in cab.connections:
                for n in (con.from_name, con.to_name):
                    if n:
                        conn_sys[n].update(cable_sys[cname])

        # parts totals (housings, crimps, ferrules, splices, fuses) per system
        for n, c in h.connectors.items():
            items = []
            if not c.ignore_in_bom:
                d = ", ".join(str(x) for x in (c.type, c.subtype) if x) + (f" (P/N {c.pn})" if c.pn else "")
                items.append((d, 1, "pcs"))
            for ac in c.additional_components:
                q = ac.qty * c.get_qty_multiplier(ac.qty_multiplier)
                items.append((ac.description + (f" ({ac.pn})" if ac.pn else ""), q, ac.unit or "pcs"))
            for d, q, u in items:
                units[d] = u
                for s in conn_sys[n]:
                    totals[s][d] += q

        # cut list rows and wire totals
        for cname, cab in h.cables.items():
            ends_a = sorted({c.from_name for c in cab.connections if c.from_name})
            ends_b = sorted({c.to_name for c in cab.connections if c.to_name})
            m = meta.get(cname, {})
            gauge = f"{fmt_num(cab.gauge)} {cab.gauge_unit}" if cab.gauge else ""
            colours = [str(x) for x in cab.colors] if cab.colors else []
            length = cab.length
            rows.append({
                "cable": cname,
                "name": m.get("short", "(part of " + ", ".join(k for k in meta) + ")"),
                "drawing": f"drawings/{yml.stem}.png",
                "systems": " ".join(cable_sys[cname]),
                "qty": 1,
                "length_m": fmt_num(length),
                "cores": cab.wirecount,
                "gauge": gauge,
                "colours": "/".join(colours),
                "shield": "yes" if cab.shield else "",
                "cable_type": str(cab.type or ""),
                "end_a": "; ".join(f"{n}: {connector_desc(h.connectors[n])}" for n in ends_a),
                "end_b": "; ".join(f"{n}: {connector_desc(h.connectors[n])}" for n in ends_b),
            })
            for col in colours:
                d = f"Wire {gauge} {col}"
                units[d] = "m"
                for s in cable_sys[cname]:
                    totals[s][d] += length
            if cab.shield:
                d = f"Shielded cable {gauge} {cab.wirecount}-core ({cab.type})"
                units[d] = "m"
                for s in cable_sys[cname]:
                    totals[s][d] += length
            if m:
                labels.append((cname, m["short"], m["end_a"], m["end_b"], m.get("optional", "")))
                a, b = m.get("link", [None, None])
                links.append((cname, m["short"], m.get("system", []), m.get("optional", ""), a, b,
                              f"{cab.wirecount}x {gauge}, {fmt_num(length)} m"))

    write_cut_list(rows, totals, units)
    write_labels(labels)
    for s in SYSTEMS:
        write_system(s, links)
    print("done:", len(rows), "cables,", len(labels), "labelled")


def write_cut_list(rows, totals, units) -> None:
    keys = list(rows[0].keys())
    with open(HERE / "cut_list.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=keys)
        w.writeheader()
        w.writerows(rows)

    cols = list(SYSTEMS) + list(ADDONS)
    out = ["# Wiring harness cut list (generated)", "",
           "Generated by `render.py` from `cables/*.yml`. Do not edit: change the YAML and re-render.", "",
           "Lengths are **defaults for a full-size R2 body** (battery low in the body, carrier on the rear frame, SyRen at",
           "the dome drive, MarcDuinos in the dome and body). Measure your droid, edit `length:` in the YAML, re-render.",
           "Cut each wire 10 % long and trim on fit. One droid uses one drive option: see the system column.", "",
           "Colour codes: RD red, BK black, YE yellow, GN green, BU blue, WH white, BN brown, OG orange, VT violet,",
           "GY grey, PK pink; WHOG = white with orange stripe; 12-core feedback cables use DIN 47100.", "",
           "## Cables", "",
           "| Cable | Name | Systems | Qty | Length (m) | Cores x gauge | Colours | Type | End A | End B | Drawing |",
           "|---|---|---|---|---|---|---|---|---|---|---|"]
    for r in rows:
        cores = f"{r['cores']} x {r['gauge']}" + (" + shield" if r["shield"] else "")
        out.append(f"| {r['cable']} | {r['name']} | {r['systems']} | {r['qty']} | {r['length_m']} | {cores} | "
                   f"{r['colours']} | {r['cable_type']} | {r['end_a']} | {r['end_b']} | [png]({r['drawing']}) |")
    out += ["", "## Parts and wire totals for one droid", "",
            "Quantities per drive option; the add-on columns are extra (add them if you fit the PS3 USB host or an",
            "I2C device). Device-end parts marked VERIFY need the real device in hand. Add 10 % spare crimps.", "",
            "| Item | Unit | " + " | ".join(SYSTEMS[c].split(" ")[0] if c in SYSTEMS else ADDONS[c] for c in cols) + " |",
            "|---|---|" + "---|" * len(cols)]
    items = sorted({i for s in totals.values() for i in s}, key=lambda d: (d.startswith("Wire") or d.startswith("Shielded"), d))
    for i in items:
        vals = []
        for c in cols:
            v = totals[c].get(i, 0)
            vals.append(fmt_num(round(v, 2)) if v else "")
        out.append(f"| {i} | {units.get(i, 'pcs')} | " + " | ".join(vals) + " |")
    out.append("")
    (HERE / "cut_list.md").write_text("\n".join(out), encoding="utf-8")


def write_labels(labels) -> None:
    md = ["# Cable flag labels (generated)", "",
          "Two flags per cable, one at each end. Each flag names the cable and where **that** end plugs in.",
          "Print `labels.html` on plain paper (or label stock), cut out, wrap round the wire 20 mm from the plug and",
          "tape with clear tape, or print onto heat-shrink label sleeves.", "",
          "| Cable | End A flag | End B flag |", "|---|---|---|"]
    cards = []
    for cname, short, a, b, opt in labels:
        md.append(f"| {cname} {short} | {cname} {short} -> {a} | {cname} {short} -> {b} |")
        for end, other in ((a, b), (b, a)):
            half = (f'<div class="half"><div class="id">{html.escape(cname)}</div>'
                    f'<div class="nm">{html.escape(short)}</div>'
                    f'<div class="to">&rarr; {html.escape(end)}</div>'
                    f'<div class="fr">other end: {html.escape(other)}</div></div>')
            cards.append(f'<div class="flag">{half}<div class="wrap"></div>{half}</div>')
    (HERE / "labels.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    page = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>SHADOW ESP32 carrier - cable flag labels</title>
<style>
@page {{ size: A4; margin: 10mm; }}
body {{ font-family: Arial, Helvetica, sans-serif; margin: 0; }}
h1 {{ font-size: 12pt; margin: 0 0 2mm; }}
p {{ font-size: 8pt; margin: 0 0 4mm; }}
.grid {{ display: flex; flex-wrap: wrap; gap: 2mm; }}
.flag {{ display: flex; width: 124mm; height: 14mm; border: 0.2mm dashed #888; break-inside: avoid; }}
.half {{ width: 58mm; padding: 0.8mm 1.5mm; box-sizing: border-box; overflow: hidden; }}
.wrap {{ width: 8mm; background: repeating-linear-gradient(90deg, #eee 0 1mm, #fff 1mm 2mm); }}
.id {{ font-weight: bold; font-size: 9pt; float: left; margin-right: 1.5mm; }}
.nm {{ font-weight: bold; font-size: 8pt; }}
.to {{ font-size: 7.5pt; clear: both; white-space: nowrap; }}
.fr {{ font-size: 5.5pt; color: #555; white-space: nowrap; }}
</style></head><body>
<h1>SHADOW ESP32 carrier: cable flag labels</h1>
<p>Cut on the dashed line, fold at the striped band round the wire (text faces out on both sides), tape. Two flags per
cable, one for each end. Generated by hardware/harness/render.py from cables/*.yml.</p>
<div class="grid">
{chr(10).join(cards)}
</div></body></html>
"""
    (HERE / "labels.html").write_text(page, encoding="utf-8")


def write_system(system: str, links) -> None:
    g = graphviz.Digraph(f"system_{system}", graph_attr={
        "rankdir": "LR", "fontname": "Arial", "fontsize": "16", "labelloc": "t", "dpi": "110", "nodesep": "0.35", "ranksep": "1.1",
        "label": f"SHADOW ESP32 carrier: {SYSTEMS[system]}\\nSolid: cables for this drive option. "
                 f"Dashed: add-ons. Dotted grey: not part of this harness.\\n{JUMPERS[system]}"},
        node_attr={"fontname": "Arial", "fontsize": "11", "shape": "box", "style": "rounded"},
        edge_attr={"fontname": "Arial", "fontsize": "10"})
    used = set()
    chosen = [l for l in links if system in l[2] or any(a in l[2] for a in ADDONS)]
    for cname, short, systems, opt, a, b, desc in chosen:
        for t in (a, b):
            if t and t.startswith("CARRIER:"):
                used.add(t.split(":")[1])
    rows = "".join(
        f'<tr><td port="{j}" align="left" bgcolor="{"#dff0d8" if j in used else "white"}">'
        f'{html.escape(lbl)}{"" if j in used else " (unused)"}</td></tr>' for j, lbl in CARRIER_PORTS)
    g.node("CARRIER", label=f'<<table border="1" cellborder="1" cellspacing="0" cellpadding="3">'
                            f'<tr><td bgcolor="#336699"><font color="white"><b>SHADOW ESP32 carrier v1</b></font></td></tr>'
                            f'{rows}</table>>', shape="plain")

    def node(t):
        if t.startswith("CARRIER:"):
            return f"CARRIER:{t.split(':')[1]}"
        label = FOOT[system] if t == "FOOT" else NODES.get(t) or EXTRA_NODES.get(t) or t
        g.node(t, label=label, style="rounded,filled" if t == "FOOT" else "rounded",
               fillcolor="#fcf3cf" if t == "FOOT" else "white")
        return t

    for cname, short, systems, opt, a, b, desc in chosen:
        addon = system not in systems
        colour = "red3" if cname in ("W01", "W02", "W03", "W04", "W05") else (
            "darkorange" if cname == "W12" else ("gray30" if cname.startswith(("W20", "W21")) else "navy"))
        g.edge(node(a), node(b), label=f"{cname} {short}\\n{desc}" + (f"\\n({opt})" if opt else ""),
               color=colour, fontcolor=colour, style="dashed" if addon else "solid", penwidth="1.4" if not addon else "1")
    for a, b, lbl in EXTRA_EDGES[system]:
        g.edge(node(a), node(b), label=lbl, style="dotted", color="gray50", fontcolor="gray40")
    for fmt in ("svg", "png"):
        g.render(filename=f"system_{system}", directory=DRAWINGS, format=fmt, cleanup=True)


if __name__ == "__main__":
    main()
