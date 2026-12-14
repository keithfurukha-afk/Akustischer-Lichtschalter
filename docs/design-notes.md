# Design notes: acoustic light switch (case v1)

ESP32-S3 clap switch that toggles Philips Hue lights, built on a 9 × 7 cm perfboard and housed in a 3D-printed case. This document describes the case design (v1), its dimensions, and the reasons behind each design choice.

**Main components:** ESP32-S3-DevKitC-1 N16R8, INMP441 I²S MEMS microphone, 5 mm status LED with 1 kΩ resistor, 100 µF capacitor, GTIWUNG 9 × 7 cm perfboard, USB-C cable to a phone charger.

**CAD files:** [`cad/`](../cad/): `case_body.step`/`.stl` and `case_lid.step`/`.stl`.

---

## 1. Design goals

- **Fully enclosed:** the case is closed on all sides except for the openings that are needed. This keeps dust and hair away from the electronics, since the switch runs 24/7.
- **Screwed together:** both the board and the lid are held by screws, so everything is well protected and stays firmly in place, but can still be opened again.
- **Openings only where needed:** a slot for the USB-C cable, a hole for the status LED and holes for the microphone.
- **Easy to print:** no supports, and edges designed to print cleanly.
- **One screw size:** M3 screws for everything.

---

## 2. Dimensions

| | Size |
|---|---|
| Outer size (closed) | 106 × 86 × 36.2 mm |
| Body height | 30.2 mm |
| Lid height | 6 mm (3 mm top plate + 3 mm rim) |
| Wall thickness | 6 mm |
| Floor thickness | 2 mm |
| Inner size | 94 × 74 mm |
| Gap between board edge and wall | 2 mm per side |
| Space above the board (lid closed) | 15 mm |

The board sits in the same orientation as in [`docs/images/board.jpg`](images/board.jpg): the **front is the short side**, where the USB-C ports of the ESP32 are.

---

## 3. Design choices

### Standoffs
The board is mounted on four **standoffs (Ø4 × 15 mm)**, on the board's mounting-hole spacing of **82 × 62 mm**. This keeps the underside of the board, with its wiring and solder joints, away from the floor, so the cables and connections can't get pressed or come loose. A 0.75 mm fillet at the base of each standoff makes it stronger.

### Self-tapping holes
All screw holes in the body are **Ø2.6 mm**, so the M3 screws cut their own thread in the plastic. No threads need to be modelled and no inserts are needed. The standoffs are printed with at least 3 perimeters so they are solid around the screw.

### Lid
The lid is **screwed on with four M3 screws** that go into the corners of the 6 mm walls, so the case is well protected and cannot open by accident.
- The lid is built like a cap: its **rim has the same outline and thickness as the wall**, so the closed case looks like one block.
- The top edge is **rounded (1.5 mm)** for a cleaner look.
- The lid holes have **counterbores (Ø6.5 × 3.2 mm)**, so the cylinder-head screws sit **flush** with the surface.

### Chamfers and fillets
Edges are designed for smooth printing:
| Edge | Treatment | Reason |
|---|---|---|
| Bottom edge on the print bed | 0.6 mm chamfer at 45° | Avoids elephant's foot; a chamfer prints on the bed without overhang |
| Vertical outer corners | 5 mm fillet | Smoother print and less warping |
| Lid top edge | 1.5 mm fillet | Look |
| Standoff bases | 0.75 mm fillet | Stronger standoffs |
| Tops of the screw holes | 0.3 mm chamfer | Guides the screw in and stops the edge from cracking |

### USB-C notch
A **30 × 12 mm notch** in the front wall for the USB-C cable. It starts at the centre line of the standoffs on the ESP32 side and runs towards the middle, so both USB-C ports of the DevKit can be reached. The bottom of the notch is level with the top of the standoffs, and the notch runs up to the top edge of the body.

I made it a **notch instead of a closed slot on purpose**:
- **No sag:** a closed slot would need a 30 mm bridge over its top edge, which tends to sag when printed. A notch is open at the top, so the body prints without any bridge.
- **Still a tight opening:** the top of the notch is exactly where the lid sits. When the lid is screwed on, its rim closes the notch, so the closed case still has a snug 30 × 12 mm opening around the cable.

### LED hole
A **Ø5.2 mm hole** in the lid, directly above the status LED, so the LED can be seen from outside. The 5 mm LED body fits into the hole and its rim stops it, so the LED can also be pushed up to sit flush.

### Microphone holes
The INMP441 picks up sound through a small hole in its round PCB, and on this board that hole points straight up. That's why the microphone opening is in the **lid, directly above the microphone**:
- **7 holes, Ø1.5 mm**, in a small hexagon (one in the centre, six around it, 3 mm apart). Several small holes let more sound through than a single hole.
- A **Ø12 × 1.5 mm pocket** on the underside of the lid holds a small piece of thin fabric (nylon stocking or speaker cloth). It keeps out fine dust without muffling the claps.
- The lid is only 1.5 mm thick at the holes, so the sound path stays short.

---

## 4. Hole sizes and fasteners

| Use | Hole size | Screw | Reason |
|---|---|---|---|
| Board standoffs | Ø2.6 mm, 12 mm deep | M3 × 10 or 12 | Self-tapping |
| Lid screw holes in the wall corners | Ø2.6 mm, 11 mm deep | M3 × 12 | Self-tapping, about 9 mm of thread |
| Lid clearance holes | Ø3.4 mm | – | Screw passes through freely |
| Lid counterbores | Ø6.5 × 3.2 mm | ISO 4762 (cylinder head) | Screw head (Ø5.5 × 3 mm) sits flush |
| USB-C slot | 30 × 12 mm | – | Cable access |
| LED | Ø5.2 mm | – | Status LED visible from outside |
| Microphone | 7 × Ø1.5 mm | – | Sound reaches the microphone |
