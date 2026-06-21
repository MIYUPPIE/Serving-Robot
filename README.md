# Serving Robot

An autonomous restaurant serving robot. A diner opens the robot's Wi-Fi
hotspot, fills out an order form in the browser, and the robot drives the meal
to the right table, avoiding obstacles on the way, then announces itself with a
voice prompt in the customer's chosen language. When the plate is lifted off the
tray, the robot returns to base.

This repo holds everything for the build: ESP32/Arduino firmware, Proteus
simulation files, SolidWorks CAD and laser-cut profiles, wiring references, and
the voice clips.

<p align="center">
  <img src="IMG_20230721_142046.jpg" alt="Assembled serving robot" width="430">
  <br>
  <em>The assembled robot: two-tier chassis, tray on top, with a servo-mounted
  ultrasonic sensor and the ESP32 (antenna visible) on the front deck.</em>
</p>

## How it works

```
  Customer phone/laptop                ESP32 (Wi-Fi AP "robot")           Arduino Mega
 ┌────────────────────┐   HTTP/Wi-Fi  ┌───────────────────────┐  Serial1 ┌──────────────────────┐
 │ Order form          │ ───────────▶ │ Web server            │ ───────▶ │ Order parser          │
 │  language / table   │              │  /        order form  │ 115200   │ Motor control (L298)  │
 │  food type          │              │  /chef    chef view   │          │ Ultrasonic avoidance  │
 └────────────────────┘              │  /submit  store order │          │ HX711 weight sensor   │
                                       └───────────────────────┘          │ RedMP3 voice prompts  │
                                                                          └──────────────────────┘
```

1. The ESP32 boots as a Wi-Fi access point (SSID `robot`, password `12345678`)
   and serves a web form: language, table number, and food type.
2. On submit, the order goes to a `/chef` view for the kitchen and is forwarded
   over `Serial1` to the Arduino Mega.
3. The Mega runs a per-table route (a list of move/turn steps), checking the
   ultrasonic sensor and stopping or re-routing around obstacles.
4. At the table, an HX711 load cell under the tray detects the plate. The
   RedMP3 module plays the voice clip for the customer's language.
5. When the plate is removed, the robot drives back to base.

Some firmware variants put all of this on the ESP32 itself (motors, sensors,
voice); others split the web UI on the ESP32 from the motion control on the
Mega. See [Firmware](#firmware-firmware) below for which is which.

<table>
<tr>
<td width="50%" valign="top" align="center">

<img src="proteus-and-mega/request/NAVIGATION.png" alt="Navigation flowchart" width="320">

<sub><b>On-robot motion loop:</b> scan, check for an obstacle, route around it,
drive to the table, play the selected language, return to base.</sub>

</td>
<td width="50%" valign="top" align="center">

<img src="proteus-and-mega/request/request.png" alt="Web order flowchart" width="300">

<sub><b>Order web flow:</b> read the AP IP, serve the HTML form, handle submit,
store the order, redirect to the chef page, display it.</sub>

</td>
</tr>
</table>

## Repository layout

```
.
├── firmware/              Arduino sketches (.ino)
├── proteus-and-mega/      Proteus simulation libraries + Mega/ESP32 sketches
├── serving-robot/         CAD render, datasheets, wiring images, voice clips, reference sketches
├── cad/                   SolidWorks parts/assembly + laser-cut profiles
└── IMG_*.jpg              Build and demo photos
```

### Firmware (`firmware/`)

Each sketch lives in its own folder (Arduino IDE requirement: folder name must
match the `.ino`).

| Sketch | Board | What it does |
| --- | --- | --- |
| `serving_robot_code/` | ESP32 | **Main build.** Wi-Fi AP + order form + chef view, L298 motor control, per-table routes, NewPing ultrasonic obstacle handling, HX711 weight check, RedMP3 multilingual voice prompts. |
| `serving_robot_with_form/` | ESP32 | UI-focused variant. Serves the form and chef view, forwards the food order to the Mega over `Serial1`. |
| `linef/` | Arduino + L298 | Two-IR-sensor line follower. |
| `obstacle_robot/` | Arduino + L298 | Ultrasonic + servo obstacle avoider (scans left/right, takes the clearer path). |
| `obsline/` | Arduino + L298 | Combined line following and obstacle avoidance. |
| `teach_robot_1/` | Arduino + L298 | Servo-scan obstacle avoider used for teaching/demo. |

### Proteus and Mega (`proteus-and-mega/`)

Simulation assets and the Mega-side receiver sketches.

- **Proteus libraries** — drop-in component models for simulating the circuit:
  `ArduinoMega2560LibraryforProteusV2.0/`,
  `ESP32-DEVKITC-V4-LIBRARY-PROTEUS-8.9-main/`,
  `L298 Motor Driver Library for Proteus/`, `UltraSonicTEP/`.
- `mega/`, `mega_1/` … `mega_5/` — Mega receiver sketches. They read the
  comma-separated order string from the ESP32 over `Serial1` and act on it.
- `request/` — alternative ESP32 order form using the `WebServer` library with
  a `POST` handler and `/chef` page. Includes `NAVIGATION.png` and
  `request.png` reference images.

### Serving robot assets (`serving-robot/`)

- `3d/` — SolidWorks model (`robot.SLDPRT`), renders, and build photos.
- `readWeight/` — DFRobot HX711 load-cell reading example.
- `L1_Play_Music/` — OPEN-SMART RedMP3 "play a song" example.
- `Catalex_MP3_board.pdf`, `pinout.webp`, `CIRCUIT.PNG`, images — wiring and
  pinout references.
- `rob eng.m4a` (English), `rot yor.m4a` (Yoruba) — voice prompt source clips.

### CAD (`cad/`)

- `1.SLDPRT`, `new.SLDASM` — SolidWorks parts and chassis assembly.
- `*.DXF` — flat chassis profiles for laser cutting (top, support, etc.).
- `*.plt`, `*.rld`, `Default.rld` — RDWorks/laser-controller cut files.

The full SolidWorks model is `serving-robot/3d/robot.SLDPRT`; renders below.
(`cad/S1.png` and `cad/s2.png` are unrelated ML diagrams left in the folder, not
part of this design.)

<table>
<tr>
<td width="33%"><img src="serving-robot/3d/1.JPG" alt="Chassis render, isometric" width="100%"></td>
<td width="33%"><img src="serving-robot/3d/2.JPG" alt="Chassis render, side" width="100%"></td>
<td width="33%"><img src="serving-robot/3d/5.JPG" alt="Chassis line drawing" width="100%"></td>
</tr>
</table>

<sub>SolidWorks renders of the two-tier chassis: tray on four posts above the
lower deck, with cut-outs for the drive motors.</sub>

## Hardware

| Part | Role |
| --- | --- |
| ESP32 DevKitC | Wi-Fi access point + web server (and full controller in the main build) |
| Arduino Mega 2560 | Motion control and sensor handling (split-controller builds) |
| L298N dual H-bridge | Drives the two DC gear motors |
| 2× DC gear motors + wheels | Differential drive |
| HC-SR04 ultrasonic sensor | Obstacle detection (front; servo-mounted on the scanning variants) |
| HX711 + load cell | Tray weight / plate detection |
| OPEN-SMART RedMP3 (Catalex) + speaker | Multilingual voice prompts from a TF card |
| IR line sensors (×2) | Line following on the `linef`/`obsline` variants |
| Servo (SG90-class) | Pans the ultrasonic sensor on scanning variants |

<p align="center">
  <img src="serving-robot/CIRCUIT.PNG" alt="Wiring schematic" width="680">
  <br>
  <em>Wiring schematic: Arduino Mega 2560 with the L298N motor driver, HC-SR04
  ultrasonic sensor, and HX711 load cell.</em>
</p>

### Default pin map (main ESP32 build)

From [serving_robot_code.ino](firmware/serving_robot_code/serving_robot_code.ino):

| Function | Pin |
| --- | --- |
| Left motor | 0, 2 |
| Right motor | 4, 5 |
| Ultrasonic trig / echo | 7 / 8 |
| HX711 data / clock | 12 / 13 |
| RedMP3 RX / TX | 16 / 17 |

Mega/Arduino variants use a different map (motors on 8–11, ultrasonic on 5/6,
servo on 4). Check the constants at the top of each sketch before wiring.

<p align="center">
  <img src="serving-robot/pinout.webp" alt="ESP32 pinout reference" width="680">
  <br>
  <em>ESP32-WROOM-32 DevKit pinout reference (image credit: eTechnophiles).</em>
</p>

## Build and flash

You need the [Arduino IDE](https://www.arduino.cc/en/software) (or
`arduino-cli`) with the **ESP32 board package** installed for the ESP32 sketches.

**Libraries** (install via Library Manager):

- `NewPing` — ultrasonic
- `HX711` (and `DFRobot_HX711` for the `readWeight` example) — load cell
- `RedMP3` — OPEN-SMART/Catalex MP3 module
- `Servo` — scanning-sensor variants
- ESP32 core provides `WiFi` / `WebServer`

**Flash:**

1. Open the sketch folder you want in the Arduino IDE.
2. Select the board (ESP32 Dev Module, or Arduino Mega 2560) and the serial port.
3. Upload.

**Voice clips:** copy the audio files onto the RedMP3 module's TF card, indexed
`001`, `002`, … in order. The firmware plays them by index per language/table
(see `playVoiceFile()` in the main sketch). The source clips are in
`serving-robot/` (`.m4a`); convert to the format your module expects.

## Operating it

1. Power the robot. The ESP32 starts the `robot` Wi-Fi hotspot.
2. On a phone/laptop, join `robot` (password `12345678`).
3. Browse to the AP IP (printed on the serial monitor at boot, typically
   `192.168.4.1`).
4. Pick a language and table, type the food, submit.
5. Kitchen staff watch the order at `/chef`.
6. The robot drives to the table, avoids obstacles, and announces itself.
   Remove the plate to send it home.

## The build

<table>
<tr>
<td width="50%"><img src="IMG_20230721_142112.jpg" alt="Assembled robot, angled view" width="100%"><br><sub>Finished robot: tray deck over the electronics deck, sensor up front.</sub></td>
<td width="50%"><img src="IMG_20230721_111837.jpg" alt="Electronics deck" width="100%"><br><sub>Lower deck wired up: Arduino Mega 2560, L298N driver, speaker, battery packs.</sub></td>
</tr>
<tr>
<td width="50%"><img src="IMG_20230721_121652.jpg" alt="Ultrasonic sensor on servo mount" width="100%"><br><sub>HC-SR04 ultrasonic sensor on its servo pan mount.</sub></td>
<td width="50%"><img src="serving-robot/3d/3.JPG" alt="Sensor mount render" width="100%"><br><sub>SolidWorks render of a chassis sub-assembly.</sub></td>
</tr>
</table>

## Status and known gaps

This is a working prototype. Some pieces are stubbed or need calibration before
a clean run:

- `isWeightDetected()` in the main sketch returns a hardcoded `0.0` — wire it to
  the real HX711 read (see `readWeight/`) and calibrate `weightThreshold`.
- `turn()`, `activateBuzzerAlarm()`/`deactivateBuzzerAlarm()` are placeholders.
- Movement uses time-based `delay()` for distance/angle; calibrate the
  multipliers in `moveForward`/`moveBackward`/`turn` to your motors and wheels.
- Per-table routes in `tableInstructions[]` are hand-tuned to one floor layout;
  remeasure for your room.
- The Wi-Fi SSID/password are hardcoded for an open demo AP. Change them in the
  sketch before any non-demo use.

## License

No license file is present. Treat as all-rights-reserved unless the author adds
one. The bundled Proteus libraries and the DFRobot/OPEN-SMART example sketches
keep their original licenses (MIT for the DFRobot HX711 example).
