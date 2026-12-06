# When the carrier boards arrive (board v1)

These notes are for the **v1 boards ordered from JLCPCB on 2026-12-05**: 10 PCBs, all 10 assembled, git tag
`carrier-v1`. JLC has already fitted the small surface-mount parts; you solder the rest. Read this page before you
solder anything or connect power.

The step-by-step tools are in [assembly/README.md](assembly/README.md):
- `assembly/assembly_checklist.html`: maps and tick boxes for 10 boards.
- `selftest/CarrierSelfTest`: the test firmware.
- `assembly/digikey_cart_10boards.csv`: the parts to order.

## The five placement traps on v1

Board v1.1 fixes these. On v1, work around them as follows.

| # | Where | The trap | What to do |
|---|---|---|---|
| 1 | **J1**, power in (top right) | The "7-30V +" text is printed beside the **GND** screw. **+ is the lower screw**: pad 1, next to the small triangle. | Mark the lower screw with red paint or a marker. Wired backwards, D1 blocks the power and the board stays dark; nothing is damaged. |
| 2 | **J18**, 5 V out (right edge) | Same as J1: **+ is the lower screw**. | This output has **no reverse protection**. Check the polarity with a meter before connecting a load. It is limited to 0.5 A. |
| 3 | **J2**, RS485 screw terminal (bottom left) | Its wire openings face **into the board**, about 3 mm from J12. From left to right it reads **G B A** (A on the right). J12 above it reads A B GND from left to right. | Use **J12**, the JST-XH connector, for the RS485 cable; J2 can stay empty. If you use J2, put the wires in before anything is plugged into J12. |
| 4 | ESP32 **USB port** | The DevKit's micro-USB plug points down toward J2 and J12. A straight plug hits J2's screw heads. | Use an **up-angled micro-USB cable**, or flash the ESP32 out of its socket. |
| 5 | **D4**, power LED | JLC had none in stock, so D4 is empty. | Hand-solder a green 0805 LED (Lite-On LTST-C171GKT). The cathode mark goes to the **K** pad. Check it with a meter's diode test first. |

## Settings and limits to remember

- **Power input:** 7–30 V only. A 24 V pack is fine; a 7S Li-ion pack is 29.4 V when full. **Never** connect a 36 V
  hoverboard pack (42 V when full) or a 48 V pack. The input TVS diode clamps above 33 V. Use a separate step-down
  converter for those.
- **ESP32 DevKitC:** check that the row spacing is **25.4 mm** before ordering. Some clones are 22.86 mm and won't fit.
  The antenna end goes to the **top** edge (pin 1, 3V3, top-left).
- **JP1** (motor receive): **1-2 = RS485** for the ZLAC8015D, **2-3 = hoverboard**. It does nothing for the Sabertooth.
- **JP2** (TERM): fit it for the ZLAC8015D, so the carrier end of the RS485 pair is terminated.
- **SyRen:** with a Sabertooth it shares J3. With the ZLAC or hoverboard it moves to **J4**.
- **Dome MarcDuino:** J6. **Body MarcDuino:** J7. These are 5 V serial outputs at 9600 baud.

## Bring-up order (each step on all 10 boards before the next)

1. Look over JLC's parts against the first map in the checklist. Check U3 and U4 pin 1 and the diode stripes.
2. Solder D4, the headers and sockets, the JST-XH connectors, the terminals, C1 and C4 (watch the polarity), and the
   TRACO regulator last.
3. **No ESP32 in the socket yet.** Set a bench supply to 12 V with a 100 mA current limit and connect it to J1 (+ on
   the lower screw). Check: D4 lights, **5.0 V on J18**, and **3.3 V does not appear yet** (it comes from the DevKit).
   The idle current is about 5–15 mA (estimated).
4. Plug the DevKit in, flash `hardware/selftest/CarrierSelfTest`, and run all the tests with `r`. The tests are on
   the last two maps.
5. Flash SHADOW. On first boot, type `show` in the serial monitor at 115200 and choose the drive, for example
   `drive zlac`, then `save` and `reboot`. Set the wheel directions with the droid on blocks. All the settings are in
   [../docs/SETTINGS.md](../docs/SETTINGS.md).

## Wiring

The cable drawings, cut list and labels are in [harness/](harness/README.md); start from the overview for your foot
drive. The mounting tray to print is in [tray/](tray/README.md). Its comb leaves finger room in front of J3–J7 and the
right-edge terminals.
