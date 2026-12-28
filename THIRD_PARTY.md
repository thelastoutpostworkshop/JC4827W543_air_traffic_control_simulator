# Tower Control credits and notices

The [MIT license](LICENSE) covers the original simulator code. The third-party components below retain their own licenses.

| Component | Use | Source and notices |
| --- | --- | --- |
| Arduino-ESP32 3.3.12 | ESP32-S3 core, USB, storage and I2S | [Espressif sources](https://github.com/espressif/arduino-esp32/tree/3.3.12) · [LGPL 2.1 or later](assets/LGPL-2.1.txt) |
| ESP-IDF | Platform libraries and boot support | [Espressif sources](https://github.com/espressif/esp-idf/tree/b774170ff46) · see individual component notices |
| GFX Library for Arduino 1.7.0 | NV3041A display | [Arduino_GFX](https://github.com/moononournation/Arduino_GFX) · [BSD notice](assets/GFX-LICENSE.txt) |
| TAMC_GT911 1.0.2 | Capacitive touch | [GT911](https://github.com/tamctec/gt911-arduino) · [Apache 2.0](assets/GT911-LICENSE.txt) |
| XPT2046_Touchscreen 1.4.0 | Resistive touch | [XPT2046](https://github.com/PaulStoffregen/XPT2046_Touchscreen/tree/v1.4) · [MIT notice](assets/XPT2046-LICENSE.txt) |
| DejaVu Sans | Rasterized glyphs in `Fonts.cpp` | [DejaVu fonts](https://dejavu-fonts.github.io/) · [font notice](assets/DejaVu-LICENSE.txt) |
| The Last Outpost Workshop | Creator portrait, mountain mark and adapted biography | [Workshop About page](https://thelastoutpostworkshop.github.io/about/) · [site notice](assets/Workshop-LICENSE.txt) |

The JC4827W543R pin assignments and initial landscape mapping follow [ChassaB’s board measurements](https://github.com/thelastoutpostworkshop/JC4827W543_AnimatedGIF/issues/5#issuecomment-4910543809). The input filter and calibration flow are adapted from the Workshop’s [Traffic Jam](https://github.com/thelastoutpostworkshop/JC4827W543-traffic-jam) project.

The About page uses the [Workshop portrait](https://thelastoutpostworkshop.github.io/portrait.png) and a QR code for [Maker Tools](https://thelastoutpostworkshop.github.io/makertools/). Help & feedback has a separate code for [Tower Control on GitHub](https://github.com/thelastoutpostworkshop/JC4827W543_air_traffic_control_simulator). The checked-in RGB565 and QR tables work offline. Regeneration with `python tools/make_about.py path/to/portrait.png` requires FFmpeg and OpenCV on the development computer.

The radio bank and optional microSD pack contain speech generated with [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). The model and runtime are used for asset generation only.

The [Tower Control source repository](https://github.com/thelastoutpostworkshop/JC4827W543_air_traffic_control_simulator) contains the simulator, generated assets, tests and build profiles. See [INSTALL.md](INSTALL.md) to rebuild and relink with the platform and libraries.
