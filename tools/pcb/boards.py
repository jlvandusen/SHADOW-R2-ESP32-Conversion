"""SHADOW ESP32 carrier board: devices (symbol pins + KiCad footprint + pin->pad map) and the board (parts,
edge hints, nets). Pure data, written out by gen_kicad.py (run it with KiCad's Python).

The pin assignment matches Config.h in both sketches:
  UART2 motor port  GPIO21 RX / GPIO22 TX  -> Sabertooth+SyRen (5 V buffered) | MAX3485 RS485 (ZLAC8015D) | hoverboard (3.3 V)
  UART1             GPIO26 TX              -> dome MarcDuino (5 V buffered)
  soft serial       GPIO27 TX              -> body MarcDuino (5 V buffered)
  soft serial       GPIO25 TX              -> SyRen alone (5 V buffered), when the motor port is RS485/hoverboard
  RS485 DE+/RE      GPIO33                 (RS485_DE_PIN 33)
  USB Host Shield   SCK18 MISO19 MOSI23 SS5 INT17 (USB Host Shield 2.0 library defaults on ESP32)
  coin-slot LEDs    GPIO2, GPIO4, GPIO32
  I2C (spare)       SDA13 SCL14            spare IO15, IO34, IO35 (34/35 are inputs only)

Coordinates: board x right, y down, origin top-left, mm. Rectangular board: parts are shelf-packed in add order,
edge-hinted parts (connectors) line their edge.
"""
from __future__ import annotations

# ----------------------------------------------------------------------------- devices
DEVKIT_LEFT = ["3V3", "EN", "IO36", "IO39", "IO34", "IO35", "IO32", "IO33", "IO25", "IO26", "IO27", "IO14", "IO12",
               "GND1", "IO13", "SD2", "SD3", "CMD", "5V"]
DEVKIT_RIGHT = ["GND2", "IO23", "IO22", "TX0", "RX0", "IO21", "GND3", "IO19", "IO18", "IO5", "IO17", "IO16", "IO4",
                "IO0", "IO2", "IO15", "SD1", "SD0", "CLK"]

DEVICES = {
    "ESP32_DEVKITC_38": dict(prefix="U", fp=("custom", "DEVKIT38"), left=DEVKIT_LEFT, right=DEVKIT_RIGHT,
                             note="ESP32-DevKitC 38-pin (WROOM-32), antenna end at pin 1; rows 25.4 mm apart. VERIFY the "
                                  "row spacing of your DevKit (some clones are 22.86 mm) and fit 2x 1x19 female headers."),
    "TSR1": dict(prefix="U", fp=("Converter_DCDC", "Converter_DCDC_TRACO_TSR-1_THT"), left=["VIN", "GND"], right=["VOUT"],
                 pads={"VIN": "1", "GND": "2", "VOUT": "3"}),
    "74AHCT125": dict(prefix="U", fp=("Package_SO", "SOIC-14_3.9x8.7mm_P1.27mm"),
                      left=["1OE", "1A", "1Y", "2OE", "2A", "2Y", "GND"], right=["VCC", "4OE", "4A", "4Y", "3OE", "3A", "3Y"],
                      pads={"1OE": "1", "1A": "2", "1Y": "3", "2OE": "4", "2A": "5", "2Y": "6", "GND": "7", "3Y": "8", "3A": "9",
                            "3OE": "10", "4Y": "11", "4A": "12", "4OE": "13", "VCC": "14"}),
    "MAX3485": dict(prefix="U", fp=("Package_SO", "SOIC-8_3.9x4.9mm_P1.27mm"), left=["RO", "nRE", "DE", "DI"],
                    right=["VCC", "B", "A", "GND"],
                    pads={"RO": "1", "nRE": "2", "DE": "3", "DI": "4", "GND": "5", "A": "6", "B": "7", "VCC": "8"}),
    "SM712": dict(prefix="D", fp=("Package_TO_SOT_SMD", "SOT-23"), left=["IO1", "IO2"], right=["GND"],
                  pads={"IO1": "1", "IO2": "2", "GND": "3"}),
    "D_SMA": dict(prefix="D", fp=("Diode_SMD", "D_SMA"), left=["A"], right=["K"], pads={"K": "1", "A": "2"}),
    "D_SMB": dict(prefix="D", fp=("Diode_SMD", "D_SMB"), left=["A"], right=["K"], pads={"K": "1", "A": "2"}),
    "LED": dict(prefix="D", fp=("LED_SMD", "LED_0805_2012Metric"), left=["A"], right=["K"], pads={"K": "1", "A": "2"}),
    "R": dict(prefix="R", fp=("Resistor_SMD", "R_0805_2012Metric"), left=["1"], right=["2"]),
    "C": dict(prefix="C", fp=("Capacitor_SMD", "C_0805_2012Metric"), left=["1"], right=["2"]),
    "C1206": dict(prefix="C", fp=("Capacitor_SMD", "C_1206_3216Metric"), left=["1"], right=["2"]),
    "CPOL8": dict(prefix="C", fp=("Capacitor_THT", "CP_Radial_D8.0mm_P3.50mm"), left=["+"], right=["-"], pads={"+": "1", "-": "2"}),
    "CPOL6": dict(prefix="C", fp=("Capacitor_THT", "CP_Radial_D6.3mm_P2.50mm"), left=["+"], right=["-"], pads={"+": "1", "-": "2"}),
    "FUSE": dict(prefix="F", fp=("Fuse", "Fuse_1812_4532Metric"), left=["1"], right=["2"]),
    "TB2": dict(prefix="J", fp=("TerminalBlock_Phoenix", "TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"),
                left=["1", "2"], right=[]),
    "TB3": dict(prefix="J", fp=("TerminalBlock_Phoenix", "TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal"),
                left=["1", "2", "3"], right=[]),
    "XH2": dict(prefix="J", fp=("Connector_JST", "JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical"), left=["1", "2"], right=[]),
    "XH3": dict(prefix="J", fp=("Connector_JST", "JST_XH_B3B-XH-A_1x03_P2.50mm_Vertical"), left=["1", "2", "3"], right=[]),
    "HDR2": dict(prefix="JP", fp=("Connector_PinHeader_2.54mm", "PinHeader_1x02_P2.54mm_Vertical"), left=["1", "2"], right=[]),
    "HDR3": dict(prefix="JP", fp=("Connector_PinHeader_2.54mm", "PinHeader_1x03_P2.54mm_Vertical"), left=["1", "2", "3"], right=[]),
    "HDR4": dict(prefix="J", fp=("Connector_PinHeader_2.54mm", "PinHeader_1x04_P2.54mm_Vertical"), left=["1", "2", "3", "4"], right=[]),
    "HDR5": dict(prefix="J", fp=("Connector_PinHeader_2.54mm", "PinHeader_1x05_P2.54mm_Vertical"), left=["1", "2", "3", "4", "5"], right=[]),
    "HDR8": dict(prefix="J", fp=("Connector_PinHeader_2.54mm", "PinHeader_1x08_P2.54mm_Vertical"),
                 left=["1", "2", "3", "4", "5", "6", "7", "8"], right=[]),
}


def pins(dev):
    d = DEVICES[dev]
    return d["left"] + d["right"]


def pad_of(dev, pin):
    return DEVICES[dev].get("pads", {}).get(pin, pin)


class Board:
    def __init__(self, name, title, outline, holes, hole_fp):
        self.name, self.title, self.outline, self.holes, self.hole_fp = name, title, outline, holes, hole_fp
        self.parts, self.nets, self.edges = {}, {}, {}

    def add(self, ref, dev, value, x=0, y=0, rot=0, edge=None):
        if ref in self.parts:
            raise SystemExit(f"{self.name}: duplicate ref {ref}")
        self.parts[ref] = (dev, value, (x, y, rot))
        if edge:
            self.edges[ref] = edge

    def net(self, name, *pins_):
        for ref, pin in pins_:
            if ref not in self.parts:
                raise SystemExit(f"{self.name}: net {name}: unknown part {ref}")
            if pin not in pins(self.parts[ref][0]):
                raise SystemExit(f"{self.name}: net {name}: {ref} ({self.parts[ref][0]}) has no pin {pin}")
        self.nets.setdefault(name, []).extend(pins_)

    def check(self):
        seen = {}
        for n, pl in self.nets.items():
            for rp in pl:
                if rp in seen and seen[rp] != n:
                    raise SystemExit(f"{self.name}: {rp} is on both {seen[rp]} and {n}")
                seen[rp] = n
        return len(self.parts), len(self.nets)


def corner_holes(w, h, inset):
    return [(inset, inset), (w - inset, inset), (w - inset, h - inset), (inset, h - inset)]


W, H = 120.0, 100.0


def carrier():
    b = Board("SHADOW-ESP32-CARRIER", "SHADOW ESP32 carrier v1.1", ("rect", W, H), corner_holes(W, H, 4.0), "MountingHole_3.2mm_M3")
    b.manual = True   # hand placement: x, y = courtyard centre (mm), never moved by the generator
    a = b.add
    # ESP32 DevKitC, antenna end (pin 1) at the top edge; its USB plug points down into a low-parts zone
    a("U2", "ESP32_DEVKITC_38", "ESP32-DevKitC 38-pin (socketed)", 24, 28.5)
    # power: J1 -> F1 -> D1 -> (D2, C1, C2) -> U1 -> (C3, C4), top right
    a("J1", "TB2", "POWER IN 7-30 V: 1 +, 2 GND", 113.5, 16, 90)
    a("F1", "FUSE", "PTC 1812L075/33 (0.75 A, 33 V)", 91, 8)
    a("D1", "D_SMA", "SS34 reverse-polarity", 91, 14)
    a("D2", "D_SMB", "SMBJ33A input TVS", 91, 21)
    a("C1", "CPOL8", "100 uF 50 V", 79, 12)
    a("C2", "C1206", "10 uF 50 V X7R", 79, 21)
    a("U1", "TSR1", "TRACO TSR 1-2450 (5 V 1 A, 6.5-36 V in)", 64, 9)
    a("C3", "C1206", "10 uF 16 V X7R", 58, 20)
    a("C4", "CPOL6", "100 uF 16 V", 67, 21)
    a("R12", "R", "1k", 57, 26)
    a("D4", "LED", "LED green 5 V on", 62, 27)
    # 5 V buffer and its series resistors
    a("U3", "74AHCT125", "74AHCT125 quad buffer, 3.3 V -> 5 V", 62, 40)
    a("C5", "C", "100 nF", 62, 48)
    a("R1", "R", "100R", 70, 35)   # dome MD
    a("R2", "R", "100R", 70, 38)   # body MD
    a("R3", "R", "100R", 70, 41)   # Sabertooth bus
    a("R4", "R", "100R", 70, 44)   # SyRen alone
    # RS485
    a("U4", "MAX3485", "MAX3485 RS485 transceiver 3.3 V", 82, 40)
    a("C6", "C", "100 nF", 82, 46)
    a("R8", "R", "10k", 82, 50)    # DE pull-down: receive by default
    a("D3", "SM712", "SM712 RS485 TVS", 93, 40)
    a("R7", "R", "120R", 93, 46)   # RS485 termination
    a("JP2", "HDR2", "RS485 120R termination on/off", 93, 53)
    # motor RX select and hoverboard resistors
    a("JP1", "HDR3", "MOTOR RX select: 1-2 RS485, 2-3 HOVERBOARD", 76, 57)
    a("R5", "R", "100R", 69, 54)   # hoverboard TX
    a("R6", "R", "1k", 69, 58)     # hoverboard RX
    # coin LED resistors (low parts only under the DevKit's USB plug)
    a("R9", "R", "330R", 30, 66)
    a("R10", "R", "330R", 30, 69)
    a("R11", "R", "330R", 30, 72)
    # bottom edge: drive and MarcDuino connectors
    # v1.1: J2 moved to the right edge (rot 90 = wire entries face the edge, like J1/J18); v1 had it at
    # (18, 92, 180) with its entries facing into the board and in the DevKit USB plug's path
    a("J2", "TB3", "RS485 to ZLAC8015D: 1 A, 2 B, 3 GND", 113.5, 79, 90)
    a("J3", "XH3", "SABERTOOTH/SYREN S1 bus: 1 S1, 2 S1, 3 0V", 37, 94)
    a("J4", "XH2", "SYREN alone: 1 S1, 2 0V", 52, 94)
    a("J5", "XH3", "HOVERBOARD USART 3.3 V: 1 GND, 2 TX>board RX, 3 RX<board TX", 67, 94)
    a("J6", "XH2", "DOME MARCDUINO: 1 SER, 2 GND", 84, 94)
    a("J7", "XH2", "BODY MARCDUINO: 1 SER, 2 GND", 99, 94)
    # left edge: USB host header and coin LEDs; right edge: I2C and spare
    a("J9", "HDR8", "USB HOST MINI: 3V3 GND SCK MISO MOSI SS INT VBUS5V", 4, 69)
    a("J8", "HDR4", "COIN LEDS: 1 LED1, 2 LED2, 3 LED3, 4 GND", 4, 85.5)
    a("J10", "HDR4", "I2C: 3V3 GND SDA13 SCL14", 116, 44)
    a("J11", "HDR5", "SPARE: 3V3 GND IO15 IO34 IO35", 116, 60)

    # alternative connectors, wired in parallel: 2.54 mm dupont headers under each JST-XH, XH for RS485, 5 V out
    # v1.1: J12 beside J2, out of the USB plug's path (v1: 18, 80)
    a("J12", "XH3", "RS485 alt (JST-XH): 1 A, 2 B, 3 GND", 101.5, 73, 90)
    a("J13", "HDR2", "ST/SYREN bus dupont: 1 S1, 2 0V", 37, 85.5, 90)
    a("J14", "HDR2", "SYREN alone dupont: 1 S1, 2 0V", 52, 85.5, 90)
    a("J15", "HDR3", "HOVERBOARD dupont: 1 GND, 2 TX, 3 RX", 67, 85.5, 90)
    a("J16", "HDR2", "DOME MD dupont: 1 SER, 2 GND", 84, 85.5, 90)
    a("J17", "HDR2", "BODY MD dupont: 1 SER, 2 GND", 99, 85.5, 90)
    a("J18", "TB2", "5 V OUT (max 0.5 A): 1 +5V, 2 GND", 113.5, 30, 90)
    a("J19", "HDR2", "5 V OUT dupont: 1 +5V, 2 GND", 104, 30)

    # no copper under the WROOM antenna (Bluetooth for Bluepad32)
    b.keepouts = [(8.5, 0, 39.5, 4.3)]   # above the pin-1 row (pads at y 5.64)
    b.labels = [
        (24, 60.5, "ESP32 USB", 1.0),
        (113.5, 8.2, "7-30V IN", 1.0), (108, 23.5, "5V OUT", 1.0),
        # v1.1: polarity beside each screw (pad 1 = + is the lower screw on J1 and J18)
        (106.9, 18.55, "+", 1.5), (106.9, 13.46, "-", 1.5), (106.9, 32.55, "+", 1.5), (106.9, 27.46, "-", 1.5),
        # J2 pins, lowest first: A, B, GND; J12 label above it
        (105.8, 84.08, "A", 1.0), (105.8, 79.0, "B", 1.0), (105.8, 73.92, "G", 1.0),
        (113.5, 69.0, "RS485", 1.0), (101.5, 66.2, "485", 0.9),
        (37, 81, "ST/SYREN", 1.0), (52, 81, "SYREN", 1.0),
        (67, 81, "HOVER", 1.0), (84, 81, "DOME MD", 1.0), (99, 81, "BODY MD", 1.0),
        (9.5, 59, "USB HOST", 1.0), (8.5, 80, "COIN", 0.9), (110, 44, "I2C", 1.0), (110, 60, "SPARE", 1.0),
        (76, 62, "RX: 485|HOV", 0.9), (93, 57, "TERM", 0.9),
        (75, 70, "SHADOW ESP32 carrier v1.1", 1.5), (75, 73.5, "github.com/jlvandusen/SHADOW-R2-ESP32-Conversion", 0.8),
    ]
    n = b.net
    # power
    n("VIN_RAW", ("J1", "1"), ("F1", "1"))
    n("VIN_F", ("F1", "2"), ("D1", "A"))
    n("VIN", ("D1", "K"), ("D2", "K"), ("C1", "+"), ("C2", "1"), ("U1", "VIN"))
    n("+5V", ("U1", "VOUT"), ("C3", "1"), ("C4", "+"), ("U2", "5V"), ("U3", "VCC"), ("C5", "1"), ("J9", "8"), ("R12", "1"), ("J18", "1"), ("J19", "1"))
    n("+3V3", ("U2", "3V3"), ("U4", "VCC"), ("C6", "1"), ("J9", "1"), ("J10", "1"), ("J11", "1"))
    n("GND", ("J1", "2"), ("D2", "A"), ("C1", "-"), ("C2", "2"), ("U1", "GND"), ("C3", "2"), ("C4", "-"),
      ("U2", "GND1"), ("U2", "GND2"), ("U2", "GND3"), ("U3", "GND"), ("U3", "1OE"), ("U3", "2OE"), ("U3", "3OE"), ("U3", "4OE"),
      ("C5", "2"), ("U4", "GND"), ("C6", "2"), ("D3", "GND"), ("R8", "2"), ("D4", "K"),
      ("J2", "3"), ("J3", "3"), ("J4", "2"), ("J5", "1"), ("J6", "2"), ("J7", "2"), ("J8", "4"), ("J9", "2"), ("J10", "2"), ("J11", "2"),
      ("J12", "3"), ("J13", "2"), ("J14", "2"), ("J15", "1"), ("J16", "2"), ("J17", "2"), ("J18", "2"), ("J19", "2"))
    n("PWR_LED", ("R12", "2"), ("D4", "A"))
    # 5 V buffered serial outputs
    n("DOME_TX_3V3", ("U2", "IO26"), ("U3", "1A"))
    n("DOME_TX_5V", ("U3", "1Y"), ("R1", "1"))
    n("DOME_SER", ("R1", "2"), ("J6", "1"), ("J16", "1"))
    n("BODY_TX_3V3", ("U2", "IO27"), ("U3", "2A"))
    n("BODY_TX_5V", ("U3", "2Y"), ("R2", "1"))
    n("BODY_SER", ("R2", "2"), ("J7", "1"), ("J17", "1"))
    n("MOTOR_TX", ("U2", "IO22"), ("U3", "3A"), ("U4", "DI"), ("R5", "1"))
    n("ST_TX_5V", ("U3", "3Y"), ("R3", "1"))
    n("ST_S1", ("R3", "2"), ("J3", "1"), ("J3", "2"), ("J13", "1"))
    n("SYREN_TX_3V3", ("U2", "IO25"), ("U3", "4A"))
    n("SYREN_TX_5V", ("U3", "4Y"), ("R4", "1"))
    n("SYREN_S1", ("R4", "2"), ("J4", "1"), ("J14", "1"))
    # motor port receive: jumper picks RS485 or hoverboard
    n("MOTOR_RX", ("U2", "IO21"), ("JP1", "2"))
    n("RS485_RO", ("U4", "RO"), ("JP1", "1"))
    n("HOVER_RX", ("JP1", "3"), ("R6", "1"))
    n("HOVER_RX_IN", ("R6", "2"), ("J5", "3"), ("J15", "3"))
    n("HOVER_TX", ("R5", "2"), ("J5", "2"), ("J15", "2"))
    # RS485
    n("RS485_DE", ("U2", "IO33"), ("U4", "nRE"), ("U4", "DE"), ("R8", "1"))
    n("RS485_A", ("U4", "A"), ("D3", "IO1"), ("J2", "1"), ("J12", "1"), ("JP2", "1"))
    n("RS485_TERM", ("JP2", "2"), ("R7", "1"))
    n("RS485_B", ("U4", "B"), ("D3", "IO2"), ("J2", "2"), ("J12", "2"), ("R7", "2"))
    # USB Host Shield mini (MAX3421E), USB Host Shield 2.0 library pins on ESP32
    n("SPI_SCK", ("U2", "IO18"), ("J9", "3"))
    n("SPI_MISO", ("U2", "IO19"), ("J9", "4"))
    n("SPI_MOSI", ("U2", "IO23"), ("J9", "5"))
    n("USB_SS", ("U2", "IO5"), ("J9", "6"))
    n("USB_INT", ("U2", "IO17"), ("J9", "7"))
    # coin-slot LEDs
    n("COIN1", ("U2", "IO2"), ("R9", "1"))
    n("COIN1_LED", ("R9", "2"), ("J8", "1"))
    n("COIN2", ("U2", "IO4"), ("R10", "1"))
    n("COIN2_LED", ("R10", "2"), ("J8", "2"))
    n("COIN3", ("U2", "IO32"), ("R11", "1"))
    n("COIN3_LED", ("R11", "2"), ("J8", "3"))
    # spare
    n("I2C_SDA", ("U2", "IO13"), ("J10", "3"))
    n("I2C_SCL", ("U2", "IO14"), ("J10", "4"))
    n("IO15", ("U2", "IO15"), ("J11", "3"))
    n("IO34", ("U2", "IO34"), ("J11", "4"))
    n("IO35", ("U2", "IO35"), ("J11", "5"))
    return b


ALL_BOARDS = (carrier,)
BOARD_QTY = {"SHADOW-ESP32-CARRIER": 1}
BOM_NOTES = "# SHADOW ESP32 carrier: see hardware/CARRIER_BOM.md\n"
