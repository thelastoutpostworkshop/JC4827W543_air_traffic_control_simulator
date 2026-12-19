# Port Alder

A touchscreen air traffic control game for the 480 × 272 **JC4827W543**. In Loop 2, steer two aircraft over a fictional coastal airport. Set their altitude and speed, then watch them respond as you manage the other flight. **WJA217** is holding short of runway 07. Takeoffs and landings are planned for [Loop 3](PLAN.md#loop-3--takeoffs-landings-and-holding-patterns).

![Port Alder with a selected arrival and its projected route](docs/radar.png)

*Desktop rendering from the firmware's RGB565 drawing code.*

## Try the demo

1. Tap **ACA452** or **AFR831** on the map, its label or the bottom strip. The cyan brackets show the selection. The dashed line predicts the next 16 seconds of flight.
2. Drag from the aircraft or its label in the direction you want it to fly. The preview turns green. Release to issue the heading or drag back to the starting point to cancel. North is 000° and east is 090°.
3. For a precise command, tap **HDG**, **ALT** or **SPD** below the map. Tap or hold **−** or **+**, then press **Apply**. The **×** cancels an edit. The map label shows current altitude and speed while the buttons show assigned values.
4. Try climbing ACA452 from 2,000 to 3,000 ft and reducing its speed to 140 kt. Select AFR831 and watch ACA452 finish both changes. Outside an editor, tap empty map space or **×** to restore the three flight strips.

| Control | Step | Range |
| --- | --- | --- |
| HDG | 5° | 000°–355°, wraps through north |
| ALT | 500 ft | 500–9,500 ft |
| SPD | 10 kt | 120–300 kt |

Practice runs continuously. Near the edge, **Auto return** briefly locks heading and turns the aircraft back toward the airport. Altitude and speed controls stay available. Motion uses accelerated game rates and a 25 ms simulation step independent of rendering and sound.

## Check close aircraft and touch

Hold **Port Alder** at the upper left for 1.5 seconds. Opening diagnostics pauses traffic. Tap **Close pair** to start a fresh exercise with the airborne flights 20 pixels apart. Tap between them with one hand. Choose either callsign from the bottom bar before issuing a command. Reopen diagnostics and press **Restart** to restore the initial traffic.

For the touchscreen check, tap the five cyan targets in order, starting at the upper left and finishing in the centre. **Test speaker** plays a longer two-note chime. Choose **Back to radar** to resume the current exercise.

## Check the speaker

The 160 ms selection cue and 600 ms speaker check use 48 kHz, 16-bit stereo I2S, with the same signal in both channels. They use BCLK 42, WS 2 and data 41. Wait a second between test taps. For a single isolated cue the serial log should report 16 nonzero TX blocks for a selection or 60 for the speaker check. This counts the 10 ms buffers the peripheral sent. Listen at the connected speaker to verify the actual sound.

## Build for the display

Open this folder as a trusted local sketch in VS Code. In Arduino Maker Workshop's Arduino Home, select **`atc-jc4827w543`** from [sketch.yaml](sketch.yaml). The profile pins the ESP32-S3 platform to 3.3.12, GFX Library for Arduino to 1.7.0 and TAMC_GT911 to 1.0.2. It uses 4 MB flash and OPI PSRAM. This version targets the capacitive GT911 panel and uses the board's I2S speaker output. No SD card or Wi-Fi is needed.

With AI integration enabled, use the Maker Workshop MCP tools to compile the named profile. Discover the native USB serial port each time the board reconnects. Upload the current build with the same profile and port. An upload replaces the existing firmware. Serial diagnostics at **115200 baud** report frame rate, render and transfer time, heap, PSRAM, selection and commands. Compare the target values in `[command]` with the selected flight's current values in `[atc]`. Touch timing starts at detection and ends after transmitting the updated frame.

## Preview and test on a computer

From the repository root, use Python 3 with a C++17 compiler (`g++` or `clang++`). On Windows the script can also use `g++` in the Ubuntu-24.04 WSL distribution. The interactive preview uses Tkinter. PNG export uses Pillow.

```sh
python tools/preview.py --test
python tools/preview.py
python tools/preview.py --close-pair
python tools/preview.py --ms 7000 --flight ACA452 --snapshot out/arrival.png
```

Use the mouse to tap, drag and hold. The preview shares the simulation, input logic and drawing code with the board. Speaker playback, physical touch and the developer-mode long press run on hardware. Choose `--flight check` for a static preview of the test pattern.

The tests replay the same nine timed commands at 15, 30 and 60 FPS and compare flight states throughout a three-minute exercise. They also check route prediction, turn direction, control limits, close aircraft, label placement, partial redraw and both audio cues.

The included glyph tables were generated from DejaVu Sans ([licence](assets/DejaVu-LICENSE.txt)). See [the font generator](tools/make_fonts.py) for regeneration instructions.
