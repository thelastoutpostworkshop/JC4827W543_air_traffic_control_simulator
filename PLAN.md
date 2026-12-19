# JC4827W543 Air Traffic Control Simulator

Build an original touchscreen game about managing arrivals and departures on a shared runway. Capture the tension of a Commodore 64 air traffic control shift with a readable radar, responsive controls and pilots who talk back through the connected speaker.

**Next milestone** — Show a working radar on the board. Start with a 480 × 272 layout, then develop the hardware checks and radar together. The first playable release is a three-minute shift at a fictional regional airport.

## Design direction

Start with a green phosphor sweep and fading radar trails, paired with crisp labels and large touch targets. Compare a vintage display and a modern controller display at actual size if legibility needs work.

- Use landscape orientation. Try a 480 × 220 radar above a 52-pixel command bar.
- Tap a flight label to select it. Drag to preview a new heading and release to apply it.
- Show only the commands available to the selected flight. Keep the runway status and next arrival visible while issuing commands.
- Pair urgent radio calls with visible alerts. The game should remain playable with sound muted.

## Development milestones

### 1. Bring up the board

- [ ] Create the matching Arduino sketch and connect it to Arduino Maker Workshop in VS Code.
- [ ] Use the existing JC4827W543 AVI player and audio animation projects as references for display, touch and I2S wiring. Verify the touch controller, flash and PSRAM on this board.
- [ ] Save a reproducible ESP32-S3 build profile in `sketch.yaml`. Start with Arduino_GFX and use TAMC_GT911 if the capacitive controller is confirmed.
- [ ] Draw a test pattern, check taps in all four corners and the centre, and play a quiet speaker test. Report memory, frame rate and touch coordinates over serial.

**Done when** the board boots reliably, the image and touch coordinates agree, and the speaker plays a clean sound.

### 2. Build the radar

- [ ] Draw one airport, runway, approach corridors, range rings, compass marks and clock.
- [ ] Animate the sweep, a few moving aircraft, fading histories and callsign, altitude and speed labels.
- [ ] Test an RGB565 framebuffer in PSRAM. Measure frame time and free memory with several aircraft on screen. Target 30 FPS and record the measured result.

**Done when** flights can be followed without flicker or obscured labels on the actual display.

### 3. Simulate traffic

- [ ] Keep aircraft movement, flight states, fuel, route assignments, separation checks and runway occupancy in portable C++.
- [ ] Use a fixed simulation step independent of rendering and audio. Model gradual turns, climbs, descents and speed changes.
- [ ] Add repeatable traffic schedules and desktop tests for holding, landing, departure and conflicting clearances.

**Done when** the same timed commands produce the same flight outcomes at different rendering rates.

### 4. Put the player in control

- [ ] Implement flight selection, heading preview, target altitude and speed controls.
- [ ] Add Hold, Land, Take off and Wait. Show why an unavailable command cannot be issued.
- [ ] Test closely spaced aircraft, accidental taps and one-handed play on the board.

**Done when** a player can sequence an arrival and a departure without losing sight of either aircraft.

### 5. Give pilots a voice

- [ ] Start with short embedded WAV clips for pilot requests, acknowledgements and one low-fuel call.
- [ ] Queue I2S playback without blocking touch or simulation updates. Give urgent calls priority and provide volume and mute controls.
- [ ] Expand to callsign fragments, different voices, radio clicks and optional microSD voice packs.

**Done when** the player can change a heading during a radio call, and the selected flight and spoken response agree.

### 6. Make the first shift playable

- [ ] Implement the three-minute scenario below, plus scoring for completed flights, delays and conflicts.
- [ ] Show an end-of-shift summary with the most consequential decision and a one-tap replay.
- [ ] Playtest the difficulty, tune the timings and save the best score using Preferences/NVS.

**Done when** the reference replay passes and a new player can understand a mistake and try another strategy.

### 7. Expand after playtesting

- [ ] Add weather, terrain, restricted areas, different aircraft speeds and emergency situations.
- [ ] Introduce additional airports, night shifts and career progression.
- [ ] Use recorded commands for instant replay. Explore an airport editor and shareable daily challenges.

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

## Development loop

1. Implement one visible change or simulation rule. Run the relevant desktop tests.
2. Use Arduino Maker Workshop MCP to discover the connected sketch, inspect the active profile and discover the local serial port. Recheck after a reconnect.
3. Compile through MCP. For hardware iterations, upload only a successful current build for that sketch and profile to the confirmed board. Uploading replaces the installed firmware.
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
6. Challenge subscribers to beat the same rush-hour scenario.
