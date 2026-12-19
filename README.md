# Port Alder

Control arrivals and departures at a fictional coastal airport on the 480 × 272 **JC4827W543**. In Loop 3, two queues share runway 07. You choose who goes first. **AFR831** crosses the sector while you work the runway.

![WJA217 accelerating on runway 07 while ACA452 holds to the west](docs/radar.png)

*Desktop rendering from the firmware's RGB565 drawing code. The amber lights and countdown identify an occupied runway.*

## Try the demo

1. Tap **ACA452** or its strip at the bottom. Press **Hold**. The aircraft flies a 25-second circuit and returns to its original position and heading.
2. Tap **WJA217** near the runway entrance or tap its label. Choose **Take off**. The departure lines up, accelerates, lifts off and climbs. The runway stays **BUSY** for 16 seconds.
3. Reselect **ACA452**. When its hold ends and the runway is free, press **Land**. The aircraft joins final approach, descends to runway 07 and takes 16 seconds from touchdown to clear the runway. The countdown changes from time to touchdown to time to vacate.
4. Each completed flight stays on the map. Select it and press **Next** to bring in the next callsign from its queue. The arrival and departure queues each cycle through four flights independently.

Tap an aircraft, its label or a bottom strip to select it. Tap empty map space or **×** to see all three strips. Cyan brackets identify your selection. The dashed line predicts its next 16 seconds of flight. For a waiting departure the line shows the planned runway path.

### Try reversing the order

Give the departure **Wait** to defer it for 10 seconds. It will need an explicit **Take off** command when the timer ends. Clear the arrival to **Land** first. A departure can still start while the arrival is on final if at least 16 seconds remain before touchdown. With less time, **Short final** explains the lockout. **Runway busy** means another aircraft occupies runway 07.

The approach takes 12–32 seconds depending on the aircraft's position and heading. These are accelerated game timings. A hold returns the arrival to your control and leaves the landing decision to you.

### Steer an aircraft

- For an inbound or departed aircraft, choose **Vectors** for heading, altitude and speed. For the overflight, these controls appear immediately. **×** cancels an edit or returns from **Vectors** to runway commands.
- Drag from the aircraft or its label to preview a heading in green. Release to turn or drag back to cancel. North is 000° and east is 090°.
- Tap **HDG**, **ALT** or **SPD**. Tap or hold **−** or **+**, then press **Apply**. The map label shows actual altitude and speed. The buttons show assigned values.

| Control | Step | Range |
| --- | --- | --- |
| HDG | 5° | 000°–355°, wraps through north |
| ALT | 500 ft | 500–9,500 ft |
| SPD | 10 kt | 120–300 kt |

During a hold, approach clearance, runway roll or wait, the status and timer replace manual controls. Near a sector boundary, **Auto return** briefly locks heading to keep practice traffic on the map. Motion uses a 25 ms simulation step independent of rendering and sound.

## Check close aircraft and touch

Hold **Port Alder** at the upper left for 1.5 seconds. Opening diagnostics pauses traffic. Tap **Close pair** to start a fresh exercise with the airborne flights 20 pixels apart. Tap between them with one hand. Choose either callsign from the bottom bar before issuing a command. Reopen diagnostics and press **Restart** to restore the initial traffic.

For the touchscreen check, tap the five cyan targets in order, starting at the upper left and finishing in the centre. **Test speaker** plays a longer two-note chime. Choose **Back to radar** to resume the current exercise.

## Check the speaker

The 160 ms selection cue and 600 ms speaker check use 48 kHz, 16-bit stereo I2S, with the same signal in both channels. They use BCLK 42, WS 2 and data 41. Wait a second between test taps. For a single isolated cue the serial log should report 16 nonzero TX blocks for a selection or 60 for the speaker check. This counts the 10 ms buffers the peripheral sent. Listen at the connected speaker to verify the actual sound.

## Build for the display

Open this folder as a trusted local sketch in VS Code. In Arduino Maker Workshop's Arduino Home, select **`atc-jc4827w543`** from [sketch.yaml](sketch.yaml). The profile pins the ESP32-S3 platform to 3.3.12, GFX Library for Arduino to 1.7.0 and TAMC_GT911 to 1.0.2. It uses 4 MB flash and OPI PSRAM. This version targets the capacitive GT911 panel and uses the board's I2S speaker output. No SD card or Wi-Fi is needed.

With AI integration enabled, use the Maker Workshop MCP tools to compile the named profile. Discover the native USB serial port each time the board reconnects. Upload the current build with the same profile and port. An upload replaces the existing firmware. Serial diagnostics at **115200 baud** report frame rate, render and transfer time, heap, PSRAM, selection and commands. Follow `[clear]` for accepted runway commands and `[rwy]` for occupancy and countdowns. Compare the target values in `[command]` with the selected flight's current values in `[atc]`. Touch timing starts at detection and ends after transmitting the updated frame.

## Preview and test on a computer

From the repository root, use Python 3 with a C++17 compiler (`g++` or `clang++`). On Windows the script can also use `g++` in the Ubuntu-24.04 WSL distribution. The interactive preview uses Tkinter. PNG export uses Pillow.

```sh
python tools/preview.py --test
python tools/preview.py
python tools/preview.py --close-pair
python tools/preview.py --ms 7000 --flight ACA452 --snapshot out/arrival.png
```

Use the mouse to tap, drag and hold. The preview shares the simulation, input logic and drawing code with the board. Speaker playback, physical touch and the developer-mode long press run on hardware. Choose `--flight check` for a static preview of the test pattern.

The tests compare timed flight commands and a hold, takeoff and landing sequence at 15, 30 and 60 FPS. They also check runway availability at the exact 16-second limit and one tick later, queue advancement, closed holding paths, route prediction, touchscreen controls, label placement, partial redraw and both audio cues.

The included glyph tables were generated from DejaVu Sans ([licence](assets/DejaVu-LICENSE.txt)). See [the font generator](tools/make_fonts.py) for regeneration instructions.
