# Tower Control release notes

## 1.0.2

Open **About** on the Home screen and tap **Help & feedback**. The new QR code opens Tower Control on GitHub, where you can read the guide, report a problem or suggest an improvement.

The screen shows your firmware version and touchscreen model so you can include both in a report. The original QR code on About still opens Maker Tools. Going back keeps your selected airport and time of day.

Choose the JC4827W543C build for GT911 capacitive touch or the JC4827W543R build for XPT2046 resistive touch. The resistive controls have passed desktop simulation and still need testing on a physical R board.

## 1.0.1

Tower Control now includes separate firmware for the JC4827W543C with GT911 capacitive touch and the JC4827W543R with XPT2046 resistive touch. Check the C or R marking or the touch option on your order before installing.

On the R board, keep light pressure on an aircraft as you drag and lift to issue the heading. The touch filter smooths the drag and ignores a single missed reading. The optional microSD voice pack shares the touch bus.

If taps land off centre, hold the R screen while pressing and releasing Reset. Lift when Touch calibration appears, then press and release each of the four targets. The board saves the calibration separately from your scores and sound settings.

Resistive touch has passed simulated tests. Physical verification on the JC4827W543R is pending.

## 1.0.0

The original 1.0.0 package targets the JC4827W543C (IPS Capacitive touch).

Tower Control 1.0 brings a three-minute air traffic control shift to the JC4827W543. Guide seven flights through a single runway at Port Alder or Lake Haven, by day or at night.

- Start with **Learn** to make four runway decisions at your own pace.
- Choose **Random** for a new timetable. **Retry** keeps the same traffic and weather so you can try a different strategy.
- Practice crossings, runway conflicts, diversions and emergency landings with offline pilot voices and captions.
- Replay a shift and track your best scores in **Career**. Volume, mute and career records persist across restarts.
- Check the display, touch targets, speaker and available memory from Practice. Renderer benchmarks are available in the separate developer profile.

**Upgrading:** Back up any SPIFFS files before switching to the 3 MiB Huge APP layout. The four supplied images leave the NVS area for scores and sound settings untouched. See INSTALL.md in the firmware ZIP.

## 1.0.0-rc.2

- Open **About** from Home for the Workshop portrait, creator story and installed app version.
- Scan the QR code with a phone to open [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/).
- Keep the version shown on the board, in the boot log, in the desktop preview and in release filenames in sync.

## 1.0.0-rc.1

This candidate targets the ESP32-S3 JC4827W543 with GT911 touch. Physical board validation is pending.

- Learn four real runway decisions with the clock stopped between instructions.
- Play seven flights in three minutes at Port Alder and Lake Haven by day or night.
- Generate a fresh timetable with **Random**. Retry and replay keep the same flights, runway order and weather. Random bests are separate from career stars.
- Pause a scored shift from the upper right. Abandoning or restarting now requires confirmation. The clock, traffic and radio stop while the menu is open.
- Get an outcome, elapsed time and a practical tip after Crossing and Runway drills.
- Restore mute and volume before the opening music.
- Keep existing career records during upgrades. A failed read blocks later score writes for that session. Two alternating NVS records protect the previous verified save during an update.
- Show startup problems with touch or frame allocation on the display when available.
- Include ten offline voices and 210 built-in clips. Use the optional HD microSD pack from the source archive for higher-quality speech.
- Keep the accelerated ESP32-S3 rendering paths, Smart ASM tile detection and Combined weather blending enabled by default.

**Upgrade note** — The profile uses a 3 MiB Huge APP partition on 4 MB flash. Back up any SPIFFS files before changing layouts. See [installation and recovery](INSTALL.md).
