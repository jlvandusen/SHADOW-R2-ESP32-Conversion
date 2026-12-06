"""Placement maps and the printable assembly checklist for the hand-soldered parts of the SHADOW ESP32 carrier.

    "C:\\Program Files\\KiCad\\10.0\\bin\\python.exe" tools/pcb/assembly_maps.py

Run it with KiCad's Python: it needs pcbnew (pad and courtyard positions from the routed board) and Pillow (bundled
with KiCad 10). It renders the board once with `kicad-cli pcb render` (top, orthographic), then, for each soldering
step, dims the board and outlines the parts of that step with their polarity marks. Writes

    hardware/assembly/img/stepNN_<slug>.png      one map per step
    hardware/assembly/assembly_checklist.html    one self-contained page (maps embedded), ticks kept in localStorage

The steps, parts and notes live in STEPS below; part values and the hand-soldered set come from boards.py and
jlc_files.THT, so a board change shows up here on the next run.
"""
from __future__ import annotations

import base64
import html
import io
import subprocess
import sys
import tempfile
from pathlib import Path

import pcbnew
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import boards  # noqa: E402
import jlc_files  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
NAME = "SHADOW-ESP32-CARRIER"
PCB = ROOT / "hardware/pcb" / NAME / f"{NAME}.kicad_pcb"
OUT = ROOT / "hardware/assembly"
IMG = OUT / "img"
CLI = Path(r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe")
RENDER_W, RENDER_H = 2400, 2000      # render size; the board is found in it by its alpha channel
MAP_W = 1600                         # width of the saved maps
FONT = "arialbd.ttf"

HILITE = (255, 214, 0)               # parts of this step
DONE = (150, 150, 150)               # parts of earlier steps
MARK = (255, 64, 64)                 # polarity / pin markers

# ------------------------------------------------------------------------------------------------- the steps
# refs: parts highlighted. marks: (ref, pad, text) circles drawn on a pad. kind "solder" steps count as done for
# later maps; "check" steps (inspection, bring-up, self-test) only point at things.
STEPS = [
    dict(slug="inspect_smd", kind="check", title="Inspect the JLC-assembled SMD parts",
         refs=["U3", "U4", "D1", "D2", "D3", "F1", "C2", "C3", "C5", "C6"] + [f"R{i}" for i in range(1, 13)],
         marks=[("U3", "1", "1"), ("U4", "1", "1"), ("D1", "1", "K"), ("D2", "1", "K"), ("D3", "3", "3")],
         notes=["Under a loupe on every board: no bridges between the SOIC pins of U3 and U4, every resistor and "
                "capacitor flat on both pads.",
                "U3 (74AHCT125) and U4 (SP3485): the pin-1 dot sits at the top-left corner (red '1').",
                "D1 (SS34) and D2 (SMBJ33A): the band (cathode) is on the LEFT side of each, at the red 'K'.",
                "D3 (SM712): one pin on the right, two on the left."]),
    dict(slug="d4_led", kind="solder", title="D4: green power LED (0805)", refs=["D4"],
         marks=[("D4", "1", "K")],
         notes=["Lowest part first, while the board is still flat on the mat.",
                "Polarity: the cathode goes to the LEFT pad (pad 1, red 'K', the side towards R12). On the "
                "LTST-C171GKT the cathode end is marked on the top of the package; confirm with the meter's diode "
                "test before soldering: the LED lights faintly with the red probe on the anode.",
                "Tin the left pad, slide the LED in with tweezers, tack it, then solder the right pad and re-flow "
                "the left one."]),
    dict(slug="pin_headers", kind="solder", title="Male pin headers (2.54 mm)",
         refs=["J8", "J9", "J10", "J11", "J13", "J14", "J15", "J16", "J17", "J19", "JP1", "JP2"],
         marks=[("JP1", "1", "1"), ("JP2", "1", "1"), ("J9", "1", "1"), ("J8", "1", "1"), ("J10", "1", "1"),
                ("J11", "1", "1")],
         notes=["Break one 40-pin strip per board into: J9 8, J11 5, J8 4, J10 4, J15 3, JP1 3, and 2 each for J13, "
                "J14, J16, J17, J19, JP2 (39 pins).",
                "Solder one pin, check the header stands square (re-flow and press if not), then the rest.",
                "Fit the two jumper shunts now so they are not lost: JP1 on 2-3 (HOVER, needed for the self-test "
                "loopback) and JP2 parked on one pin (termination off)."]),
    dict(slug="devkit_sockets", kind="solder", title="U2: DevKit sockets (2 x 1x19 female)", refs=["U2"],
         marks=[("U2", "3V3", "1")],
         notes=["Plug both sockets onto the ESP32 DevKit, set the DevKit into the board and solder the corner pins "
                "with the DevKit in place: the rows then line up exactly (25.4 mm). Remove the DevKit before "
                "soldering the rest so its regulator does not soak heat.",
                "Check your DevKit's row spacing is 25.4 mm; 22.86 mm clones do not fit.",
                "Orientation for later: the DevKit's antenna end goes to the top edge (pin 1, 3V3, square pad), "
                "its USB socket points down to the 'ESP32 USB' label."]),
    dict(slug="jst_xh", kind="solder", title="JST-XH headers", refs=["J3", "J5", "J12", "J4", "J6", "J7"],
         marks=[("J3", "1", "1"), ("J5", "1", "1"), ("J12", "1", "1"), ("J4", "1", "1"), ("J6", "1", "1"),
                ("J7", "1", "1")],
         notes=["3-pin B3B-XH-A: J3, J5, J12. 2-pin B2B-XH-A: J4, J6, J7.",
                "The housing is keyed: set it square on its silkscreen outline, pin 1 on the left on every one "
                "(red '1'). The wall with the two slots faces the board edge, as the outline shows.",
                "Tape across the row of six and solder them in one pass; flip the board on a flat foam pad."]),
    dict(slug="terminals", kind="solder", title="Screw terminals (Phoenix 5.08 mm)", refs=["J1", "J18", "J2"],
         marks=[("J1", "1", "+"), ("J1", "2", "-"), ("J18", "1", "+"), ("J18", "2", "-"), ("J2", "1", "A"),
                ("J2", "2", "B"), ("J2", "3", "G")],
         notes=["J1 and J18: 2-way 1715721. J2: 3-way 1715734. Wire openings face OUT over the board edge.",
                "J1 (power in) and J18 (5 V out): + is the LOWER screw (pin 1, at the small triangle), GND the upper "
                "one. The '7-30V +' and '5V OUT' text above the blocks is a label, not the + position.",
                "J2 (RS485): A is on the RIGHT, GND on the left (the block is turned 180 degrees). J12, the JST-XH "
                "alternative above it, runs the other way: A on the left."]),
    dict(slug="electrolytics", kind="solder", title="Electrolytic capacitors C1, C4", refs=["C1", "C4"],
         marks=[("C1", "1", "+"), ("C4", "1", "+")],
         notes=["C1: 100 uF 50 V (EEU-FR1H101, 8 mm, input side). C4: 100 uF 16 V (EEU-FR1C101, 6.3 mm, 5 V side). "
                "Do not swap them: C4 on the input would see up to 30 V.",
                "Polarity: the long lead (+) goes in the LEFT hole (red '+', square pad). The stripe on the can "
                "(minus) faces RIGHT.",
                "Sit them flat on the board; bend the leads out slightly to hold them while soldering."]),
    dict(slug="traco", kind="solder", title="U1: TRACO TSR 1-2450 regulator (last)", refs=["U1"],
         marks=[("U1", "1", "1")],
         notes=["Tallest part, so last. Pin 1 (VIN) goes in the LEFT, square pad (red '1'); pin 1 is marked on the "
                "TSR's printed face. Pins: 1 VIN, 2 GND, 3 +5 V out.",
                "Set the body over its silkscreen outline. Solder the middle pin, check it stands straight, then the "
                "outer two."]),
    dict(slug="bringup", kind="check", title="Bring-up, no ESP32 fitted", refs=["J1", "J18", "D4", "J19"],
         marks=[("J1", "1", "+"), ("J1", "2", "-"), ("J18", "1", "+"), ("J18", "2", "-"), ("D4", "1", "K")],
         notes=["DevKit OUT of its socket. Bench supply 12 V, current limit 100 mA, into J1: + on the lower screw.",
                "Switch on: D4 lights, the supply stays in constant-voltage mode. Note the idle current (expect "
                "about 5-15 mA at 12 V). Above 50 mA, or the supply in current limit: switch off and look for a "
                "bridge or a reversed C1/C4.",
                "Meter J18 (+ lower, - upper) or J19: 4.9-5.1 V.",
                "Optional: swap the leads at J1 (still limited to 100 mA): D1 blocks, nothing lights, almost no "
                "current."]),
    dict(slug="selftest", kind="check", title="Self-test probe points (ESP32 fitted)",
         refs=["J6", "J7", "J3", "J4", "J8", "JP1", "J15", "J2", "JP2", "J10"],
         marks=[("J6", "1", "S"), ("J7", "1", "S"), ("J3", "1", "S"), ("J4", "1", "S"), ("JP1", "3", "3"),
                ("J15", "2", "T"), ("J15", "3", "R"), ("J2", "1", "A"), ("J2", "2", "B"), ("J8", "4", "G")],
         notes=["Power off, insert the DevKit (antenna to the top edge). Power J1 at 12 V (limit 300 mA) and plug "
                "the DevKit's USB in for the serial link.",
                "Flash hardware/selftest/CarrierSelfTest and open a serial monitor at 115200.",
                "(b) 5 V outputs: meter between the 'S' pin and GND of J6 (dome, IO26), J7 (body, IO27), J3 (motor "
                "S1, IO22), J4 (SyRen, IO25).",
                "(c) coin LEDs: J8 pins 1-3 (330R in series), pin 4 GND (red 'G').",
                "(d) loopback: JP1 on 2-3 and a shunt across J15 pins 2-3 ('T' and 'R') (or a wire J5 pin 2 to pin 3).",
                "(e) RS485: meter J2 A to B; for the dongle test JP1 goes to 1-2.",
                "(f) I2C: J10 (3V3, GND, SDA13, SCL14)."]),
]


# ------------------------------------------------------------------------------------------------- geometry
def load_board():
    brd = pcbnew.LoadBoard(str(PCB))
    fps = {fp.GetReference(): fp for fp in brd.GetFootprints()}
    edge = brd.GetBoardEdgesBoundingBox()
    mm = pcbnew.ToMM
    return fps, (mm(edge.GetX()), mm(edge.GetY()), mm(edge.GetRight()), mm(edge.GetBottom()))


def boxes(fp):
    """Highlight rectangles (mm): the courtyard, or for the DevKit (no courtyard) one strip per pin row."""
    mm = pcbnew.ToMM
    crt = fp.GetCourtyard(pcbnew.F_CrtYd).BBox()
    if crt.GetWidth() > 0:
        return [(mm(crt.GetX()), mm(crt.GetY()), mm(crt.GetRight()), mm(crt.GetBottom()))]
    cols = {}
    for p in fp.Pads():
        x, y = round(mm(p.GetPosition().x), 1), mm(p.GetPosition().y)
        cols.setdefault(x, []).append(y)
    return [(x - 1.5, min(ys) - 1.5, x + 1.5, max(ys) + 1.5) for x, ys in sorted(cols.items())]


def pad_xy(fp, num):
    for p in fp.Pads():
        if p.GetNumber() == num:
            return pcbnew.ToMM(p.GetPosition().x), pcbnew.ToMM(p.GetPosition().y)
    raise SystemExit(f"{fp.GetReference()} has no pad {num}")


# ------------------------------------------------------------------------------------------------- render
def render_base(tmp: Path):
    png = tmp / "top.png"
    subprocess.run([str(CLI), "pcb", "render", "--side", "top", "--width", str(RENDER_W), "--height", str(RENDER_H),
                    "--quality", "basic", "--background", "transparent", "-o", str(png), str(PCB)],
                   check=True, capture_output=True)
    im = Image.open(png).convert("RGBA")
    bbox = im.getchannel("A").getbbox()          # the board (nothing overhangs its edge on this layout)
    bg = Image.new("RGBA", im.size, (24, 24, 24, 255))
    bg.alpha_composite(im)
    return bg.convert("RGB"), bbox


def make_map(base, bbox, edge, fps, step, done_refs):
    x0, y0, x1, y1 = bbox
    ex0, ey0, ex1, ey1 = edge
    sx, sy = (x1 - x0) / (ex1 - ex0), (y1 - y0) / (ey1 - ey0)

    def px(x, y):
        return x0 + (x - ex0) * sx, y0 + (y - ey0) * sy

    def rect(b, grow=0.6):
        a = px(b[0] - grow, b[1] - grow)
        c = px(b[2] + grow, b[3] + grow)
        return [a[0], a[1], c[0], c[1]]

    im = base.copy()
    # dim everything, then paste the highlighted parts back at full brightness
    dim = Image.blend(im, Image.new("RGB", im.size, (0, 0, 0)), 0.62)
    mask = Image.new("L", im.size, 0)
    md = ImageDraw.Draw(mask)
    for ref in step["refs"]:
        for b in boxes(fps[ref]):
            md.rectangle(rect(b), fill=255)
    dim.paste(im, (0, 0), mask)
    im = dim
    d = ImageDraw.Draw(im)
    f_ref = ImageFont.truetype(FONT, 34)
    f_mark = ImageFont.truetype(FONT, 26)
    f_title = ImageFont.truetype(FONT, 44)
    for ref in done_refs:
        if ref in step["refs"]:
            continue
        for b in boxes(fps[ref]):
            d.rectangle(rect(b), outline=DONE, width=2)
    for ref in step["refs"]:
        bs = boxes(fps[ref])
        for b in bs:
            d.rectangle(rect(b), outline=HILITE, width=5)
        if len(step["refs"]) <= 3 and max(b[2] - b[0] for b in bs) < 6:   # a lone small part: ring it
            r0 = rect(bs[0])
            cx, cy = (r0[0] + r0[2]) / 2, (r0[1] + r0[3]) / 2
            d.ellipse([cx - 90, cy - 90, cx + 90, cy + 90], outline=HILITE, width=6)
        r = rect(bs[0])
        tw = d.textlength(ref, font=f_ref)
        ty = r[1] - 40 if r[1] - 40 > y0 else r[3] + 4
        d.rectangle([r[0], ty, r[0] + tw + 10, ty + 38], fill=HILITE)
        d.text((r[0] + 5, ty + 1), ref, font=f_ref, fill=(0, 0, 0))
    for ref, pad, text in step.get("marks", []):
        cx, cy = px(*pad_xy(fps[ref], pad))
        rad = 19
        d.ellipse([cx - rad, cy - rad, cx + rad, cy + rad], fill=MARK, outline=(255, 255, 255), width=3)
        tw = d.textlength(text, font=f_mark)
        d.text((cx - tw / 2, cy - 15), text, font=f_mark, fill=(255, 255, 255))
    # crop to the board plus a title band
    m = 20
    crop = im.crop((x0 - m, y0 - m, x1 + m, y1 + m))
    out = Image.new("RGB", (crop.width, crop.height + 70), (24, 24, 24))
    out.paste(crop, (0, 70))
    ImageDraw.Draw(out).text((m, 12), step["title"], font=f_title, fill=(255, 255, 255))
    h = round(out.height * MAP_W / out.width)
    return out.resize((MAP_W, h), Image.LANCZOS)


# ------------------------------------------------------------------------------------------------- checklist
def part_rows(b, refs):
    rows = []
    for ref in refs:
        dev, value, _ = b.parts[ref]
        rows.append((ref, value, boards.DEVICES[dev]["fp"][1]))
    return rows


CSS = """
body{font:15px/1.45 system-ui,Segoe UI,Arial,sans-serif;margin:0;background:#f4f4f2;color:#1d1d1d}
header{background:#1d2b22;color:#fff;padding:18px 24px}header h1{margin:0 0 4px;font-size:22px}
header p{margin:0;color:#cfd8d2}main{max-width:1100px;margin:0 auto;padding:16px}
section{background:#fff;border:1px solid #ddd;border-radius:8px;margin:0 0 18px;padding:14px 18px;break-inside:avoid}
section h2{margin:0 0 8px;font-size:19px}section img{width:100%;border-radius:4px;margin:8px 0}
table{border-collapse:collapse;width:100%;margin:6px 0}td,th{border-bottom:1px solid #e3e3e3;padding:4px 6px;text-align:left;font-size:14px}
th{background:#f0f0ec}.boards{display:flex;flex-wrap:wrap;gap:6px;margin:8px 0}
.boards label{border:1px solid #bbb;border-radius:4px;padding:3px 8px;cursor:pointer;user-select:none}
.boards input{margin-right:4px}.boards label.on{background:#d7f0d9;border-color:#5aa865}
.kind{font-size:12px;color:#666;text-transform:uppercase;letter-spacing:.05em}
.bar{display:flex;gap:12px;align-items:center;margin:0 0 14px}button{padding:6px 12px}
#prog{font-weight:600}
@media print{.bar{display:none}section{border:none}}
"""

JS = """
const KEY='shadow-carrier-assembly-v1';
let st=JSON.parse(localStorage.getItem(KEY)||'{}');
function paint(){let n=0,t=0;document.querySelectorAll('.boards input').forEach(c=>{t++;c.checked=!!st[c.id];
 c.parentElement.classList.toggle('on',c.checked);if(c.checked)n++;});
 document.getElementById('prog').textContent=n+' / '+t+' ticks';}
document.addEventListener('change',e=>{if(e.target.matches('.boards input')){st[e.target.id]=e.target.checked;
 localStorage.setItem(KEY,JSON.stringify(st));paint();}});
document.getElementById('reset').onclick=()=>{if(confirm('Clear every tick?')){st={};localStorage.removeItem(KEY);paint();}};
paint();
"""


def checklist(b, maps, nboards=10):
    esc = html.escape
    parts = [f"<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'><title>SHADOW ESP32 carrier: assembly "
             f"checklist</title><style>{CSS}</style></head><body>",
             "<header><h1>SHADOW ESP32 carrier v1: hand assembly and test</h1><p>Generated by "
             "tools/pcb/assembly_maps.py from boards.py and the routed board. Do each step on all boards before the "
             "next. Ticks are saved in this browser (localStorage).</p></header><main>",
             "<div class='bar'><span id='prog'></span><button id='reset'>Clear ticks</button>"
             "<button onclick='window.print()'>Print</button></div>"]
    for i, (step, png) in enumerate(zip(STEPS, maps)):
        b64 = base64.b64encode(png).decode("ascii")
        parts.append(f"<section id='{step['slug']}'><div class='kind'>Step {i} &middot; {esc(step['kind'])}</div>"
                     f"<h2>{esc(step['title'])}</h2>")
        if step["kind"] == "solder":
            parts.append("<table><tr><th>Ref</th><th>Part</th><th>Footprint</th></tr>")
            for ref, value, fp in part_rows(b, step["refs"]):
                parts.append(f"<tr><td>{esc(ref)}</td><td>{esc(value)}</td><td>{esc(fp)}</td></tr>")
            parts.append("</table>")
        parts.append("<ul>" + "".join(f"<li>{esc(n)}</li>" for n in step["notes"]) + "</ul>")
        parts.append(f"<img alt='{esc(step['title'])} placement map' src='data:image/jpeg;base64,{b64}'>")
        parts.append("<div class='boards'>" + "".join(
            f"<label><input type='checkbox' id='{step['slug']}-{k}'>Board {k}</label>" for k in range(1, nboards + 1))
            + "</div></section>")
    parts.append(f"</main><script>{JS}</script></body></html>")
    return "\n".join(parts)


def main():
    b = boards.carrier()
    fps, edge = load_board()
    hand = {r for r, (dev, _, _) in b.parts.items() if dev in jlc_files.THT}
    stepped = {r for s in STEPS if s["kind"] == "solder" for r in s["refs"]}
    if hand != stepped:
        raise SystemExit(f"hand-soldered parts and STEPS disagree: missing {sorted(hand - stepped)}, "
                         f"extra {sorted(stepped - hand)}")
    IMG.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        base, bbox = render_base(Path(td))
    done, jpgs = [], []
    for i, step in enumerate(STEPS):
        im = make_map(base, bbox, edge, fps, step, done)
        path = IMG / f"step{i:02d}_{step['slug']}.png"
        im.quantize(256, method=Image.Quantize.FASTOCTREE).save(path, optimize=True)   # ~1/3 the size
        buf = io.BytesIO()
        im.save(buf, "JPEG", quality=82, optimize=True)
        jpgs.append(buf.getvalue())
        if step["kind"] == "solder":
            done += step["refs"]
        print(f"{path.relative_to(ROOT)}  ({len(step['refs'])} parts)")
    (OUT / "assembly_checklist.html").write_text(checklist(b, jpgs), encoding="utf-8")
    print(f"{(OUT / 'assembly_checklist.html').relative_to(ROOT)}")


if __name__ == "__main__":
    main()
