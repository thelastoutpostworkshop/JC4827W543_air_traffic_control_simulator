# Port Alder

A touchscreen air traffic control game for the 480 × 272 **JC4827W543**. In Loop 1 you can follow three flights over a fictional coastal airport, select aircraft and listen for the acknowledgement tone. The traffic follows a repeating 30-second script. You will be able to issue clearances in later [development loops](PLAN.md).

![Port Alder with a selected arrival and its projected route](docs/radar.png)

*Desktop rendering from the firmware's RGB565 drawing code.*

## Try the demo

- Tap **ACA452** on the map, its label or the bottom strip. Cyan brackets identify the flight. The dashed route points toward runway 07. The lower bar shows heading, altitude in feet and speed in knots.
- Tap **WJA217** at the runway entrance, then **AFR831** crossing the map. Each selection plays the same short, rising two-note chime that sounds when the radar starts. The ESP32 generates the sound locally.
- Tap an empty part of the map or the **×** to clear the selection and restore the three flight strips.
- Hold **Port Alder** at the upper left for 1.5 seconds to open diagnostics. Press **Test speaker** to play a longer two-note chime. You can repeat it without advancing the touch test. Tap the cyan targets in sequence, starting in the upper left and finishing at the centre. Choose **Back to radar** to exit at any time.

## Check the speaker

The 160 ms selection cue and 600 ms speaker check use 48 kHz, 16-bit stereo I2S, with the same signal in both channels. They use BCLK 42, WS 2 and data 41. Wait a second between test taps. For a single isolated cue the serial log should report 16 nonzero TX blocks for a selection or 60 for the speaker check. This counts the 10 ms buffers the peripheral sent. Listen at the connected speaker to verify the actual sound.

## Build for the display

Open this folder as a trusted local sketch in VS Code. In Arduino Maker Workshop's Arduino Home, select **`atc-jc4827w543`** from [sketch.yaml](sketch.yaml). The profile pins the ESP32-S3 platform to 3.3.12, GFX Library for Arduino to 1.7.0 and TAMC_GT911 to 1.0.2. It uses 4 MB flash and OPI PSRAM. This version targets the capacitive GT911 panel and uses the board's I2S speaker output. No SD card or Wi-Fi is needed.

With AI integration enabled, use the Maker Workshop MCP tools to compile the named profile. Discover the native USB serial port each time the board reconnects. Upload the current build with the same profile and port. An upload replaces the existing firmware. Serial diagnostics at **115200 baud** report frame rate, render and transfer time, heap, PSRAM, touch coordinates and selected flight. Touch timing starts at detection and ends after transmitting the new frame.

## Preview and test on a computer

From the repository root, use Python 3 with a C++17 compiler (`g++` or `clang++`). On Windows the script can also use `g++` in the Ubuntu-24.04 WSL distribution. The interactive preview uses Tkinter. PNG export uses Pillow.

```sh
python tools/preview.py --test
python tools/preview.py
python tools/preview.py --ms 14500 --flight ACA452 --snapshot out/arrival.png
```

Click a flight or an empty area to test selection. The preview shares the flight paths, hit testing, map and text rendering with the board. Speaker playback, physical touch and the developer-mode long press run on hardware. Choose `--flight check` for a static preview of the test pattern.

The included glyph tables were generated from DejaVu Sans ([licence](assets/DejaVu-LICENSE.txt)). See [the font generator](tools/make_fonts.py) for regeneration instructions.
