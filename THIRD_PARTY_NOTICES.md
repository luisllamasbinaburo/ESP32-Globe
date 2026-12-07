# Third-party notices

## Natural Earth

The geographic data and generated point cloud derive from Natural Earth,
which is in the public domain. Made with Natural Earth.
See [source details](tools/data/README.md).

## Desktop simulation helpers

`tools/simulator/GifWriter.h`, `fake/Arduino.h`, `fake/M5Unified.h` and the
device-frame and PNG-writing helpers in `main.cpp` are reused or adapted from
Luis Llamas's ESP32-BrickBreaker project. These helpers and the combined desktop
simulator are distributed under AGPL-3.0; see [the simulator license](tools/simulator/LICENSE).
The Arduino sketch and geographic generator are Apache-2.0; see [LICENSE](LICENSE).

`tools/simulator/fake/glcdfont.h` contains Adafruit's classic font and retains
its BSD license notice, copyright (c) 2012 Adafruit Industries.

## Runtime dependencies

M5Unified and M5GFX are installed separately using the Arduino Library Manager;
their source code is not vendored here. Their own license notices apply.
