# Installing Tower Control

**Match the firmware to your touchscreen.** The existing prebuilt package is for **JC4827W543C** (IPS Capacitive touch). For **JC4827W543R** (IPS Resistive touch), build from the source tree that contains the resistive profile. Check the board suffix or the touch option on your order.

Tower Control targets the **JC4827W543** with an ESP32-S3, 480 × 272 NV3041A display, 4 MB flash and 8 MB OPI PSRAM. The simulator runs offline. A speaker is optional and captions remain visible on mute.

**Before changing firmware**, back up anything you need from the board. This build uses **Huge APP** with one 3 MiB application slot. Moving from the smaller dual-app layout changes the SPIFFS area and removes the second OTA slot. Both layouts reserve 0x9000–0xDFFF for NVS. The four separate images below skip that area. A full flash erase or a padded full-chip image can wipe career records and sound settings.

Choose **one** of the following installation methods. Building and packaging on a computer never requires connecting a board.

## Build from source with Arduino Maker Workshop

1. Obtain the [Tower Control source](https://github.com/thelastoutpostworkshop/JC4827W543_air_traffic_control_simulator) for your version.
2. Open the folder named `JC4827W543_air_traffic_control_simulator` in VS Code.
3. Select **`atc-jc4827w543`** for the C board or **`atc-jc4827w543-resistive`** for the R board in Arduino Maker Workshop.
4. Check that the profile shows **4 MB**, **Huge APP**, **OPI PSRAM** and **Erase Flash disabled**.
5. Compile the sketch.
6. Connect the board to a USB data cable when you are ready to replace its firmware.
7. Select the serial port that appears for this board.
8. Upload the compiled sketch using the same profile.

Both release profiles keep developer mode off. The optional **atc-jc4827w543-dev** profile adds renderer benchmarks and the **Close pair** test in Practice on the C board. All profiles pin Arduino-ESP32 3.3.12 and GFX Library for Arduino 1.7.0. The C board uses TAMC_GT911 1.0.2 and the R board uses XPT2046_Touchscreen 1.4.0. During compilation the ESP32 toolchain assembles the Xtensa `.S` files and compiles the C++ sources. The linker combines them into the same application. The generated fonts and voices are included.

## Install the prebuilt firmware

The firmware archive includes four files from a single build. Use them together.

| Offset | File | Purpose |
| --- | --- | --- |
| `0x0000` | `bootloader.bin` | ESP32-S3 bootloader |
| `0x8000` | `partitions.bin` | Huge APP partition table |
| `0xE000` | `boot_app0.bin` | Application selection data |
| `0x10000` | `Tower-Control.bin` | Simulator, graphics and voices |

1. Check the archive's SHA-256 against the supplied checksums.
2. Extract the firmware archive.
3. Open a terminal in the folder containing the four binary files. In the distribution ZIP it is under `builds/`, inside the folder for the capacitive board.
4. Install esptool 5 if needed with `python -m pip install "esptool>=5,<6"`.
5. Connect the board when you are ready to replace its firmware.
6. Close any serial monitor using its port.
7. Replace `YOUR_PORT` below with this board's actual serial port.
8. Run the following command once.

```sh
python -m esptool --chip esp32s3 --port YOUR_PORT write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x0000 bootloader.bin 0x8000 partitions.bin 0xE000 boot_app0.bin 0x10000 Tower-Control.bin
```

## First start and recovery

1. Wait for the Tower Control home screen.
2. Tap **About** to check the installed version.
3. Scan the QR code with your phone to check that it opens [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/).
4. Tap **Back**.
5. Tap **Career** to check any previous records.
6. Tap **Back to shifts**.
7. Tap **Learn** for a guided flight sequence.

If startup stalls, check the serial log at 115200 baud for the firmware version, memory availability and touch status. Check that the startup profile and touch driver match the board (GT911 for C, XPT2046 for R). On the R board, [calibrate the screen](README.md#calibrate-resistive-touch) if taps land off centre. A frame allocation error calls for checking the OPI PSRAM profile and board model. If the application does not boot after a layout change, verify the target and offsets before reinstalling the four matching files.

If Home says **Save unavailable**, stop before erasing anything. A failed career read prevents further score writes until a successful restart. The original career record remains available for migration. Volume and mute use their own setting.

## Check the installation on the display

Use these checks to verify controls and saved settings on your board. A completed scheduled shift increments the career count.

1. Note the existing scores on **Career**.
2. Complete the four decisions in **Learn**.
3. Start **Lake Haven** at night from Home.
4. Open the upper-right pause menu before the first landing.
5. Wait 15 seconds.
6. Check that the clock stayed still and the pilot audio paused.
7. Tap **Home** in the pause menu.
8. Tap **Cancel** to keep the shift.
9. Tap **Resume shift** to continue.
10. Finish the shift to check the score report.
11. Start **Random** from Home.
12. Note the first two callsigns.
13. Finish the random shift.
14. Use **Watch replay** to check the same traffic and score.
15. Tap **Retry** to check the same opening pair.
16. Return Home through the pause confirmation.
17. Check that **Career** shows the random best separately.
18. Try **Practice → Drills → Crossing** for 40 seconds.
19. Try **Practice → Drills → Runway** with **Wait** and a 1:20 departure.
20. Set a different volume in Practice.
21. Mute the radio.
22. Restart the board.
23. Check that the opening music stays muted.
24. Check that the scores and volume survived the restart.

For performance checks, inspect the 115200 baud log during a busy shift. The `[atc]` line reports frame rate, render time, transfer time, heap, free PSRAM and active optimizations. The `[career]` line reports save verification. The optional HD pack should show 210 microSD replacements and zero rejected files.

## Rebuild the packages

1. Select **atc-jc4827w543** in Arduino Maker Workshop.
2. Compile the capacitive release profile `atc-jc4827w543`.
3. Run `python tools/preview.py --test` in the sketch folder.
4. Run `python tools/package_release.py --output out/release` with Python 3.9 or later.

The packaging tool reads the local build output and checks the profile, sources, flash images and offsets. It creates a firmware ZIP, a source ZIP and archive checksums. The source ZIP removes the workstation's serial port selection. No flashing tool runs during packaging.
