# Akustischer Lichtschalter / Acoustic Light Switch

> Akustischer Lichtschalter mit ESP32-S3: erkennt ein doppeltes Klatschen über ein INMP441 I²S-MEMS-Mikrofon und schaltet Philips-Hue-Lampen über die Hue Bridge.

## Finished Project

The soldered board is shown below. The 3D-printed case (enclosure) is designed and its files are in [`cad/`](cad/); a photo will be added once it is printed.

<div align="center">
<table>
<tr>
<th align="center">Board</th>
<th align="center">Case</th>
</tr>
<tr>
<td align="center"><img src="docs/images/board.jpg" width="380" alt="Soldered board"></td>
<td align="center"><!-- <img src="docs/images/case.png" width="300"> --><i>Photo coming soon</i></td>
</tr>
</table>
</div>

## Demonstration

Demo video: *YouTube link coming soon*
<!-- Replace the line above with: [Watch the demo on YouTube](https://youtu.be/VIDEO_ID) -->

## Overview

A double clap toggles the Philips Hue lights in my room on and off.

The idea came from a simple problem: my HomePod stopped working, so I could no longer switch my lights by voice, and I was too lazy to grab my phone every time just to turn them off.

An ESP32-S3 listens continuously through an INMP441 I²S MEMS microphone, detects claps in software, and sends a local HTTP request to the Hue Bridge over WiFi. No cloud and no app are involved. A status LED shows what the system is doing. The circuit is soldered on a 9 × 7 cm perfboard and runs 24/7 from a USB phone charger.

The board sits in a 3D-printed case (enclosure) made of a body and a screw-on lid. The print files are in [`cad/`](cad/), and the design is described in the [design notes](docs/design-notes.md).

## Features

- Double-clap detection with an adaptive noise floor, so normal talking and background noise don't trigger it
- Toggles a whole Hue room (all bulbs at once)
- Reads the room's current state before switching, so it stays in sync with the Hue app
- One-time setup: the ESP32 requests its own Hue API key when you press the bridge button
- Status LED for WiFi, clap detection, success and errors
- Automatic WiFi reconnect
- Separate component test sketch for checking the hardware

## Repository structure

```
.
├── bom/                    bill of materials (bom.csv)
├── cad/                    STL files for the 3D-printed case
│   ├── case_body 1.stl     case body
│   └── case_lid.stl        case lid
├── docs/                   design notes (design-notes.md)
│   └── images/             photos of the board and the case
├── electronics/            wiring diagram (wiring_diagramm.png)
├── firmware/
│   ├── hue_clap_switch.ino     main program
│   └── component_test.ino      hardware test
├── LICENSE
└── README.md
```

## Hardware

| Part | Qty | Notes |
|---|---|---|
| ESP32-S3-DevKitC-1 N16R8 | 1 | 16 MB flash, 8 MB PSRAM, WiFi |
| INMP441 I²S MEMS microphone | 1 | 3.3 V only |
| LED 5 mm | 1 | Status LED |
| Resistor 1 kΩ | 1 | LED current limit |
| Electrolytic capacitor 100 µF | 1 | Decoupling for the microphone supply |
| Perfboard 9 × 7 cm | 1 | |
| Hook-up wire 22 AWG, silicone, tinned copper | ~0.5 m | |
| USB-C data cable | 1 | Must transfer data to upload code |
| Philips Hue Bridge + Hue bulbs | 1 + 2 | Already installed in the room |

- Total of all parts purchased: **about €61.45** (full packs: 3 ESP32s, 3 microphones, 10 perfboards, wire, LEDs, capacitors, plus wire strippers; LED and capacitor pack prices estimated).
- Estimated cost for this build only: **about €11.08** (1 of 3 ESP32s at €7.66, 1 of 3 microphones at €2.33, 1 of 10 perfboards at €0.80, about 0.5 m of wire, and a few cents for the LED, resistor and capacitor; tools and parts I already owned not counted).
- The full BOM with links and notes is in [`bom/bom.csv`](bom/bom.csv).
- The wiring diagram is in [`electronics/`](electronics/).

## Wiring

<p align="center">
  <img src="electronics/wiring_diagramm.png" width="600">
</p>

| ESP32-S3 pin | Connected to |
|---|---|
| 3V3 | INMP441 VDD, capacitor + |
| GND | Ground rail → INMP441 GND, INMP441 L/R, capacitor −, LED − |
| GPIO 6 | INMP441 SCK |
| GPIO 5 | INMP441 WS |
| GPIO 4 | INMP441 SD |
| GPIO 12 | 1 kΩ resistor → LED + (long leg) |

Notes:
- L/R to GND sets the microphone to the left I²S channel.
- The 100 µF capacitor sits close to the microphone between 3V3 and GND to smooth its supply. It is polarized: the stripe side goes to GND.
- Perfboard holes are not connected, so a ground rail of solder bridges runs along the board edge and all GND connections go to it.
- Only the header side of the ESP32-S3 with the 3V3 pin is used.
- Pins avoided on purpose: GPIO 3 and 46 (boot strapping), GPIO 19 and 20 (USB), GPIO 35–37 (used by the octal PSRAM on the N16R8), GPIO 43 and 44 (serial).

## How the clap detection works

1. The microphone is read in blocks of 256 samples at 16 kHz (16 ms per block).
2. The 24-bit samples are scaled down and the DC offset is removed.
3. The peak level of each block is compared to an adaptive noise floor, which slowly follows the background noise.
4. A block counts as a clap if its peak is at least 8× the noise floor and above a fixed minimum.
5. A 120 ms lockout after each clap ignores echoes.
6. Two claps 150–700 ms apart count as a double clap and toggle the lights.

The thresholds are constants at the top of the code and can be tuned with the Serial Plotter (`DEBUG_PLOT = true`).

## Getting started

### Requirements
- Arduino IDE with **esp32 by Espressif, version 3.x** (for `ESP_I2S.h`)
- Library **ArduinoJson** (v7) from the Library Manager

### Board settings
| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| USB CDC On Boot | **Enabled** when using the port labeled "USB", **Disabled** for the port labeled "UART"/"COM" |
| Serial Monitor | 115200 baud |

### 1. Test the hardware
Upload `firmware/component_test.ino` and open the Serial Monitor. It checks the board, blinks the LED, checks that the microphone sends data on the correct channel, measures background noise and asks you to clap. At the end it shows a live level meter.

### 2. Configure the main program
In `firmware/hue_clap_switch.ino`, fill in:
- `WIFI_SSID` and `WIFI_PASS` (2.4 GHz network; the ESP32 can't use 5 GHz)
- `HUE_IP`: the bridge's IP address (Hue app → Settings → Bridges → (i), or [discovery.meethue.com](https://discovery.meethue.com))
- `ROOM_NAME`: the name of the room in the Hue app
- Leave `HUE_KEY` empty for now

### 3. Get the Hue API key (first run)
Upload the program and open the Serial Monitor. When asked, press the button on the Hue Bridge. The ESP32 prints its API key. Copy it into `HUE_KEY` and upload again.

### 4. Use it
The program lists all rooms on the bridge, selects the configured one, and blinks once when it is ready. Double clap to toggle the lights.

### 5. Case (enclosure)
Print the two parts from [`cad/`](cad/):

| File | Part | Size (L × W × H) |
|---|---|---|
| [`case_body 1.stl`](cad/case_body%201.stl) | Body | 106 × 86 × 30.2 mm |
| [`case_lid.stl`](cad/case_lid.stl) | Lid | 106 × 86 × 6 mm |

The perfboard is screwed onto four standoffs inside the body, and the lid is fastened with four screws in the corners. The opening in the side wall is for the USB cable. See the [design notes](docs/design-notes.md) for details.

**Security:** never commit your real WiFi password or Hue API key. Keep placeholders in the public code, or move them to a `secrets.h` that is listed in `.gitignore`.

## Status LED

| LED | Meaning |
|---|---|
| Slow blinking | Connecting to WiFi |
| One long blink | Ready |
| Short flash | Clap detected |
| Double flash | Lights switched |
| Triple flash | Hue request failed |
| Fast blinking (continuous) | Error, see Serial Monitor |

## Next steps

- Print the case from the files in [`cad/`](cad/) and mount the board inside.
- Photos of the finished board and the case in [`docs/images/`](docs/images/) (the wiring diagram is already in [`electronics/`](electronics/)).
- Demo video on YouTube.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

