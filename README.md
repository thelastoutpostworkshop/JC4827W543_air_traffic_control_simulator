# Tower Control

[![Buy Me a Coffee](https://img.shields.io/badge/Buy_Me_a_Coffee-FFDD00?logo=buymeacoffee&logoColor=black)](https://www.buymeacoffee.com/thelastoutpostworkshop) [![Donate via PayPal](https://img.shields.io/badge/Donate_via_PayPal-003087?logo=paypal&logoColor=white)](https://www.paypal.com/donate/?hosted_button_id=GF3QFYJ2BX9SA)

**1.0.2** · [Upload the firmware to your board](https://thelastoutpostworkshop.github.io/firmware/)

Choose the [build profile](#build-for-the-display) that matches your touchscreen. **JC4827W543C** uses GT911 capacitive touch. **JC4827W543R** uses XPT2046 resistive touch. The [firmware ZIP](INSTALL.md#install-the-prebuilt-firmware) contains a separate folder for each board.

Run the tower at Port Alder or Lake Haven on the 480 × 272 **JC4827W543**. Choose an airport, tap **Day shift** or **Night shift**, then **Start shift**. Seven flights share one runway for three minutes. Port Alder uses coastal runway 07. Lake Haven uses runway 12 through a mountain pass. The simulator runs offline with built-in voices.

| Choose a shift | Lake Haven at night |
| --- | --- |
| ![Home screen with the Port Alder day shift selected](docs/home.png) | ![Night radar with illuminated roads and WJA217 queued behind ACA452](docs/lake-night.png) |

At startup the airliner climbs over the tower to a five-second melody. The ESP32 synthesizes each note and its reverberation live. **Tap any control to skip straight to your choice**, or tap the sky to skip without selecting anything. Once the plane settles, tap it to replay the intro. Returning Home keeps the lights moving without repeating the music. The theme follows the volume and mute settings and works without an SD card.

## About the Workshop

Tap **About** beside **Career** on Home to see the Workshop portrait and your installed version. The QR code on this screen opens [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/).

Tap **Help & feedback** to see the QR code for [Tower Control on GitHub](https://github.com/thelastoutpostworkshop/JC4827W543_air_traffic_control_simulator).

Scan it with your phone to read the guide, ask for help or suggest an improvement.

When reporting a problem, include the version and touchscreen model shown beside the code.

Both screens work offline. Your phone needs internet access to open the links. **Back** returns to About, then Home, keeping your airport and time of day.

| About | Help & feedback |
| --- | --- |
| ![Workshop portrait, firmware version and Maker Tools code](docs/about.png) | ![Tower Control project QR code, firmware version and touchscreen model](docs/help.png) |

## First flight

1. Tap **Learn** on Home.
2. Follow the cyan button through four decisions at Port Alder.
3. Tap **Play Port Alder day** when you are ready to start the clock.

The lesson waits for you at each decision. You launch WJA217, clear two arrivals and queue POE348 behind the second arrival. The lesson leaves your scores untouched. **Practice** opens free play and the [drills](#try-the-conflict-drills) at Port Alder. **Drills → Home** returns to airport selection.

| Learning to land | Pausing a shift |
| --- | --- |
| ![The third lesson asks you to clear JBU624](docs/learn.png) | ![The pause menu shows time, completed flights and points](docs/pause.png) |

Tap the **pause bars** in the upper right of a live shift to stop time, traffic, weather and radio playback. **Resume shift** continues from the same instant. Leaving or restarting asks for confirmation. **Cancel** keeps the shift paused. Discarding a run leaves saved records intact.

## Choose a shift

Choose an airport and a day or night shift. **Start shift** runs the scheduled career timetable below. **Random** generates new traffic for the same airport and time of day.

| Airport | Shift | First decision | Watch for |
| --- | --- | --- | --- |
| Port Alder | Day | Launch WJA217, then clear ACA452. | Queue POE348 behind JBU624. |
| Port Alder | Night | Launch WJA217, then clear ACA452. | Queue POE348 for 0:45 between arrivals. |
| Lake Haven | Day | Queue WJA217, then clear ACA452 before 0:13. | Queue AAL785 ahead of DAL790. |
| Lake Haven | Night | Queue WJA217, then clear ACA452 before 0:12. | UAL385 calls at 1:15 with just 11 seconds left. |

### Lake Haven and the mountain pass

Lake Haven arrivals follow the valley east of the marked ridge, turn through **PASS** and fly southeast to runway 12. Once an arrival passes the marker, **Hold** is unavailable and conflicting takeoffs are blocked. You can still clear the arrival to land. The low-fuel flight cannot hold at any time.

| Day approach | Storm over PASS |
| --- | --- |
| ![An arrival turns toward the runway through the mountain gap](docs/lake-day.png) | ![Amber PASS countdown and disabled landing clearance for JBU624](docs/lake-pass.png) |

When the storm core covers the marker, **PASS** turns amber and shows the seconds until it reopens. This pauses new landing clearances. Existing clearances stand and queued departures can still use the runway. The timer follows live weather even if you hide WX or preview the next 30 seconds. Wait for cyan before tapping **Land**. Pressing **Hold** adds a full 25-second circuit.

For a perfect Lake Haven night shift, try this sequence.

| Shift clock | Instruction |
| --- | --- |
| 0:00 | Tap **Queue** for WJA217, then **Land** for ACA452 before 0:12. You can act while the pilots are speaking. |
| 0:20 | JBU624 calls during the storm. Wait for the pass to reopen around **0:32**, then tap **Land**. |
| 1:15 | Clear low-fuel UAL385 first. Queue POE348. |
| 1:56 | DAL790 calls during the second storm. Tap **Land** when the pass reopens around **2:09**. |
| 2:26 | Queue AAL785. Runway 12 clears at 2:53 and the report appears at 3:00. |

The daytime shift has the same first closure and a clear pass for DAL790. Each airport and shift keeps its own best score.

## Random traffic

Each run has seven flights, three minutes and a possible 700 points. Callsigns, request times, runway slots and the order of arrivals and departures vary. The generator leaves room for a perfect run, including clearance windows around Lake Haven's storms.

![FFT212 waiting while DAL790 approaches Lake Haven at night](docs/random.png)

- At Port Alder, the first departure can go now.
- At Lake Haven, queue the departure behind the arrival on short final.
- Listen for UAL385 at **1:15**. A low-fuel arrival cannot hold.
- **Restart**, **Retry** and **Watch replay** keep the same timetable. Choose **Random** again from Home to generate fresh traffic.

## Career and instant replay

Open **Career** to see scheduled and random bests for each airport and time of day. Scheduled shifts award stars at **200**, **450** and **650** points. Your rank advances every three stars, from Trainee to Controller, Senior, Supervisor and finally Tower chief at 12 stars. All shifts are available from the start. Random shifts have their own best scores and leave stars, rank, scheduled shift count and last scheduled selection unchanged.

| Career after one shift | Watch replay |
| --- | --- |
| ![Three stars for a 700-point night shift](docs/career.png) | ![Replay showing the time and callsign of the last command](docs/replay.png) |

At **3:00**, the ESP32 saves a completed scheduled shift or an improved random score in onboard nonvolatile storage (NVS). It alternates between two records and checks each write. Existing career saves load automatically. **NOT SAVED** indicates a storage error. If loading fails at startup, the game blocks score writes for that session to protect the previous record. No SD card is required.

**Watch replay** reconstructs the last shift from your accepted clearances. The bottom left shows the last command and its time. Tap **Pause**, **Resume**, the speed button to cycle through **4×, 8× and 1×**, or **Report** to skip to the end. Playback is silent and never adds a shift or changes your record. Recordings are available from the report until you leave it or restart the board.

![WJA217 accelerating on runway 07 while ACA452 holds to the west](docs/radar.png)

*Desktop rendering from the firmware's RGB565 drawing code. The amber lights and countdown identify an occupied runway.*

## Handle a Mayday

Tap **Drills → Mayday**. AFR831 declares an emergency on final while ACA452 flies toward a storm. You have **16 seconds** to hold WJA217 short and clear AFR831 to land. Each flight has a dedicated button along the bottom. The speaker plays the distress call and readback, and captions remain visible on mute.

| Emergency call | Runway inspection |
| --- | --- |
| ![AFR831 declares a Mayday while WJA217 waits for takeoff](docs/mayday.png) | ![Red edge lights, yellow crosses and an inspection vehicle on runway 07](docs/inspection.png) |

1. Tap **To BAY** on the right as soon as the drill starts. ACA452 turns away from the storm while you handle the emergency. You can also drag ACA452 to choose a heading.
2. Tap **Hold short** on the left to keep WJA217 off the runway, then **Land 07** in the middle to give AFR831 priority. Finish both before the countdown hits zero. AFR831 touches down at 0:18.
3. At **0:34** AFR831 vacates and runway 07 closes for 12 seconds. A vehicle with flashing beacons checks the runway. Takeoffs and landings are blocked. You can leave ACA452 on its current route or tap **Hold 25s** when the full orbit is clear of weather and terrain.
4. At **0:46** runway 07 reopens. Tap **Rejoin 07** on the right when available. If you ordered a hold, let it finish first. Rejoin before the 90-second timer expires. Once both arrivals park, **Emergency resolved** appears.

For an extra challenge, launch WJA217 after reopening and manage ACA452 until the runway is free. **Retry** starts over after a missed clearance or an unsafe flight. **Replay** repeats a successful rescue.

## Read the weather radar

The radar starts with **WX** on. Green shows light rain, yellow and orange show heavier rain, and red marks the strongest parts of a thunderstorm. Three simulated storm cells move west-northwest and change intensity. The motion follows the scenario clock, so a replay starts with the same weather. No internet connection or SD card is required.

Tap **WX** at the top to open the legend and weather controls. If a warning replaces the badge, tap anywhere in the middle of the header between the speaker area and the menu.

- **+30s WX** previews the weather 30 seconds ahead. An amber **+30** and **Forecast** label identify the preview. Aircraft, clearances and shift time continue live.
- **Live WX** returns to current weather. Closing the panel with **×** or a tap on the map also ends the preview.
- **Hide WX** and **Show WX** switch the overlay off and on. The setting carries through drills and replays until reboot.

| Live at 0:20 | Weather forecast for 0:50 |
| --- | --- |
| ![Live radar over the bay](docs/weather.png) | ![The storm moves over runway 07 in the 30-second forecast](docs/forecast.png) |

These two desktop renders show the same aircraft positions. Weather affects flight decisions in **Divert**, **Mayday** and [Lake Haven shifts](#lake-haven-and-the-mountain-pass). Practice, Crossing, Runway and Port Alder shifts keep their original rules.

## Divert an arrival around a storm

Tap **Drills → Divert**. ACA452 is selected, flying east at 2,000 ft. Its current heading takes it into the storm in about 17 seconds. Your goal is to reach the turquoise **BAY** circle and clear the arrival to land on runway 07.

| Opening decision | Ready to rejoin |
| --- | --- |
| ![ACA452 approaching a storm with BAY to the southeast](docs/divert.png) | ![BAY reached with the green Rejoin button enabled](docs/bay.png) |

1. **Turn early.** Drag from ACA452 toward the centre of BAY and release. A green preview shows a route clear of weather and terrain for the next 20 seconds. A red preview marks a predicted hazard. Drag back to cancel. For an assisted turn, tap **To BAY** in the first ten seconds. This sets one heading, so you can still adjust the flight.
2. **Watch the ridge and the radar.** The hatched ridge requires at least 3,000 ft. Avoid orange and red storm cores at any altitude. The alert shows the threatened flight and time to entry. The live hazards remain active with **Hide WX** or **+30s WX** selected.
3. **Rejoin runway 07.** When ACA452 enters the circle, **BAY reached** appears. Tap **Rejoin** as soon as it turns green. This clears the curved approach and landing. A busy runway or an unsafe final blocks the clearance. The 90-second limit applies to issuing the clearance. Let the aircraft roll out and park to complete the drill.

The other aircraft remain controllable. Keep them separated. ACA452 turns at 30 degrees per second and changes altitude at 200 ft per second in the simulation. AFR831 turns at 20 degrees per second and changes altitude at 120 ft per second. Allow it more time to respond.

After a storm entry, terrain violation, loss of separation or timeout, tap **Retry**. After landing, **Replay** starts the same drill. **Practice** returns to free play.

## Play a three-minute shift

Choose **Port Alder → Day shift → Start shift**. The clock starts immediately. WJA217 is selected at the runway entrance. Tap **Take off**, then **Land** for ACA452. Landing clearance authorizes touchdown at the time shown on the button. You can give it while the runway is still occupied. From practice, **Drills → Play shift** starts the airport and shift selected on Home.

![Launch decision at 0:50 with JBU624 on short final](docs/shift.png)

The top bar shows elapsed time, the score and completed flights. A conflict temporarily replaces the score with both callsigns and the gap or countdown. Each aircraft needs 16 seconds on the runway. The map keeps moving while you use the controls.

- Tap an aircraft or its label. **Next** cycles through requests. **List** returns to the flight strips. A check mark identifies a booked departure or cleared arrival.
- **Take off** starts a departure now. **Queue** reserves a future launch at the displayed time, then starts it automatically if the runway is still safe. Booking opens 30 seconds before the planned departure. If a new hold makes a booked launch unsafe, the pilot requests clearance again.
- **Land** clears an arrival for its scheduled touchdown. **Hold** adds 25 seconds and cancels landing clearance. Clear the pilot again after a hold. **UAL385** calls at 1:15 with low fuel and cannot hold.
- Tap **Shift menu** at the top right to pause. In a random shift the same button reads **Random**. The speaker controls work during play.

### Aim for 700 points

| Time | What to do |
| --- | --- |
| 0:00 | Launch WJA217 within five seconds. Clear ACA452 to land before 0:30. |
| 0:32 | Clear JBU624 to land at 1:02. |
| 0:50 | Queue POE348 for 1:20. Launching now would force JBU624 to circle. |
| 1:15 | Clear UAL385 to land at 1:38 when the low-fuel call arrives. |
| 1:40 | Clear DAL790 to land at 2:10. |
| 1:58 | Queue AAL785 for 2:28. The runway clears at 2:44. |

Each completed flight earns 100 points. A delay costs one point per second past the [reference runway times](PLAN.md#first-shift-test-case), rounded up. Departures get five seconds of grace. Delays are counted when the flight clears the runway. Each forced go-around, missed landing clearance or emergency landing without clearance costs 50 points. A warning by itself costs nothing. Scores stop at zero.

At **3:00** the report shows your score, deductions and a decision to revisit. **Retry** starts the same shift immediately. **Home** returns to the airport choices. Both keep the volume and mute settings.

![Shift report with three stars and a new personal best](docs/shift-report.png)

### Try to recover from an early launch

Launch POE348 at 0:50, then select JBU624. Its forced circuit leaves only 11 seconds before UAL385. Tap **Hold** twice more, then **Land** for JBU624. Clear UAL385 as usual. At 1:40, hold DAL790 once and clear it to land again. Launch AAL785 at 1:55, after UAL385 vacates. All seven flights can still finish by 2:51 for **550 points**.

## Try the conflict drills

Tap **Drills** at the top right. Each choice starts fresh and keeps the volume and mute settings. Choose **Practice** to return to regular traffic.

### Crossing

ACA452 and AFR831 are converging at 3,000 ft. The amber ring marks where they will first lose separation. The header shows both callsigns and time remaining. With 10 seconds left the warning turns red and the tower calls “Traffic! Traffic!”

Drag **ACA452** straight down to preview a southbound turn. Release while there is still room to turn. The aircraft keeps turning after the warning disappears because the predictor can already see the new route is clear. Another solution is to select **AFR831 → ALT → + → + → Apply** early enough to climb to 4,000 ft.

Keep the flights separated for **40 seconds**. An actual loss of separation ends the exercise immediately. The result shows the elapsed time, a tip and buttons for **Retry** and **Practice**.

| Warning | Missed turn |
| --- | --- |
| ![Traffic warning on the crossing path](docs/crossing.png) | ![Separation lost after 21 seconds with guidance for the next attempt](docs/drill-result.png) |

The game checks up to 25 seconds ahead, including turns, climbs, descents and takeoffs. Two airborne flights lose separation when they are less than 32 map pixels apart horizontally **and** less than 1,000 ft apart vertically. These are gameplay settings for this map. The predictor checks again on each command and at least every quarter second of play.

### Runway

Tap the **speaker → Mute**, then **Drills → Runway**. The exercise starts at **0:50** in the [first shift](PLAN.md#first-shift-test-case). POE348 is selected. JBU624 is just 12 seconds from touchdown. A takeoff would occupy runway 07 for 16 seconds. Try both choices by restarting the drill.

- **Wait** keeps POE348 clear of the runway until **1:20**. Tap **Take off** as soon as it becomes available. JBU624 has cleared the runway, and UAL385, low on fuel since 1:15, can land at 1:38.
- **Take off** before 1:02 forces JBU624 to circle for 25 seconds. Its revised arrival at 1:27 leaves an **11-second gap** before UAL385. Tap **Hold JBU624** to add two more circuits and let UAL385 land first. One extra circuit would leave just 14 seconds. If you let the first circuit end without intervening, the simulator adds both circuits automatically.

![Muted runway exercise showing two arrivals 11 seconds apart and a hold command](docs/runway-conflict.png)

For a clean result, launch POE348 between **1:20 and 1:22**. A manual recovery after an early launch earns **Spacing restored**. An automatic extension ends the drill with **Hold missed**. Missing the departure window can leave POE348 on the apron for **Departure missed**. In a scored shift you manage the remaining flights and must issue a new landing clearance after a hold.

## Listen to the pilots

Each of the nine aircraft has a distinct voice for its callsign, clearances and numbers. The same pilot follows the aircraft between exercises and airports. Kore is the tenth voice and speaks only the two tower warnings. The speaker area shows the transmitting callsign and a caption. A soft burst of radio hiss fades in and out at each end of a transmission.

The desktop `--radio-demo` sample plays the voices in this order.

| Callsign | Voice | English accent | Role |
|---|---|---|---|
| ACA452 | Heart | American | Arrival |
| JBU624 | Fenrir | American | Arrival |
| UAL385 | Emma | British | Arrival |
| DAL790 | Puck | American | Arrival |
| WJA217 | Michael | American | Departure |
| POE348 | Isabella | British | Departure |
| AAL785 | Onyx | American | Departure |
| FFT212 | Bella | American | Departure |
| AFR831 | George | British | Overflight and Mayday |
| TOWER | Kore | American | Traffic and runway conflicts |

1. Listen for ACA452's landing request, WJA217's departure request and AFR831's first contact. These calls are spaced out over the first 16 seconds.
2. While one pilot is talking, drag a different aircraft to a new heading. Release, then select another flight. The first pilot finishes and the readback identifies the flight you commanded. The current selection can change independently.
3. Tap the **speaker** at the top left to open the radio controls. Choose one of five volume levels with **−** and **+**. **Mute** silences the voices and tones while retaining the level and captions. **Replay** queues the current or last call. **×** returns to the flight controls.
4. Leave an arrival without a landing clearance for 75 seconds to trigger its low-fuel request. The amber symbol, callsign and **Low fuel** message stay visible even when muted. An existing hold finishes normally, but the pilot will decline a new hold. The warning clears at touchdown.

The first boot starts at 60% volume. The board remembers volume and mute separately from career records and restores them before the opening music. **Unsaved** on the radio panel indicates a storage problem.

In the six-call queue, newer changes to the same setting for the same aircraft replace pending readbacks. Mayday calls, priority landing readbacks and low-fuel calls take precedence over routine traffic, in that order. Urgent tower warnings interrupt calls immediately. A relevant interrupted call restarts after the warning. Replay recalls pilot messages and stays disabled during a tower warning.

![Radio controls and live callsign](docs/radio.png)

### Optional microSD voices

All 210 standard clips are embedded in flash at 8 kHz, 8-bit mono. Both airports can use the optional 12 kHz, 16-bit pack. Its sampling rate preserves the filtered radio speech band up to 3.42 kHz while letting the complete pack fit in PSRAM.

1. Unzip [PortAlder-HD.zip](extras/PortAlder-HD.zip) to the root of a microSD card so the first file is at `/PortAlder/ACA452.wav`.
2. Insert the card with the board powered off.
3. Power on the board to load the pack into PSRAM.

Missing or invalid files fall back to the embedded recordings. Older packs can still supply the three original Practice voices and tower alerts. The six reassigned callsigns now use filenames such as `V3JBU624.wav` so the old shared voices cannot override them.

For custom recordings, preserve the filenames and the meaning of each fragment. Use mono PCM WAV, 8 or 16 bits, at 8, 12, 16 or 24 kHz. Each file may be up to 5 seconds and 256 KiB. The loader accepts up to 5 MiB total.

## Try the demo

Choose **Practice** on the home screen.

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

## Check the display, touch and speaker

1. Open **Practice**.
2. Hold the **speaker area** at the upper left for 1.5 seconds to pause traffic.
3. Check the colour bars and grayscale gradient.
4. Tap the five cyan targets in order, starting at the upper left and finishing in the centre.
5. Tap **Test speaker** to play a two-note chime.
6. Choose **Back to radar** to resume the exercise.

The diagnostics screen also shows free heap and PSRAM.

## Developer mode

Developer mode is off by default. The Arduino Maker Workshop profiles in [sketch.yaml](sketch.yaml) set `ATC_DEVELOPER_MODE` through `build_properties`. When the flag is omitted, [src/BuildConfig.h](src/BuildConfig.h) defaults to `0`.

| Profile | Mode | Diagnostics |
| --- | --- | --- |
| `atc-jc4827w543` | Release (`0`) | GT911 capacitive touch (default), display, speaker and memory checks |
| `atc-jc4827w543-resistive` | Release (`0`) | XPT2046 resistive touch, display, speaker and memory checks |
| `atc-jc4827w543-dev` | Developer (`1`) | All release checks plus **Benchmarks** and the **Close pair** test in Practice |

1. Select the desired profile in Arduino Maker Workshop.
2. Compile the sketch.

For a [two-board release](INSTALL.md#rebuild-the-packages), compile both production profiles separately. Exclude the developer profile.

All profiles start the ESP32-S3 with **ASM** for Weather, Graphics and Text, **Packed** for Display, **Smart ASM** for Display tiles and **Combined** for Map + weather. The following tests require the developer profile.

### Check close aircraft and touch

1. Open diagnostics in **Practice**.
2. Tap **Close pair** to start a fresh exercise with the airborne flights 20 pixels apart.
3. Tap between the two aircraft.
4. Choose either callsign from the bottom bar before issuing a command.
5. Reopen diagnostics.
6. Tap **Restart** to restore the initial traffic.

Scored shifts hide this reset shortcut.

### Compare graphics, text and display transfers

1. Open **Practice**.
2. Hold the speaker area for 1.5 seconds to pause the exercise.
3. Tap **Benchmarks**.
4. Tap either choice in a row to time both paths and select the one you tapped.

The cyan outline identifies the active choice. Times are in microseconds per workload, so lower is faster.

| Row | Left | Right | Work timed per pass |
| --- | --- | --- | --- |
| Weather | C++ | ASM | One full weather overlay |
| Graphics | C++ | ASM | Rectangles, rounded corners, lines, dots, a circle and an aircraft polygon |
| Text | C++ | ASM | Callsigns, altitude and speed labels, a caption, a title and a scaled score |
| Display | Standard | Packed | Copy, convert and send five tile runs over the 32 MHz QSPI bus |

**Touch check** returns to the five targets. **Back to radar** resumes the exercise with your selections. Each row is independent. For a gameplay comparison, use the same drill, time interval and weather state with only one row changed.

Each test discards a warm-up pair and averages six passes per choice, alternating which runs first. Drawing tests start with identical copies of the map and swap destination buffers. They compare every pixel and the changed tiles outside the timer. A mismatch or insufficient scratch memory restores the reference for that row.

The graphics path uses [Xtensa rectangle fills](src/graphics/CanvasKernels.S) and packed RGB565 blending. Text uses an assembly loop for the four fonts and C++ blending for scaled text. The [packed display path](src/graphics/Transfer.S) swaps the two bytes of each pixel while copying to internal RAM. It skips a second conversion in the display library. The check compares staged bytes before any timed sends. The panel has no readback, so check colours, text and tile boundaries on the physical display after returning to the radar. Diagnostics always opens with the standard transfer path.

At 115200 baud, look for `[wx-bench]`, `[gfx-bench]`, `[text-bench]` and `[display-bench]`. In gameplay, `[atc]` identifies the active paths with `renderer=` (weather), `gfx=`, `text=` and `tx=`. Compare average painting time (`paint`), tile copying and transfer time (`send`), peak draw and transfer time (`max`) and FPS. The 30 FPS target can hide a reduction in frame time.

### Compare frame updates

1. Open **Benchmarks** as described above.
2. Tap **Frame updates**.
3. Choose **Send all**, **Smart C++** or **Smart ASM** to time all three tile modes.
4. Choose **Separate** or **Combined** to time both ways of restoring the map.
5. Tap **Back to radar** to resume.

**Send all** transmits every queued 16 × 16 tile. Both smart modes compare RGB565 pixels with the last image sent to the panel. They skip identical tiles and join adjacent changes into horizontal runs. [Smart ASM](src/graphics/TileCompare.S) compares two pixels per word and stops at the first difference. The history uses 255 KiB of OPI PSRAM. If allocation fails, all queued tiles are sent. The first frame and the first frame after diagnostics refresh the whole panel.

The tile test changes 11 of 54 tiles in a saved copy of the diagnostics screen. The image on the panel stays steady. Timings include detection, the selected **Display** transfer path and history updates. The test checks the exact set of tiles outside the timer. A mismatch selects **Send all**.

**Separate** copies the background before applying the weather overlay. **Combined** reads each covered pixel directly from the map when blending the first storm. Additional storms blend in the same order as before. With **Weather → ASM**, the [Xtensa routine](src/graphics/WeatherPairs.S) handles pixel pairs. Both choices use the selected weather renderer. This test times map restoration and blending across the radar, checks every radar pixel and falls back to **Separate** on failure.

Each test warms up once and measures six passes per choice. **Renderers** returns to the first page. Changing Display or Weather clears the associated timings. The serial log reports `[tile-bench]` and `[restore-bench]`. During play, `tiles=` gives the comparison mode, `sent=` shows tiles sent versus queued in that reporting interval and `restore=` identifies the map path. The `send` time includes filtering and history updates.

### Compare C++ and assembly weather rendering

1. Open **Benchmarks** as described above.
2. Tap **C++** or **ASM** in the **Weather** row to time both renderers.
3. Choose **Back to radar** to resume.

The cyan outline shows the active choice. It applies to live and forecast weather across exercises until you change it or restart the board. A lower time in microseconds per scan is faster.

The comparison uses the cached airport map and three fixed Port Alder storm snapshots at 0, 30 and 60 seconds. After a warm-up, each renderer draws six full weather overlays. The order and destination buffers swap for the second pass over each snapshot. The timer excludes copying the map, checking pixels and sending the screen. A pixel mismatch or insufficient temporary PSRAM leaves C++ active.

The [Xtensa routine](src/graphics/WeatherPairs.S) interpolates storm intensity and blends RGB565 pixels in pairs. C++ handles the fade behind the compass and any unpaired edge pixels. The flight model, hazard checks and storm data are shared.

## Check the speaker

The 160 ms selection cue and 600 ms speaker check use 48 kHz, 16-bit stereo I2S, with the same signal in both channels. They use BCLK 42, WS 2 and data 41. Unmute before testing. The serial log's `[radio]` entries identify the speaking pilot, caption, volume, mute state, queued calls and cumulative count of I2S blocks with nonzero samples.

## Build for the display

See [installation and recovery](INSTALL.md) for step-by-step instructions, the prebuilt flash offsets and how to package a verified local build.

1. Open this folder as a trusted local sketch in VS Code.
2. In Arduino Maker Workshop's Arduino Home, select **`atc-jc4827w543`** for **IPS Capacitive touch** or **`atc-jc4827w543-resistive`** for **IPS Resistive touch**. Check the C or R suffix on the board or the touch option on your order.

All [build profiles](#developer-mode) use Arduino-ESP32 3.3.12, GFX Library for Arduino 1.7.0, 4 MB flash and OPI PSRAM. The C profiles use TAMC_GT911 1.0.2. The R profile sets `ATC_RESISTIVE=1` and uses XPT2046_Touchscreen 1.4.0. **Huge APP** gives the sketch and embedded voices a 3 MiB application partition. This layout uses USB uploads, removes the second OTA slot and changes the SPIFFS area. The NVS partition for career scores stays at the same offset and size. Both boards use the I2S speaker output and work without an SD card or Wi-Fi.

With AI integration enabled, the Maker Workshop MCP tools can compile the named profile. Uploading replaces the existing firmware. The native USB serial port can change when the board reconnects.

Serial diagnostics at **115200 baud** report frame rate, render and transfer time, heap, PSRAM, selection and commands. The `[clear]` lines show accepted runway commands and `[rwy]` shows occupancy and countdowns. The target values in `[command]` can be compared with the selected flight's current values in `[atc]`. Touch timing starts at detection and ends after transmitting the updated frame.

Watch `[drill]` for exercise starts and `[conflict]` for drill warnings, escalation and resolution. During a scored game, `[shift]` shows orders, runway use, completed flights, delays, conflicts and score. The `[wx]` log records visibility and forecast changes. The `wx=` field in each frame-rate report identifies the active view.

The `[career]` log reports the save check at the end of a shift. After reboot, the best scores appear in Port Alder day, Port Alder night, Lake Haven day and Lake Haven night order. A value of `-1` means unplayed. The `[menu]` entries show the selected shift and current rank progress.

### Calibrate resistive touch

Try the default mapping first. Press with a fingertip or a blunt stylus. To steer an aircraft, maintain light pressure while dragging and lift to issue the heading.

If taps land off centre, hold the screen while pressing and releasing **Reset**. Keep pressing the screen until **Touch calibration** appears. Lift, then press and release each of the four targets in order. The board saves a valid calibration separately from career and sound settings. A timeout or invalid sequence keeps the previous mapping.

After restarting, use the [five diagnostic targets](#check-the-display-touch-and-speaker) to check the corners and centre. These targets only check accuracy.

## Preview and test on a computer

From the repository root, use Python 3 with a C++17 compiler (`g++` or `clang++`). On Windows the script can also use `g++` in the Ubuntu-24.04 WSL distribution. The interactive preview uses Tkinter. PNG export uses Pillow.

```sh
python tools/preview.py --test
python tools/preview.py --home
python tools/preview.py --intro-demo out/intro.wav
python tools/preview.py
python tools/preview.py --shift
python tools/preview.py --radio-demo out/pilots.wav
python tools/preview.py --ms 7000 --flight ACA452 --snapshot out/arrival.png
python tools/preview.py --flight check --snapshot out/diagnostics.png
```

The `--developer` option enables the extra desktop tests and previews without changing the firmware configuration.

```sh
python tools/preview.py --developer --test
python tools/preview.py --developer --close-pair
python tools/preview.py --developer --flight bench --snapshot out/benchmarks.png
python tools/preview.py --developer --flight updates --snapshot out/updates.png
```

Use the mouse to tap, drag and hold. Choose `--home` for the animated airport selection screen. With no arguments the preview starts in practice. The preview shares the simulation, input logic and drawing code with the board. Desktop career scores last for one session. The interactive desktop window is silent. Use `--intro-demo` for the theme or `--radio-demo` for pilot voices. Both export 48 kHz stereo WAV files. Physical touch and the diagnostics long press run on hardware. Choose `--flight check` for a static preview of the test pattern.

The tests compare timed flight commands and a hold, takeoff and landing sequence at 15, 30 and 60 FPS. They also check runway availability at the exact 16-second limit and one tick later, queue advancement, closed holding paths, route prediction, touchscreen controls, label placement, partial redraw, WAV parsing, readback order, gain, mute, low fuel, the command queue and both audio cues.

The conflict tests compare the airborne forecast against actual motion in 25 ms steps and exercise the muted controls, warning priority and both runway decisions. Shift tests replay all seven flights with direct and queued departures, compare full and partial redraws through both reports, and check one-tap replay, randomized clearances and an unattended shift.

The release tests check 1,024 generated timetables, perfect randomized runs and replays at three frame rates, every lesson tap, pause and discard controls, drill outcomes and display updates. A desktop NVS substitute exercises old records, interrupted writes, failed reads, random bests and sound settings.

The weather tests compare the forecast to the future live radar with aircraft positions fixed. They check storm detection against rendered pixels, label and warning visibility, partial redraws and visibility after replay. Desktop tests compare portable models of the assembly routines against C++ for clipping, RGB565 blending, all printable glyphs, tile coverage and byte order. The on-board comparison exercises the Xtensa instructions and the actual display driver. Diversion replays exercise manual and assisted turns, the terrain floor, storm entry, separation, runway occupancy and landing at 15, 30 and 60 FPS.

## Regenerate the voice bank

The generated WAV data in `src/audio/Clips.cpp` is ready for a normal Arduino build. Regeneration is optional. The English lines and voice assignments are in [tools/make_voices.py](tools/make_voices.py). The voices are generated locally using [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). The models stay on the development computer.

In a Python environment with `kokoro-onnx==0.6.1` and NumPy, put `kokoro-v1.0.int8.onnx` and `voices-v1.0.bin` from the [v1.0 model files](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0) in `out/speech/`.

Run `python tools/make_voices.py` to regenerate the flash bank, pilot lookup table and microSD archive together.

The included glyph tables were generated from DejaVu Sans ([licence](assets/DejaVu-LICENSE.txt)). See [the font generator](tools/make_fonts.py) for regeneration instructions.
