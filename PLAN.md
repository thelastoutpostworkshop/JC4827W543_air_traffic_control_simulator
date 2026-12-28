# JC4827W543 Air Traffic Control Simulator

Build an original touchscreen game about managing arrivals and departures on a shared runway. Bring the pressure of a busy shift to life with a modern, full-colour air traffic display, responsive controls and pilots who talk back through the connected speaker.

**The two airports now have different runway operations.** Start with [Port Alder by day](README.md#play-a-three-minute-shift) on coastal runway 07 or manage [Lake Haven's mountain pass](README.md#lake-haven-and-the-mountain-pass) on runway 12. For the rescue exercise, select [Practice → Drills → Mayday](README.md#handle-a-mayday).

**Tower Control 1.0 includes [randomized three-minute shifts](#loop-9--randomized-solo-shifts).** Choose either airport by day or night. Longer shifts and difficulty options remain future work.

## Design direction

Design the screen like a contemporary aviation moving map. The player should be able to spot the selected flight, see where it is going and judge whether the runway will be free at a glance.

- **Map.** Start with a deep navy background, muted terrain and coastline detail, clearly marked runways and fine approach guides. Keep the background quiet enough for traffic to stand out.
- **Aircraft.** Use crisp silhouettes that rotate with heading. Draw white callsigns in a clean sans-serif typeface with aligned altitude and speed digits. Offset nearby labels and connect them to the correct aircraft with fine lines.
- **Selection.** Tap a flight or its label to highlight it with cyan brackets. Drag to preview the projected turn and route as a dashed line. Release to apply the heading and watch the aircraft turn smoothly.
- **Alerts.** Reserve amber for developing problems and red for urgent conflicts. Pair each warning with a symbol and short text so that players can respond with the speaker muted.
- **Controls.** Try a 480 × 220 map above a 52-pixel contextual command bar. Keep the runway status and next arrival visible while issuing commands. Show full flight details only for the selected aircraft.

Avoid CRT effects, scanlines, phosphor glow, rotating radar sweeps and pixel fonts. Use animation to show changes in flight paths, runway occupancy and control feedback.

## Loop 1 — Interactive airport radar

The first upload should open directly into a repeatable traffic demonstration. Keep hardware tests in developer mode so the airport is the first thing viewers see.

### Set up the Arduino Maker Workshop build profile

- [x] Create and save `JC4827W543_air_traffic_control_simulator.ino` in the repository root. Open the trusted sketch in VS Code with Arduino Maker Workshop AI integration enabled.
- [x] Call `list_connected_sketches` and use this project's returned absolute `sketchPath` for subsequent MCP calls. Check the ESP32-S3 target, flash, PSRAM settings and existing profiles with `get_project_context`.
- [x] Reference the JC4827W543 AVI player and audio animation projects for display, touch and I2S wiring. Include the actual drivers in the saved sketch before generating the profile. Start with Arduino_GFX and use TAMC_GT911 if the capacitive controller is confirmed.
- [x] Use Arduino Maker Workshop's `create_build_profile` to generate **`atc-jc4827w543`** from a successful build of the selected target. If the profile already exists, verify and reuse it. Keep the board settings, core and library versions in the project's version-controlled `sketch.yaml`.
- [x] Select `atc-jc4827w543` in Arduino Home through `select_build_profile`. Creation alone leaves the previous selection in place. Verify the selection with `get_project_context` and run a clean `compile_sketch` with the profile explicitly specified before the first upload.

### Build the demonstration

- [x] Draw a fictional coastal airport with land and water, subtle terrain, runway markings, taxiways, terminals, approach guides, range indicators and a simulation clock.
- [x] Separate the static map from moving symbols, labels and projected paths. Use a 480 × 272 RGB565 framebuffer in PSRAM and render the same scene on the desktop for visual checks.
- [x] Run the three flights below on a repeatable schedule. Rotate each moving silhouette to match its heading, show a short track history and label flights with callsign, altitude and speed.

| Flight | Starting situation |
| --- | --- |
| ACA452 | Approaching the runway |
| WJA217 | Waiting for departure at the runway entrance |
| AFR831 | Crossing the controlled airspace |

- [x] Tap a flight or its label to show animated cyan brackets, its projected path and details in the command bar. Play a short radio acknowledgement tone through the connected speaker. Tap empty map space to deselect.
- [x] Add serial diagnostics for boot, display and touch initialization, detected memory, frame times, selection events and audio playback. Include a developer test pattern, five touch targets and a repeatable speaker check.

### Verify Loop 1 on the board

Use the [hardware iteration procedure](#hardware-iteration-procedure) below. The [demo guide](README.md#try-the-demo) describes the physical checks.

| Check | Target |
| --- | --- |
| Display | Full 480 × 272 RGB565 scene with readable labels, no clipping or flicker |
| Frame rate | 30 FPS with all three flights present and a route selected |
| Touch | Correct selection at all five test points and under 100 ms from touch detection to the updated frame |
| Memory | No sustained loss of free heap or PSRAM across repeated demo cycles |
| Audio | A clean acknowledgement without pausing aircraft motion or input |

#### Results from 19 December 2026

- [x] Arduino Maker Workshop created and selected `atc-jc4827w543`. Compiled and uploaded to the ESP32-S3 on COM8. Serial startup reported a 480 × 272 NV3041A, GT911 at 0x5D, 4 MB flash, 8 MB PSRAM and successful I2S initialization.
- [x] The first build measured 23.7 FPS. Sending only changed 16 × 16 tiles raised the unselected demo to 30 FPS. During a 55-second capture, average draw and transfer times per reporting window were 12.5–13.6 ms. Free heap stayed at 306,764 bytes and free PSRAM at 7,862,396 bytes across two cycle boundaries.
- [x] Desktop checks passed at 120 points in the script, including selection, label bounds and redraw after diagnostics. An additional 1,800-frame comparison matched full redraws pixel for pixel. These results cover the renderer and touch logic.
- [x] Charles heard both the 160 ms aircraft selection chime and the 600 ms **Test speaker** cue on the board. The firmware generates both cues without an SD card. Serial capture confirmed that I2S transmitted all 16 nonzero blocks for each of six selection chimes. Both cues also passed the desktop tests.
- [x] The COM8 capture showed selection of all three flights, switching and deselection. With a route selected, the radar ran at 30.0–30.3 FPS. All seven touch updates took 34.7–37.1 ms from detection to the updated frame. Free heap stayed at 293,080 bytes and free PSRAM at 7,862,396 bytes across two cycle boundaries.
- [x] Charles confirmed readability on the physical display.
- [x] Charles confirmed the five-point touch test in diagnostics.

**Done when** Charles can select each flight, switch between flights and deselect on the physical board. Record the build profile, hardware results and any missed targets before moving on. Keep flights on scripted routes until Loop 2.

## Subsequent development loops

### Loop 2 — Heading, altitude and speed

- [x] Keep aircraft movement and flight states in portable C++. Use a fixed simulation step independent of rendering and audio.
- [x] Add heading preview, altitude and speed controls. Model gradual turns, climbs, descents and speed changes.
- [x] Offer large callsign buttons when a tap could select more than one flight. Block commands until the player chooses.
- [x] Charles confirmed that both callsigns could be chosen one-handed on the board with two aircraft 20 pixels apart in [Close pair](README.md#check-close-aircraft-and-touch).

**Done when** replaying timed commands at different frame rates produces the same flight paths.

#### Loop 2 results from 19 December 2026

- [x] The simulation advances in 25 ms steps. Nine commands replayed over three minutes at 15, 30 and 60 FPS produced identical positions, headings, altitudes and speeds at all 2,700 shared sample times.
- [x] Desktop tests passed for drag preview and cancellation, heading wrap, gradual changes, target limits, a stationary WJA217, ambiguous taps and both audio cues. Partial screen updates matched full redraws across 480 scene samples. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] Inspected the desktop preview at 480 × 272. Label placement now favours positions clear of the projected route. Practice traffic turns inward at the sector boundary. During that manoeuvre, only heading is locked.
- [x] Arduino Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8. The build used 443,880 bytes of flash (33%) and 48,928 bytes of static RAM (14%). Serial startup identified Loop 2, the GT911 and successful I2S initialization.
- [x] During a 60-second capture with no flight selected, every reporting window measured 30.0 FPS. Average draw and transfer times were 12.5–13.6 ms. Free heap held at 292,392 bytes and free PSRAM at 7,862,396 bytes.
- [x] Charles confirmed the green turn preview and gradual responses to heading, altitude and speed commands on the touchscreen. A second COM8 capture showed ACA452 turning from 070° through 112° to 130° and AFR831 turning from 265° through 330° to 000°. The capture recorded heading commands only. Selection and command updates took 27.6–28.9 ms, with 29.9–30.3 FPS and unchanged free heap and PSRAM.

### Loop 3 — Takeoffs, landings and holding patterns

- [x] Model runway occupancy and arrival and departure queues. Add Hold, Land, Take off and Wait. Explain unavailable commands.
- [x] Add desktop tests for a landing, a departure and an aircraft returning from a hold.

**Done when** a player can sequence an arrival and a departure on the shared runway without losing sight of either aircraft.

#### Loop 3 results from 19 December 2026

- [x] Runway 07 has independent arrival and departure queues. Each cycles through four callsigns. **Next** advances a queue after its current flight completes. AFR831 remains available for vectoring.
- [x] A hold lasts 25 seconds and a departure wait lasts 10 seconds. Entering the runway for takeoff or touchdown reserves 16 seconds. During final approach, a departure needs the full 16 seconds before touchdown. The button explains when the runway is busy or the arrival is too close.
- [x] Desktop tests covered both orders of operation, return from a hold, blocked commands, a takeoff with exactly 16 seconds left before touchdown and a denied request 25 ms later. A hold, takeoff and landing sequence matched at all 1,200 shared checkpoints at 15, 30 and 60 FPS.
- [x] Simulated touchscreen input and partial redraws matched the reference renderer throughout a runway exercise. AddressSanitizer and UndefinedBehaviorSanitizer passed. A separate randomized desktop stress run checked 2.4 million steps without overlapping runway occupancy. All 1,206,592 sampled route predictions were within 0.1 pixel of the simulated positions.
- [x] Arduino Maker Workshop built and uploaded `atc-jc4827w543` on COM8. Flash usage was 451,828 bytes (34%) and static RAM usage was 49,352 bytes (15%). The upload hash was verified.
- [x] The 60-second capture on COM8 identified Loop 3, the GT911 and successful I2S initialization. Frame rates were 29.9–30.3 FPS. Free heap held at 291,968 bytes and free PSRAM at 7,862,396 bytes. Selection and landing clearance updates took 28.0–35.9 ms.
- [x] Charles confirmed that he could follow the full hold, departure and landing sequence with runway lights and countdowns. The serial capture independently showed ACA452 accepting a landing clearance and descending to 150 ft. It ended before touchdown.

### Loop 4 — Pilot communications

- [x] Queue short embedded WAV clips for pilot requests and readbacks without blocking input or simulation. Include a low-fuel call, volume and mute controls.
- [x] Add callsign fragments, different voices and radio squelch. Keep larger voice packs on optional microSD storage.

**Done when** the player can change a heading during a radio call and the spoken response matches the selected flight.

#### Loop 4 results from 19 December 2026

- [x] Added three synthetic pilot voices, nine callsigns and 65 embedded WAV clips. The radio snapshots command values and callsigns, mixes button cues with speech and displays captions even when muted. New arrivals request priority if still awaiting clearance at 75 seconds. A low-fuel arrival can finish a hold but cannot enter another.
- [x] Desktop tests passed for all 65 WAVs, spoken fragment order, overlapping requests, volume, mute and replay. In the live input test, AFR831 correctly read back heading 090 after a command issued during ACA452's call and a subsequent switch to WJA217. Existing simulation, touchscreen and rendering checks passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Maker Workshop compiled and uploaded `atc-jc4827w543` on COM8. Upload verification passed. Flash usage was 991,768 bytes (75% of the application partition) and static RAM usage was 52,640 bytes (16%).
- [x] Charles confirmed that the pilot and heading matched during live operation. He also confirmed volume adjustment, muted captions, replay and unmute on the physical board.
- [x] Serial capture confirmed 65/65 embedded clips, AFR831 playback, mute and level changes, ACA452's low-fuel transmission at 75 seconds and its landing readback. Measured 30.0–30.3 FPS, 287,912 bytes of free heap and 7,862,396 bytes of free PSRAM throughout the capture.
- [x] A desktop simulation of the card loader accepted all 65 files from the [optional 24 kHz pack](extras/PortAlder-HD.zip) and retained embedded audio for invalid or missing files. The pack needs 2,866,684 bytes of PSRAM. Physical microSD playback remains unverified.

### Loop 5 — Conflict detection and prediction

- [x] Predict runway conflicts and loss of aircraft separation. Show where a conflict will occur and give urgent calls priority.
- [x] Test a busy approach with audio muted, including the early departure in the first shift below.

**Done when** the player receives a warning in time to act and resolving the conflict clears the warning.

#### Loop 5 results from 19 December 2026

- [x] The [Crossing and Runway drills](README.md#try-the-conflict-drills) run from the touchscreen. A 25-second forecast uses the flight model to predict the first loss of separation. The amber marker turns red with 10 seconds left. The tower interrupts routine calls. Captions and the map remain active when muted.
- [x] Desktop replay predicted the crossing at 21.450 seconds. A southbound turn cleared the warning. Tests covered the separation limits, takeoff, a one-tick loss, the forecast horizon, radar redraws and muted input. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] In the runway drill, launching POE348 before 1:02 puts JBU624 and UAL385 just 11 seconds apart. Holding JBU624 for two extra circuits restores spacing. The drill extends the hold automatically after one circuit if the player does nothing. Waiting until 1:20 leaves room for both arrivals. Desktop testing covered all 480 early departure ticks and all 161 ticks of the safe gap from 1:18 to 1:22.
- [x] The voice bank now includes 67 embedded clips. A desktop test of the optional HD pack loaded all 67 files using 2,956,962 bytes. Playback from a physical microSD card remains unverified.
- [x] Arduino Maker Workshop compiled `atc-jc4827w543` and verified the upload hash on COM8. The build used 1,012,604 bytes of flash (77% of the application partition) and 52,760 bytes of static RAM (16%).
- [x] COM8 identified Loop 5, the 480 × 272 NV3041A, GT911 touch and all 67 embedded clips. The Crossing advisory began with 21.450 seconds remaining. The tower interrupted WJA217 with 9.982 seconds left and the pilot resumed afterward. The radar ran at 30.0 FPS during the crossing, with 287,792 bytes of free heap and 7,862,396 bytes of free PSRAM.
- [x] Charles heard the tower warning and confirmed the alert cleared on the touchscreen. A second capture showed ACA452 changing from 090° to a requested 175° and the conflict clearing. The updated frame took 39.1 ms. A subsequent early launch triggered a runway warning for JBU624 and UAL385, 11 seconds apart.
- [x] During the muted COM8 test, POE348 took off early. The 11-second gap warning cleared when JBU624 accepted the extended hold. The count of audio blocks with nonzero samples stayed at 585 throughout the muted interval, including UAL385's low-fuel call. The capture showed UAL385 touching down while JBU624 was still circling. Runway drill frame rates were 29.9–30.3 FPS. The takeoff and hold updates took 49.9 ms and 43.2 ms.
- [x] Charles confirmed that the red **11s gap** warning appeared and cleared silently on the board after **Hold JBU624**.

### Loop 6 — First playable shift

- [x] Implement the three-minute scenario below and score completed flights, delays and conflicts.
- [x] Show an end-of-shift summary with the most consequential decision and a one-tap replay.
- [x] Playtest the scored shift with Charles on the board and record his gameplay feedback.
- [ ] Confirm the difficulty and warning clarity, check that the report explains a mistake and try Replay on the touchscreen.
- [x] Measure frame rate during a scored shift. See the Lake Haven day capture under Loop 8.

**Done when** the reference replay passes and a new player can understand a mistake and try another strategy.

#### Loop 6 results from 19 December 2026

- [x] **Drills → Play shift** starts [a seven-flight challenge](README.md#play-a-three-minute-shift) on runway 07. Pilot calls, aircraft motion, clearance buttons, runway occupancy and scoring share one three-minute clock. A flight becomes complete on leaving the runway.
- [x] The first desktop playthrough allowed every order by 1:40. To keep the workload spread out, UAL385 now requests landing clearance with its low-fuel call at 1:15. Queue opens 30 seconds before each planned departure. A booked flight checks the runway again before launching.
- [x] Completed flights earn 100 points each. Delay costs one point per second, rounded up, with five seconds of grace for departures. A forced go-around or missed clearance costs 50 points. Warnings alone carry no penalty. The report highlights the costliest decision and offers **Replay** and **Practice**.
- [x] At 15, 30 and 60 FPS, both direct and queued departure replays matched all seven reference runway times, scored 700 and cleared runway 07 at 2:44 with zero conflicts. An early POE348 launch forced JBU624 to circle and left an 11-second gap. The recovery replay completed all seven flights by 2:51 with 100 seconds of delay and one conflict, scoring 550.
- [x] Desktop tests covered all seven aircraft on screen, the exact cutoff for protecting the low-fuel arrival, a cancelled booking, unattended shifts, 256 randomized runs and repeated touch replays through the report. Partial updates matched full frames after fixing off-second runway countdowns. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] Arduino Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8. The upload hash matched. Flash usage was 1,028,840 bytes (78% of the application partition). Static RAM usage was 55,152 bytes (16%).
- [x] A 25-second COM8 capture confirmed Loop 6, the NV3041A display, GT911 touch controller and all 67 embedded audio clips. In practice mode the radar ran at 30.0–30.1 FPS, with 285,400 bytes of free heap and 7,862,396 bytes of free PSRAM. Shift performance and replay on the physical screen are pending.

### Loop 7 — Weather, emergencies and advanced graphics

- [x] **7A — Weather radar.** Add moving simulation-driven storms, an intensity legend, visibility control and a 30-second weather preview to practice, both drills and the scored shift. Keep the original flight timings and scoring.
- [x] **7B — Diversions.** Add weather avoidance, terrain restrictions and different aircraft performance. Let the player steer an arrival around a storm and rejoin the approach.
- [x] **7C — Emergencies.** Add Mayday calls, priority landings and temporary runway closures.
- [x] Check label visibility with weather and active conflicts in the desktop renderer. Measure on-board frame rate with live weather and a low-fuel warning.
- [ ] Confirm the WX controls, warning readability and frame rate during a conflict drill or scored shift on the physical board.

**Done when** the player can divert a flight around weather while managing a priority arrival.

#### Loop 7A results from 19 December 2026

- [x] Three simulated storm cells drift west-northwest. A small grid of intensity samples changes with the scenario clock. The renderer updates storm regions in turn and draws aircraft, routes and alerts on top. The forecast shows only future weather and leaves aircraft running in real time.
- [x] Desktop tests confirmed that the 30-second preview matches future weather, visibility persists through replay and controls do not issue unintended clearances. Partial frames matched complete redraws, including during conflict warnings. Reference shifts still scored 700 and the recovery still scored 550. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] Arduino Maker Workshop built and uploaded `atc-jc4827w543` on COM8. The upload hash matched. The build used 1,033,744 bytes of flash (78% of the application partition) and 66,280 bytes of static RAM (20%).
- [x] COM8 confirmed Loop 7A, GT911 touch and all 67 audio clips. During a 60-second capture in practice with weather on, all reporting windows measured 30.0 FPS. Average draw and transfer times ranged from 15.4 to 17.2 ms. The longest frame was 29.5 ms. Free heap stayed at 274,056 bytes and free PSRAM at 7,862,396 bytes.
- [x] A second COM8 capture covered ACA452's low-fuel alert with WX live. The alert window averaged 30.0 FPS and 16.6 ms per draw and transfer, with a peak of 44.1 ms. Free heap and PSRAM stayed unchanged. Neither capture included a WX tap or a flight conflict.

#### Loop 7A.1 follow-up from 19 December 2026

- [x] Keep the storm intensity consistent across runway 07 in live and forecast views. Retain runway lights, flight symbols and warnings above the weather. The desktop contrast check covers the storm core over the runway at 60 seconds.
- [x] Carry each callsign's position between frames in practice, both drills and the scored shift. Slide labels aside before they overlap, use the displayed boxes for taps and reset their history when traffic changes. A label may still need to change sides when space runs out.
- [x] In 30 FPS desktop replays of practice, Crossing, Runway and the reference shift, moves over 24 pixels fell from 251 to zero. The regression suite also checks practice with ACA452 selected, repeated draws at the same instant, tap targets, warning clearance and full versus partial redraws. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] A separate desktop stress run covered 60 randomized shifts and 30 practice sessions (486,000 frames). No labels overlapped, obscured a flight or alert, left the map or changed on a repeated redraw. Isolated moves over 24 pixels still occurred, but none repeated on the same flight within half a second while the aircraft was moving less than two pixels per frame.
- [x] Arduino Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8 and verified the flash hash. Loop 7A.1 used 1,034,360 bytes of flash (78% of the application partition) and 66,392 bytes of static RAM (20%).
- [x] A 60-second COM8 capture confirmed Loop 7A.1, GT911 touch and all 67 audio clips. Live weather in practice ran at 30.0–30.1 FPS. Drawing and transfer averaged 15.4–17.4 ms per frame, peaking at 31.2 ms. Free heap and PSRAM held at 273,944 and 7,862,396 bytes respectively.
- [x] The player gave positive feedback on the revised storm rendering and label motion.
- [ ] Capture the frame rate on COM8 during Drills → Crossing. Tap the centre of the traffic banner, then +30s WX. Check warning readability as ACA452 and AFR831 cross paths and the storm moves over runway 07.

#### Loop 7B results from 19 December 2026

- [x] Add [Drills → Divert](README.md#divert-an-arrival-around-a-storm). Turn ACA452 toward BAY with a drag or one assisted heading, then rejoin runway 07 within 90 seconds. Completion requires landing and vacating the runway. Players can retry or return to practice.
- [x] Use the live radar samples to detect orange and red storm cores, including with the display hidden or showing the forecast. Check the ridge below 3,000 ft and airborne separation every 25 ms. The heading preview checks 20 seconds ahead and Rejoin checks the full curved final and runway availability.
- [x] Give ACA452 and AFR831 different turn, climb and acceleration rates in this drill. Keep the existing practice and shift dynamics. The original reference shift and recovery still score 700 and 550.
- [x] Desktop tests passed for manual and assisted routes at 15, 30 and 60 FPS, loss of separation, the ridge floor, blocked rejoin during takeoff, timeout, replay and partial redraws. Flying straight east enters the storm at 16.825 s. A late turn at 14 s also clips the storm and now shows a warning on the preview. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] Arduino Maker Workshop verified a fresh build of `atc-jc4827w543` and uploaded it to COM8. The flash hash matched. Loop 7B used 1,040,100 bytes of flash (79% of the application partition) and 67,304 bytes of static RAM (20%).
- [x] A 60-second COM8 capture confirmed Loop 7B, the GT911 touch controller and 67 of 67 audio clips. Practice with live weather held 30.0 FPS. Draw and transfer averaged 15.4–17.5 ms with a peak of 31.3 ms. Free heap stayed at 273,032 bytes and free PSRAM at 7,862,396 bytes.
- [ ] Confirm the live frame rate during Divert on COM8. The first capture covered practice only.
- [x] Charles confirmed the Divert playtest worked on the JC4827W543. ACA452 reached BAY, rejoined runway 07 and completed the landing.

#### Loop 7C results from 19 December 2026

- [x] Add a dedicated [Mayday drill](README.md#handle-a-mayday) with three fixed flight controls. Divert ACA452 via BAY early. Hold WJA217 short before clearing AFR831, with both commands due before 0:16. Leave the shift schedule and earlier drills intact.
- [x] AFR831 touches down at 0:18. After rollout, runway 07 closes from 0:34 until 0:46. An inspection vehicle traverses the runway between yellow crosses. Both departure and arrival clearances are blocked during inspection.
- [x] Slow the front to half speed in this exercise. The weather forecast, hazards and flight previews use the same clock. Offer a 25-second hold after BAY only when the complete orbit is clear. Once the runway reopens, the player can rejoin or give WJA217 a departure slot first.
- [x] Add three speech clips for the Mayday, priority request and landing readback. The embedded bank and optional HD pack both contain 70 clips. Desktop checks covered priority, interruption, replay and muted captions.
- [x] Desktop tests covered the 15.999 s clearance and 16 s failure boundary, live and hidden storms, forecast timing, holding choices, closed runway interlocks, reopening, inspection animation, label motion, partial screen updates, retry and both landings. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] Arduino Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8 with a matching flash hash. Loop 7C used 1,077,376 bytes of flash (82% of the application partition) and 67,352 bytes of static RAM (20%).
- [x] A 60-second COM8 capture confirmed all 70 embedded clips, the Mayday call, the hold and landing commands, and AFR831's rollout. The radar ran at 27–29 FPS on final and 29.8 FPS during rollout. Free heap and PSRAM remained steady at 272,984 and 7,862,396 bytes. Without a turn, ACA452 entered the storm at 0:21.9.
- [x] Charles confirmed the full rescue on the JC4827W543, including the audible Mayday, the 12-second inspection closure and **Emergency resolved** after ACA452 rejoined runway 07.

### Loop 8 — Menus, progression and high scores

- [x] Offer Port Alder and Lake Haven, each with a distinct day and night timetable. Retain the original Port Alder day shift and keep free play and drills accessible from Home.
- [x] Add career ranks and per-shift high scores. Store best scores, total shifts and the last completed shift in one versioned Preferences/NVS entry. Read back each completed save. No writes during browsing, abandoned shifts or replay.
- [x] Record accepted shift orders with timestamps in RAM. Recreate the shift from the report with pause, speed and exit controls.
- [x] Explore an airport editor after playtesting. The editor is scheduled for Loop 11.

**Done when** players can select a shift, complete it and recover their progress and high scores after restarting the board.

#### Loop 8 results from 19 December 2026

- [x] Day and night maps use a cached background. Port Alder day matches the original pixels. Lake Haven adds a different coastline, terminal and road network. Both airports retain runway 07 and the existing pilot voices.
- [x] On desktop, each timetable scored 700 with both queued and direct departures at 15, 30 and 60 FPS. Perfect runs cleared the runway at 2:44, 2:42, 2:48 and 2:53 respectively in Port Alder day, Port Alder night, Lake Haven day and Lake Haven night.
- [x] A full Lake Haven night touchscreen simulation earned three stars. Repeated playback and a lower-scoring retry kept the best score. A further 64 randomized replays reproduced positions and scores. Menu transitions, partial redraws, save round trips and invalid records passed, including AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Arduino Maker Workshop compiled and uploaded `atc-jc4827w543` on COM8. The upload hash matched. Maker Workshop reported 1,103,800 bytes of flash (84% of the application partition) and 67,824 bytes of static RAM (20%).
- [x] The first 60-second COM8 capture showed Home, selection of Lake Haven day, WJA217 queuing and a late ACA452 clearance after the first forced hold. The first 30 seconds of the shift ran at 29.6–30.3 FPS with live weather. Draw and transfer averaged 14.4–23.5 ms per window, with a peak of 47.8 ms. Returning Home early left the records empty.
- [x] COM8 startup confirmed Loop 8, GT911 touch, all 70 embedded clips and I2S audio. A simulated Preferences test exercised a 28-byte save, a lower-scoring retry, restoration, missing and truncated records and storage errors.
- [x] Charles completed Port Alder day on the board and confirmed the report and replay worked. A subsequent Maker Workshop reset and capture on COM8 restored exactly one completed shift, a 300-point best, one star and the Trainee rank. Home showed Port Alder day selected. The other three shifts remained unplayed.

#### Radio follow-up from 19 December 2026

- [x] Replace the abrupt noise at microphone keying and release with filtered receiver hiss. Fade both edges to silence. Retain the original 55 ms opening and 95 ms closing times for both voice packs.
- [x] The desktop comparison of the ACA452 and WJA217 requests found identical speech samples and timing. The largest sample steps in the four noise bursts fell by 91–93%. Boundary tests passed at all five volume settings, along with the full desktop suite and both sanitizers.
- [x] Arduino Maker Workshop built and uploaded `atc-jc4827w543` to COM8. The flash hash matched. The build used 1,103,980 bytes of flash (84% of the application partition) and 67,832 bytes of static RAM (20%).
- [x] Charles confirmed that the microphone transitions sound natural through the board speaker. COM8 logged ACA452, WJA217 and AFR831 in Practice at volume 3, with 29.7–30.0 FPS and all 70 embedded clips available. The saved 300-point best and one star survived the upload.

#### Airport operations follow-up from 19 December 2026

- [x] Keep Port Alder's runway 07, day and night maps, aircraft procedures, radio calls and scoring. Practice and all existing drills remain at Port Alder.
- [x] Give Lake Haven a southeast runway 12, a mountain ridge and a single final approach through PASS. Align the approach guides, landing and takeoff paths, taxi positions, runway lights, warning markers and aircraft labels with the new runway.
- [x] Block new holds after PASS and conflicting departures on short final. Keep a missed approach available when a pilot cannot land. Let players see the reason on disabled controls.
- [x] Use the live radar sample at PASS to pause new landing clearances from 0:19.890 to 0:31.590. Lake Haven night has a second closure from 1:54.790 to 2:08.440. Show an amber countdown even when WX is hidden or set to forecast. Preserve the same events on retry and replay.
- [x] Add five Lake Haven radio calls with matching captions. All 75 clips fit in flash. The optional 24 kHz pack uses 3,658,138 bytes, within the revised 4 MiB PSRAM budget. Older cards fall back to the new embedded calls.
- [x] Desktop tests covered the pass boundary, holding patterns, runway alignment, storm closures and reopening, label clearance, muted controls and replay. All four schedules still earned 700 points with direct or queued launches at 15, 30 and 60 simulated FPS. AddressSanitizer and UndefinedBehaviorSanitizer passed.
- [x] A separate desktop stress test covered 172,800 frames from 32 Lake Haven sessions. No labels overlapped other labels or the PASS badge. Occasional shifts larger than 24 pixels occurred, with no repeat on the same flight within half a second.
- [x] Arduino Maker Workshop built and uploaded `atc-jc4827w543` to COM8. The flash hash matched. The build used 1,194,132 bytes of flash (91% of the application partition) and 67,952 bytes of static RAM (20%).
- [x] The 60-second COM8 capture confirmed all 75 clips and the saved Port Alder best of 300 points. In Lake Haven night, WJA217 queued at 0:02.311. ACA452's late clearance at 0:13.585 followed a missed approach. The pass countdown fell from 11 seconds to zero and JBU624 received clearance at 0:35.940. The radar ran at 29.6–30.3 FPS. Peak draw and transfer time was 53.3 ms.
- [x] Charles confirmed the southeast approach, audible “runway one two” calls and the landing control unlocking after the first storm on the JC4827W543. The second night closure and complete 700-point runs were verified on desktop.

#### Distinct pilot voices

- [x] Assign each of the nine callsigns its own Kokoro voice for first contact, clearances, digits and readbacks. Keep the original three Practice pilots, AFR831's emergency calls and Kore's two tower alerts. The [voice list](README.md#listen-to-the-pilots) follows the desktop audio demo.
- [x] Embed 210 mono WAVs (1,676,749 bytes) and regenerate the optional 12 kHz, 16-bit microSD pack (5,011,666 bytes of the 5 MiB budget). The six new callsign filenames prevent older cards from mixing voices within one transmission.
- [x] Run the desktop suite, AddressSanitizer and UndefinedBehaviorSanitizer. A separate desktop mixer check compared 344 transmissions including replays in each format. All 210 speech clips matched the expected samples in each run. The simulated card loader accepted all 210 new files, used 69 compatible files from the older 75-clip archive and retained embedded audio for missing or invalid files.
- [x] Set `atc-jc4827w543` to Huge APP (3 MiB) on 4 MB flash with OPI PSRAM. The saved-score NVS partition remains at 0x9000 with size 0x5000. The new layout removes the second OTA slot and moves SPIFFS.
- [x] Clean-build `atc-jc4827w543` with Arduino Maker Workshop. The firmware uses 2,281,824 of 3,145,728 application bytes and 76,976 bytes of static RAM.
- [ ] Check all 210 embedded clips at boot, different voices in Practice and shifts, both runway numbers, emergency priority, speaker clarity and saved career scores on the board.
- [ ] Verify all 210 optional replacements and available PSRAM with the new physical microSD pack.

### Tower Control 1.0.0

- [x] Identify the GT911 capacitive board in the release notes and installation guide.
- [ ] Verify a fresh installation and an upgrade on the JC4827W543 with the exact 1.0.0 release images.

### Tower Control 1.0.0-rc.2

- [x] Separate public hardware checks from developer benchmarks using two Maker Workshop profiles. Keep the release profile as the default.
- [ ] Check touch targets, speaker and return to radar on the physical display with the release profile.

- [x] Add **About** beside **Career** on Home with the Workshop portrait, logo, short biography and full firmware version from `src/Version.h`.
- [x] Test opening during the intro, tapping inactive controls, idling without display transfers and returning to the same airport and shift. Match partial updates to the full desktop render.
- [x] Decode the QR code from the native 480 × 272 desktop render and confirm the exact destination `https://thelastoutpostworkshop.github.io/makertools/`.
- [x] Pass the full desktop suite with address and undefined-behavior sanitizers. Compile `atc-jc4827w543` in Arduino Maker Workshop. The app uses 2,338,584 of 3,145,728 bytes, an increase of 48,436 bytes over RC1. Static RAM stays at 77,136 bytes.
- [ ] Verify on the JC4827W543 that the portrait and version are clear, the QR code opens Maker Tools from a phone and Back returns to the selected shift.

### Tower Control 1.0.0-rc.1

- [x] Add **Learn** with four guided orders on the live Port Alder radar. Verify that only the highlighted order advances the lesson and that entering the scored game starts a fresh shift.
- [x] Pause the simulation and radio in the shift menu. Require confirmation before a restart or exit. A simulated 15-second pause in each scheduled shift left the clock at 0:00 with zero conflicts. Hide the diagnostics reset shortcut during shifts.
- [x] Load legacy records and alternate between two verified saves. A simulated failed read followed by a lower score left the original 700-point record intact. Test interrupted saves and independent volume and mute persistence.
- [x] Finish Crossing and Runway with elapsed time, an outcome, a tip and a retry. Check actual separation every 25 ms. Test the 40-second success and the unattended 21.450-second failure.
- [x] Run the complete desktop suite, AddressSanitizer and UndefinedBehaviorSanitizer. Exercise sound settings, the diagnostics guard, paused time and the low-memory fallback in a separate simulated board test.
- [x] Compile the release candidate with Arduino Maker Workshop profile `atc-jc4827w543`. The application uses 2,290,148 of 3,145,728 bytes with 855,580 bytes available. Static RAM use is 77,136 of 327,680 bytes. The profile keeps Huge APP and OPI PSRAM enabled.
- [ ] On the board, check startup, both voice banks, the tutorial, paused radio and discard confirmation.
- [ ] On the board, complete a fixed shift and a random shift. Check retries, replays, both drill results, touch response, frame rate and available memory.
- [ ] Power cycle the board and confirm the previous career, random bests, volume and mute survive.

### Loop 9 — Randomized solo shifts

Version 1.0 covers three-minute traffic at both airports. Test the traffic and scoring on the JC4827W543 before adding longer shifts.

- [x] Add **Random** to Home. Let players choose an airport and day or night, then generate a fresh timetable offline. Keep the four existing career shifts and their records intact.
- [ ] Offer **Rookie**, **Professional** and **Expert** difficulty. Increase traffic density and shorten decision windows as difficulty rises. Support **3, 5 and 10 minutes**.
- [x] Keep the generated timetable for **Restart**, **Retry** and **Watch replay**. Choose **Random** on Home to generate different traffic.
- [x] Check runway spacing, fuel deadlines and whether all flights can finish. For Lake Haven, allow time to clear arrivals around PASS closures. Replay a perfect route at 15, 30 and 60 simulated FPS. Keep the original seven-flight shift as a 700-point regression test.
- [x] Verify 1,024 generated schedules and 192 perfect runs with replay in the desktop suite. Keep a separate random best for each airport and time of day.
- [ ] Show the personal best for the chosen difficulty and duration on the report. Save these records locally in Preferences/NVS. Watching a replay leaves them unchanged.
- [ ] Test all nine difficulty and duration combinations on desktop. On the board, check a full ten-minute run, retry, replay, memory use and score recovery after restart.

**Done when** players can finish a randomized shift, retry the same traffic with a different strategy and recover their personal best after a restart.

### Loop 10 — Additional emergencies and dynamic weather

- [ ] Add new emergency scenarios with distinct pilot calls, captions and controller decisions. Start with a medical priority arrival and a runway obstruction.
- [ ] Let changing storms affect routes and runway availability during selected shifts. Show developing hazards in the forecast and give players time to react.
- [ ] Preserve weather and emergency timing on retry and replay. Check that a safe route exists and that warnings remain clear with the speaker muted.

**Done when** players can resolve an emergency while routing other traffic around a storm, then watch the same events in replay.

### Loop 11 — Airport editor and downloadable airports

- [ ] Build a desktop editor for coastlines, terminals, roads and night lighting around the two existing runway layouts. Preview day and night maps at 480 × 272.
- [ ] Export a shareable airport pack and load it from microSD. Validate the pack before activation and retain the built-in airports if a file is missing or damaged.
- [ ] Before supporting movable runways, check that approaches, aircraft tracks, conflict markers and spoken runway numbers follow the new layout.

**Done when** a viewer can download a custom airport, load it on the JC4827W543 and play a shift without recompiling the firmware.

### Loop 12 — Wi-Fi multiplayer for two controllers

- [ ] Connect two boards over local Wi-Fi. Give one player approach control and the other tower control, with an explicit handoff for each arrival.
- [ ] Keep flight positions, clearances, runway occupancy and the team score synchronized. Prevent conflicting orders and show who controls each flight.
- [ ] Test delayed messages, disconnection and reconnection during an active approach. Preserve offline single-player modes.

**Done when** two players can hand off flights, complete a shared shift and see the same final score on both boards.

### Loop 13 — Cinematic presentation and final polish

- [x] Open on the selected airport with a skippable 2.7-second theme and animated climb. Keep every control live, allow a tap on the plane to replay, and leave the skyline animated when the music ends.
- [x] Desktop tests passed for muted and full-volume playback, fading out at all 270 audio blocks, restarting the theme, idle animation, first-tap controls and partial redraws against full frames. The complete suite also passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8 using 1,199,360 bytes of flash (91%) and 72,368 bytes of static RAM (22%). A startup capture measured 2,717 ms and the expected 268 nonzero I2S probe readings. Drawing and sending frames averaged 7.1 ms and peaked at 8.8 ms in the first three seconds. Full menu changes between day and night took up to 91.9 ms. The 300-point Port Alder record was restored.
- [x] Charles confirmed clear music, a smooth climb and immediate Day or Night selection during a replay on the board.
- [x] The five-second recording trial on COM8 established the desired phrase and timing. Charles chose to keep only the melody and give it a new synthesized sound. Removed the recording, decoder and importer from the project.
- [x] Charles reported that the first four-note synth sounded different on the speaker. The revision adds a short E-flat pickup before B-flat, lowers the passing A by an octave and softens the attack. The melody timing also drives the logo and landing light. The ESP32 plays a single line with synthesized overtones and reverb.
- [x] The desktop render matched the smoother five-note preview sample for sample. Tests detected all five notes, checked every 10 ms skip point, mute, volume, replay, first-tap controls and animation wraparound. The full suite also passed under AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8 with 1,199,580 bytes of flash (91%) and 74,336 bytes of static RAM (22%). Startup took 5,018 ms for the melody and matched the 498 expected nonzero I2S probe readings. The 300-point Port Alder record and all 75 pilot and tower clips loaded.
- [x] Charles heard a missing low note at the start. Restore the opening B-flat with a 116.54 Hz bass component and audible 233.08 and 466.16 Hz harmonics. Bring in the F at 0.21 s and preserve the remaining phrase and five-second duration.
- [x] The desktop renderer matched the chosen preview sample for sample. Tests verified the bass component, both upper harmonics, all six notes, skipping, mute, replay and animation timing. The full suite passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Maker Workshop compiled and uploaded `atc-jc4827w543` to COM8 using 1,199,596 bytes of flash (91%) and 74,624 bytes of static RAM (22%). Startup playback finished in 5,019 ms, matching all 499 expected nonzero I2S readings. The saved 300-point score was intact.
- [ ] Confirm with Charles that the opening B-flat sounds right through the speaker.
- [ ] Smooth the transitions between screens and add an end-of-shift highlight using the recorded commands.
- [ ] Review typography, touch targets, day and night contrast, warning clarity and radio levels on the physical display and speaker.
- [ ] Recheck frame rate, memory and flash use on the busiest scenarios. Run the desktop regression suite and verify the release build with Arduino Maker Workshop profile `atc-jc4827w543`.

**Done when** a first-time player can start a shift, understand the report and replay a key decision, with responsive controls and clear audio throughout.

### Weather renderer comparison

- [x] Add [WX C++ and WX ASM](README.md#compare-c-and-assembly-weather-rendering) to diagnostics. Compare the same six scans before switching. Fall back to C++ if the images differ or scratch memory is unavailable.
- [x] Compare full and clipped overlays on desktop across all four timetables. Test the timer, failed comparisons and low-memory handling. A separate simulated touchscreen check switched both ways and resumed the paused exercise.
- [x] Verify the compiled ESP32-S3 pair routine in an Xtensa emulator. The output matched the C++ arithmetic for 20,000 test rows covering 1,498,920 pixels. This checks correctness only.
- [x] Compile with Arduino Maker Workshop profile `atc-jc4827w543`. The build used 1,201,924 bytes of flash (91% of the application partition) and 74,640 bytes of static RAM (22%).
- [x] Uploaded `atc-jc4827w543` to the ESP32-S3 on COM8 on 21 December 2026. The flash hash verified. Serial output confirmed both renderer selections. All four `[wx-bench]` comparisons matched pixel for pixel.
- [x] Measured 24 timed full weather scans per renderer. Across the four six-scan batches, C++ averaged 6.737 ms and the hybrid averaged 2.962 ms (56.0% less time). The timer excludes map copies, pixel checks and display transfer.
- [x] Compared the same opening sequences with live weather and no orders. Mayday covers the first five reporting windows (about 15 seconds) per renderer, ending before the drill stopped. Lake Haven night covers the first two windows (6 seconds) per renderer.

| Scenario | Renderer | Mean FPS | Paint (ms) | Send (ms) | Draw + send (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Mayday | C++ | 27.36 | 17.83 | 14.25 | 32.08 | 52.3 |
| Mayday | Hybrid | 29.04 | 15.38 | 14.11 | 29.50 | 55.0 |
| Lake Haven night | C++ | 29.80 | 9.34 | 9.78 | 19.10 | 44.4 |
| Lake Haven night | Hybrid | 29.80 | 8.52 | 9.78 | 18.30 | 42.4 |

The table averages three-second serial reports. Peak is the longest draw and transfer in those windows. Mayday gained 1.68 FPS on average, but the slowest frame still reached 55 ms. A separate hybrid window near 40 seconds in Lake Haven night dropped to 22 FPS with a 68 ms peak. There was no matching C++ window at that time.

### Graphics, text and display benchmarks

- [x] Add [independent benchmark controls](README.md#compare-graphics-text-and-display-transfers) for weather, RGB565 primitives, text and QSPI transfers.
- [x] Check clipping, font coverage, scaled text, changed tiles and packed display bytes in the desktop tests. Run the suite with address and undefined behaviour sanitizers.
- [x] Compare the compiled Xtensa routines against reference output in an emulator for 962 fills, 50,000 glyph rows and every even pixel count through a 480 × 16 strip.
- [x] On 21 December 2026, upload `e988ade` with profile `atc-jc4827w543` to the ESP32-S3 on COM8. The flash hash verified and the simulator started with 8 MiB PSRAM, GT911 touch and a 480 × 272 NV3041A panel at 32 MHz.
- [x] Check the physical display. The tester reported good colours and edges and no visual problems.
- [x] Record all four paired benchmarks. Every drawing comparison matched the reference pixels and redraw tiles. Every display comparison matched the expected high-byte-first RGB565 bytes.
- [x] Compare Mayday with only the display setting changed, then compare the baseline with all four optimizations enabled.
- [x] Enable ASM for weather, graphics and text and Packed for transfers before the first ESP32-S3 frame. Check the startup choices and independent fallbacks on desktop and compile `atc-jc4827w543`.
- [x] After a USB reset, verify the first radar report before opening diagnostics. It showed `renderer=ASM`, `gfx=ASM`, `text=ASM` and `tx=packed`.
- [ ] Confirm the same defaults after a full power cycle.
- [ ] Isolate the graphics and text settings in separate Mayday runs to measure their individual effect on live frame times.

**On-board benchmarks** averaged the reported six-pass batches after warm-up. Each row measures a different workload. The display test includes sending five tile runs over QSPI.

| Workload | Passes per path | Original (µs) | Optimized (µs) | Time saved |
| --- | ---: | ---: | ---: | ---: |
| Weather | 12 | 6,735.5 | 2,962.0 | 56.0% |
| Graphics | 12 | 6,112.0 | 5,730.0 | 6.3% |
| Text | 12 | 4,021.0 | 2,599.5 | 35.4% |
| Display | 24 | 4,452.0 | 2,870.8 | 35.5% |

**Mayday with live weather and no orders** used the first five three-second reports per run, excluding the stopped drill at 16 seconds. Two baseline runs gave identical averages. Peak shows the longest draw and transfer observed in each run.

| Settings | Mean FPS | Paint (ms) | Send (ms) | Draw + send (ms) | Peak (ms) |
| --- | ---: | ---: | ---: | ---: | ---: |
| All C++ with standard transfers | 26.96 | 18.42 | 14.26 | 32.66 | 52.6 / 60.7 |
| All C++ with packed transfers | 29.88 | 18.39 | 9.41 | 27.80 | 49.2 |
| Weather, graphics and text on ASM with packed transfers | 29.96 | 14.57 | 9.37 | 23.92 | 42.4 |

Packed transfers alone saved 4.86 ms per frame. Switching all four paths saved 8.74 ms (26.8%). The slowest optimized frame still exceeded the 33.3 ms budget at 30 FPS. Reconnecting COM8 sometimes restarted the board during testing. Check `renderer`, `gfx`, `text` and `tx` in the serial log for each run.

### Tile filtering and combined weather restoration

- [x] Compare each queued 16 × 16 tile against the last RGB565 pixels sent to the panel. Use an aligned 255 KiB PSRAM buffer with a fallback to all queued tiles. Refresh the full panel at startup and after diagnostics.
- [x] Add [Frame updates](README.md#compare-frame-updates) with **Send all**, **Smart C++** and **Smart ASM**, plus **Separate** and **Combined** map restoration. Default to Smart ASM and Combined on the ESP32-S3.
- [x] Check the selected `atc-jc4827w543` profile for `PSRAM=opi`. The previous board startup reported 8 MiB of PSRAM.
- [x] Verify desktop redraws, single-pixel differences, clipped weather, overlapping storms, hidden weather and low-memory fallback. Exercise the menu and resume path on a simulated display. Run the desktop suite with address and undefined behaviour sanitizers.
- [x] Test the Xtensa objects from the Arduino build in an emulator. All 49,158 tile comparisons passed. Both weather routines matched the reference for 39,312 rows each.
- [x] Upload `84f0fbc` using `atc-jc4827w543` on COM8 on 21 December 2026. The flash hash verified. The board detected 8 MiB of PSRAM and the first radar report showed `tiles=ASM` and `restore=combined`. The tester reported no visual issues on returning from diagnostics.
- [x] Capture three sets of `[tile-bench]` and `[restore-bench]` results. Both smart modes selected the expected 11 of 54 tiles in every set. Combined restoration matched the reference pixels in all three sets.
- [x] Compare the default settings with each of Send all, Smart C++ and Separate in the same Mayday drill.

**COM8 benchmarks** averaged three batches of six timed passes per choice, after warm-up. Display tests used packed transfers. Map restoration used the ASM weather renderer.

| Workload | Mode | Mean time (ms) |
| --- | --- | ---: |
| Synthetic tile transfers | Send all | 3.153 |
| Synthetic tile transfers | Smart C++ | 2.403 |
| Synthetic tile transfers | Smart ASM | 2.175 |
| Map and weather | Separate | 11.112 |
| Map and weather | Combined | 10.158 |

**Mayday on the board** used live weather, ASM graphics and text, packed transfers and no orders. Each row covers one run with five three-second reports, ending before the 16-second timeout. Peak is the longest draw and transfer in the run. The tile counts sum all five reports.

| Tiles | Map and weather | Sent / queued | Mean FPS | Paint (ms) | Send (ms) | Draw + send (ms) | Peak (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Send all | Combined | 69,634 / 69,634 | 29.96 | 14.15 | 9.40 | 23.56 | 41.7 |
| Smart C++ | Combined | 13,077 / 68,941 | 29.94 | 14.26 | 5.82 | 20.10 | 33.8 |
| Smart ASM | Separate | 13,113 / 68,941 | 29.94 | 14.68 | 5.17 | 19.86 | 32.7 |
| Smart ASM | Combined | 13,204 / 69,402 | 29.96 | 14.27 | 5.19 | 19.44 | 32.0 |

With Combined selected, Smart ASM skipped 81.0% of queued tiles and reduced mean send time by 44.9% versus Send all and 11.0% versus Smart C++. With Smart ASM selected, Combined reduced mean paint time by 0.41 ms versus Separate. The peak draw and transfer stayed below 33.3 ms in both Smart ASM runs.

Desktop replays covered the first 15 seconds at 30 frames per second with no orders. The outgoing tile set matched a pixel-by-pixel comparison and the reconstructed display matched every frame. These counts measure transfer volume. The hardware timings above come from the separate COM8 runs.

| Desktop scenario | Queued tiles | Tiles sent | Skipped |
| --- | ---: | ---: | ---: |
| Mayday | 68,978 | 13,255 | 80.8% |
| Practice | 39,064 | 9,500 | 75.7% |
| Lake Haven night | 45,464 | 12,546 | 72.4% |

### JC4827W543R resistive touch

- [x] Keep the capacitive GT911 profile as the default. Add `atc-jc4827w543-resistive` with XPT2046_Touchscreen 1.4.0 and developer mode off. Share HSPI (SCK 12, MISO 13, MOSI 11) between the microSD slot (CS 10) and the panel (CS 38).
- [x] Add [four-point calibration](README.md#calibrate-resistive-touch) at reset. Store the result in the separate `tower-touch` NVS namespace. Keep the last valid mapping if a target is missed or times out.
- [x] Run the desktop suites in normal and developer modes. Cover eight axis orientations, invalid calibration, noisy taps, heading issue and cancellation, mute and volume.
- [x] Simulate calibration save and reload, failed writes and touch after a missing or unmounted SD card. A separate desktop test of 10,000 contacts on the five diagnostic targets stayed within 7.3 pixels with ±24 ADC counts of noise, one outlier and one dropout per hold. The diagnostic hit radius is 23 pixels.
- [x] Compile both production profiles through Arduino Maker Workshop and verify the profile banner and touch driver in each image. The R build used 2,337,828 bytes of flash and 77,448 bytes of static RAM. The C build used 2,331,232 bytes of flash and 77,024 bytes of static RAM.
- [ ] On a physical R board, check the default mapping, calibrate through reset and reboot. Verify all five diagnostic targets, heading drag and cancellation, and volume. Repeat with and without the optional microSD voice pack.

### Help and feedback

- [x] Add **Help & feedback** to About with the project QR code, firmware version and touchscreen model.
- [x] Test navigation, idle rendering and the selected shift on desktop, including simulated resistive taps.
- [x] Decode the Maker Tools and GitHub URLs from the two native 480 × 272 desktop frames.
- [x] Compile both production profiles and verify both QR patterns and the matching touchscreen model in each application binary.
- [ ] Scan both codes from each physical display with a phone and check access to the project as a visitor.

## First shift test case

These are starting values for gameplay tuning. One operation occupies the runway for 16 simulated seconds. A hold adds 25 seconds to an arrival. The low-fuel flight cannot hold.

| Flight | Event | Reference runway entry |
| --- | --- | --- |
| D1 | Ready at 0:00 | 0:00 |
| A1 | Arrives at 0:30 | 0:30 |
| A2 | Arrives at 1:02 | 1:02 |
| D2 | Ready at 0:50 | 1:20 |
| A3 | Reports low fuel at 1:15, arrives at 1:38 | 1:38 |
| A4 | Arrives at 2:10 | 2:10 |
| D3 | Ready at 1:40 | 2:28 |

The first decision comes at 0:50. Launching D2 immediately occupies the runway until 1:06, forcing A2 to circle. Its new arrival at 1:27 leaves only 11 seconds before the low-fuel flight. Waiting to launch D2 leaves room for both arrivals.

Replay the reference schedule at 15, 30 and 60 simulated render frames per second. Expect seven completed flights, zero conflicts and the runway clear at 2:44 in every run. Also test the early departure and confirm the game warns the player before a conflict.

## Hardware iteration procedure

1. Implement one visible change or simulation rule. Run the relevant desktop tests.
2. Confirm the connected sketch and the requested [build profile](README.md#developer-mode) with Arduino Maker Workshop MCP. Use `atc-jc4827w543` for the C board, `atc-jc4827w543-resistive` for the R board or `atc-jc4827w543-dev` for capacitive benchmarks.
3. Pass the same explicit profile to `compile_sketch` and any authorized `upload_sketch`. Before uploading, confirm the current build succeeded and discover the local port with `list_ports`. Uploading replaces the installed firmware.
4. Capture serial diagnostics at the configured baud rate. Check startup, memory, frame times, touch events and scenario results. A serial capture can reset the board.
5. Verify physical readability, touch feel and speaker quality with Charles. Record what passed, what failed and what remains untested.
6. Fix the smallest reproducible problem and repeat. Mark milestones complete as their checks pass.

Developer mode should support an automatic demo, fixed scenarios, accelerated simulation and a toggleable diagnostics overlay. Keep these features out of normal play.

## Proposed source layout

Keep the main `JC4827W543_air_traffic_control_simulator.ino` small. Add folders as needed.

| Location | Responsibility |
| --- | --- |
| `config.h`, `sketch.yaml` | Board configuration, build profile and library versions |
| `src/hardware/`, `src/audio/` | Display, touch, storage and speaker drivers |
| `src/simulation/` | Portable aircraft, airport, time and runway rules |
| `src/graphics/`, `src/input/` | Radar drawing, gestures and command bar |
| `src/gameplay/`, `src/diagnostics/` | Scenarios, scoring, replays and instrumentation |
| `tests/` | Desktop simulation and replay tests |
| `assets/`, `SD Content/` | Embedded assets and optional voice packs, airports and scenarios |

## YouTube series

Each episode should finish with a demonstration viewers can reproduce on their own board.

1. Build a working ESP32 airport radar.
2. Make aircraft turn, climb and descend.
3. Direct traffic with a fingertip.
4. Give pilots a voice through the speaker.
5. Play a complete three-minute shift.
6. Play a randomized rush-hour shift and retry it with a different strategy.
