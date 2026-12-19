# Port Alder

Control arrivals and departures at a fictional coastal airport on the 480 × 272 **JC4827W543**. In Loop 4, pilots request clearances and read your instructions back over the radio. You sequence arrivals and departures on runway 07 while **AFR831** crosses the sector.

![WJA217 accelerating on runway 07 while ACA452 holds to the west](docs/radar.png)

*Desktop rendering from the firmware's RGB565 drawing code. The amber lights and countdown identify an occupied runway.*

## Listen to the pilots

Three synthetic voices cover arrivals, departures and overflights. Each pilot uses the same voice for their callsign, clearance and numbers. A short radio click opens and closes each transmission. The speaker area at the top left shows the transmitting callsign and a caption. The rest of the radar stays live.

1. Listen for ACA452's landing request, WJA217's departure request and AFR831's first contact. These calls are spaced out over the first 16 seconds.
2. While one pilot is talking, drag a different aircraft to a new heading. Release, then select another flight. The first pilot finishes and the readback identifies the flight you commanded. The current selection can change independently.
3. Tap the **speaker** at the top left to open the radio controls. Choose one of five volume levels with **−** and **+**. **Mute** silences the voices and tones while retaining the level and captions. **Replay** queues the current or last call. **×** returns to the flight controls.
4. Leave an arrival without a landing clearance for 75 seconds to trigger its low-fuel request. The amber symbol, callsign and **Low fuel** message stay visible even when muted. An existing hold finishes normally, but the pilot will decline a new hold. The warning clears at touchdown.

Volume starts at 60% after a reboot. In the six-call queue, newer changes to the same setting for the same aircraft replace pending readbacks. A low-fuel message goes to the front of the queue. The pilot speaking always finishes first.

![Radio controls and live callsign](docs/radio.png)

### Optional microSD voices

The standard voices are embedded in flash. To use the higher-resolution version, unzip [PortAlder-HD.zip](extras/PortAlder-HD.zip) to the root of a microSD card so the first file is at `/PortAlder/ACA452.wav`. Insert the card with power off and restart. The loader reads the files into PSRAM at startup. Missing or invalid files use the built-in clips.

For custom recordings, preserve the filenames and the meaning of each fragment. Use mono PCM WAV, 8 or 16 bits, at 8, 12, 16 or 24 kHz. Each file may be up to 5 seconds and 256 KiB. The loader accepts up to 3 MiB total. The optional pack uses 24 kHz 16-bit samples. The embedded pack uses 8 kHz 8-bit samples.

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

Hold the **speaker area** at the upper left for 1.5 seconds. Opening diagnostics pauses traffic. Tap **Close pair** to start a fresh exercise with the airborne flights 20 pixels apart. Tap between them with one hand. Choose either callsign from the bottom bar before issuing a command. Reopen diagnostics and press **Restart** to restore the initial traffic.

For the touchscreen check, tap the five cyan targets in order, starting at the upper left and finishing in the centre. **Test speaker** plays a longer two-note chime. Choose **Back to radar** to resume the current exercise.

## Check the speaker

The 160 ms selection cue and 600 ms speaker check use 48 kHz, 16-bit stereo I2S, with the same signal in both channels. They use BCLK 42, WS 2 and data 41. Unmute before testing. The serial log's `[radio]` entries identify the speaking pilot, caption, volume, mute state, queued calls and cumulative count of I2S blocks with nonzero samples.

## Build for the display

Open this folder as a trusted local sketch in VS Code. In Arduino Maker Workshop's Arduino Home, select **`atc-jc4827w543`** from [sketch.yaml](sketch.yaml). The profile pins the ESP32-S3 platform to 3.3.12, GFX Library for Arduino to 1.7.0 and TAMC_GT911 to 1.0.2. It uses 4 MB flash and OPI PSRAM. This version targets the capacitive GT911 panel and uses the board's I2S speaker output. No SD card or Wi-Fi is needed.

With AI integration enabled, use the Maker Workshop MCP tools to compile the named profile. Discover the native USB serial port each time the board reconnects. Upload the current build with the same profile and port. An upload replaces the existing firmware. Serial diagnostics at **115200 baud** report frame rate, render and transfer time, heap, PSRAM, selection and commands. Follow `[clear]` for accepted runway commands and `[rwy]` for occupancy and countdowns. Compare the target values in `[command]` with the selected flight's current values in `[atc]`. Touch timing starts at detection and ends after transmitting the updated frame.

## Preview and test on a computer

From the repository root, use Python 3 with a C++17 compiler (`g++` or `clang++`). On Windows the script can also use `g++` in the Ubuntu-24.04 WSL distribution. The interactive preview uses Tkinter. PNG export uses Pillow.

```sh
python tools/preview.py --test
python tools/preview.py
python tools/preview.py --close-pair
python tools/preview.py --radio-demo out/pilots.wav
python tools/preview.py --ms 7000 --flight ACA452 --snapshot out/arrival.png
```

Use the mouse to tap, drag and hold. The preview shares the simulation, input logic and drawing code with the board. The interactive desktop window shows captions silently. Use `--radio-demo` to export a 48 kHz stereo sample using the board's mixer. Physical touch and the developer-mode long press run on hardware. Choose `--flight check` for a static preview of the test pattern.

The tests compare timed flight commands and a hold, takeoff and landing sequence at 15, 30 and 60 FPS. They also check runway availability at the exact 16-second limit and one tick later, queue advancement, closed holding paths, route prediction, touchscreen controls, label placement, partial redraw, WAV parsing, readback order, gain, mute, low fuel, the command queue and both audio cues.

## Regenerate the voice bank

The generated WAV data in `src/audio/Clips.cpp` is ready for a normal Arduino build. Regeneration is optional. The English lines and voice assignments are in [tools/make_voices.py](tools/make_voices.py). The voices are generated locally using [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). The models stay on the development computer.

In a Python environment with `kokoro-onnx==0.6.1` and NumPy, put `kokoro-v1.0.int8.onnx` and `voices-v1.0.bin` from the [v1.0 model files](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0) in `out/speech/`. Run `python tools/make_voices.py` to regenerate the flash bank and the microSD archive. Keep the clip order intact because the radio groups callsigns and digit sets by pilot.

The included glyph tables were generated from DejaVu Sans ([licence](assets/DejaVu-LICENSE.txt)). See [the font generator](tools/make_fonts.py) for regeneration instructions.
