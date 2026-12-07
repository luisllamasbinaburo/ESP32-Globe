# ESP32-Globe

A glowing, rotating Earth for the M5StickC Plus.

<p align="center">
  <img src="docs/images/demo.gif" width="326" alt="Simulated M5StickC Plus showing a full rotation of the Earth">
</p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![Sketch license](https://img.shields.io/badge/sketch-Apache--2.0-green)

A pocket globe drawn as a point cloud of real coastlines, with a lit ocean, a
blue atmosphere and twinkling stars. Fully offline: no Wi-Fi, no extra hardware.

## Features

- 6,627 surface points from Natural Earth data, 23.4° axial tilt.
- One full turn every 24 s, independent of the frame rate.
- Two modes: luminous points or coastlines with a graticule.
- Three palettes: Phosphor, Ice Blue and Golden Hour.
- Desktop simulator that runs the real sketch and generates these images.

<p align="center">
  <img src="docs/images/palettes.png" width="780" alt="Phosphor, Ice Blue and Golden Hour palettes">
</p>

<p align="center">
  <img src="docs/images/lines.gif" width="326" alt="Earth rotating in coastline mode">
</p>

Images are simulator output, not photos.

## How it works

`tools/generate_earth.py` samples a Fibonacci sphere, tests each point against
Natural Earth's land polygons and stores the result as quantized XYZ vertices
in flash (`Globe/EarthData.h`). Coastlines and a 30° graticule become 3D
polylines (`Globe/EarthLines.h`).

Each frame, the ESP32 rotates the vertices, tilts the axis, drops the far
hemisphere and projects the rest orthographically, shading by a fixed light.
Line segments that cross the edge are clipped there.

The space, ocean and atmosphere never change, so they are rendered once into a
second sprite and copied into the frame with `memcpy`. Per frame only the stars
and the visible points or lines are drawn. Both 135 × 240 RGB565 sprites take
about 127 KiB of RAM; without that memory the background is redrawn every frame.

## Hardware

| Device | Verification |
| --- | --- |
| M5StickC Plus | 🟡 Compiles; not tested on hardware |

## Controls

| Button | Action |
| --- | --- |
| A | Pause / resume |
| B click | Points ↔ coastlines |
| B hold | Next palette |

## Getting started — Arduino IDE

1. Add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` in **Preferences → Additional Boards Manager URLs**.
2. Install **esp32 by Espressif Systems** (tested with **4.0.0**).
3. Install **M5Unified 0.3.1** and **M5GFX 0.3.1** from the Library Manager.
4. Open [`Globe/Globe.ino`](Globe/Globe.ino), select **Tools → Board → esp32 → M5StickCPlus** and upload.

```sh
arduino-cli compile --fqbn esp32:esp32:m5stack_stickc_plus Globe
```

## Configuration

[`Globe/Config.h`](Globe/Config.h):

| Setting | Default | Meaning |
| --- | --- | --- |
| `DISPLAY_ROTATION` | `0` | Screen orientation |
| `BRIGHTNESS` | `180` | Backlight, 0–255 |
| `FRAME_MS` | `40` | Minimum time between frames |
| `PALETTE_HOLD_MS` | `600` | B hold time to change palette |
| `ROTATION_SECONDS` | `24.0` | Seconds per turn |
| `AXIAL_TILT_DEG` | `23.4` | Axis tilt |
| `INITIAL_LONGITUDE_DEG` | `15.0` | Longitude facing the viewer at start |
| `STAR_COUNT` | `90` | Star candidates (those near the globe are skipped) |

## Desktop simulator

Needs CMake 3.16+ and a C++17 compiler; ImageMagick is optional.

```powershell
./tools/simulator/make_images.ps1
```

It also checks the buttons and `millis()` rollover. Details in its
[README](tools/simulator/README.md). To rebuild the geographic data:
`python tools/generate_earth.py` ([data sources](tools/data/README.md)).

## License

Sketch and generator: [Apache-2.0](LICENSE). Simulator:
[AGPL-3.0](tools/simulator/LICENSE). Natural Earth data is public domain. See
[third-party notices](THIRD_PARTY_NOTICES.md).

Made by [Luis Llamas](https://www.luisllamas.es).
