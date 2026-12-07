# ESP32-Globe

A luminous, rotating Earth for M5StickC Plus, with point-cloud and coastline modes.

<p align="center">
  <img src="docs/images/demo.gif" width="326" alt="Simulated M5StickC Plus showing a complete rotation of the Earth">
</p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![Sketch license](https://img.shields.io/badge/sketch-Apache--2.0-green)

An offline pocket globe inspired by luminous point-cloud displays. Real
coastlines, a dark ocean, a blue atmospheric rim and a quiet star field create
the depth of a sphere on a small TFT. There is no Wi-Fi setup, API key or
external hardware.

## Features

- 6,627 surface points, including 5,793 land points derived from Natural Earth.
- A complete rotation every 24 seconds, independent of the achieved frame rate.
- A 23.4° visual axial tilt, front-hemisphere culling and directional shading.
- Two rendering modes: luminous surface points, or continuous coastlines with meridians and parallels.
- Three palettes: **Phosphor**, **Ice Blue** and **Golden Hour**.
- Pause/resume with A; click B to switch mode, or hold B to change palette.
- One RGB565 sprite for flicker-free updates; no framebuffer allocation per frame.
- A desktop simulator that compiles the actual sketch and generates this README's images.

<p align="center">
  <img src="docs/images/palettes.png" width="780" alt="Simulated phosphor, ice blue and golden hour palettes">
</p>

All device images above are software simulations, not hardware photographs.

## Coastline mode

Click **B** to switch between points and lines. The line mode traces real
coastlines over a dim blue graticule, keeping the same rotation, lighting and
atmospheric halo. All three palettes work in both modes.

<p align="center">
  <img src="docs/images/lines.gif" width="326" alt="Simulated Earth rotating with continuous coastlines and a blue graticule">
</p>

## How it works

`tools/generate_earth.py` samples 20,000 evenly distributed positions on a
Fibonacci sphere. Each position is checked against Natural Earth's land
polygons. All land samples and a sparse selection of ocean samples become
quantized XYZ coordinates in `Globe/EarthData.h`.

The ESP32 reads those vertices directly from flash. Each frame rotates them
around the polar axis, applies the visual axial tilt, discards the back
hemisphere and projects the visible points orthographically onto the screen.
Fixed lighting and depth shading keep the sphere readable as it spins.
A shaded ocean disk and a thin blue atmospheric halo sit behind the points.

For line mode, the generator also converts Natural Earth's coastline layer
and a 30° graticule into short 3D polyline segments. Segments crossing the
edge of the visible hemisphere are clipped there, so hidden coastlines do
not create lines across the face of the globe.

The point cloud is about 52 KiB in flash; all geometry together is about
100 KiB. Both modes share the same 135 × 240 RGB565 sprite, which uses
64,800 bytes of pixel storage, plus library overhead. Rendering targets 25 fps;
the actual rate depends on the device. Rotation uses elapsed time rather than
frame count. `uint32_t` subtraction handles the `millis()` rollover.

This is a decorative globe. Lighting, stars and palette names are artistic;
the ice color is based on latitude. The animation does not represent live
sunlight, weather or the current astronomical orientation of Earth.

## Hardware

| Device | Display | Verification |
| --- | --- | --- |
| M5StickC Plus | 135 × 240 | 🟡 Compiles; not tested on hardware |

M5Unified handles the display and buttons. Layout uses the detected display
dimensions, but only the board listed above is included in the verification
scope. No IMU, speaker, network or peripherals are used by the sketch.

## Controls

| Button | Action |
| --- | --- |
| A | Pause or resume rotation |
| B click | Switch between points and coastline lines |
| B hold (600 ms) | Cycle Phosphor → Ice Blue → Golden Hour |

Changing mode or palette preserves the paused state and rotation angle.
A long B hold changes the palette once, without also changing mode.
The rotation, mode and palette reset
when the device restarts.

## Getting started — Arduino IDE

1. Install Arduino IDE and add this URL in **Preferences → Additional Boards Manager URLs**:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`.
2. In **Boards Manager**, install **esp32 by Espressif Systems**. Compilation is verified with **4.0.0**.
3. In **Library Manager**, install **M5Unified 0.3.1** and **M5GFX 0.3.1**. These are the tested dependency versions.
4. Open [`Globe/Globe.ino`](Globe/Globe.ino).
5. Select **Tools → Board → esp32 → M5StickCPlus**, then select the device's serial port.
6. Upload the sketch. No extra files or network credentials are required.

To compile with Arduino CLI:

```sh
arduino-cli compile --fqbn esp32:esp32:m5stack_stickc_plus Globe
```

## Configuration

Edit [`Globe/Config.h`](Globe/Config.h) before uploading.

| Setting | Default | Meaning |
| --- | --- | --- |
| `DISPLAY_ROTATION` | `0` | Portrait orientation on StickC Plus |
| `BRIGHTNESS` | `180` | Backlight brightness, from 0 to 255 |
| `FRAME_MS` | `40` | Minimum time between rendered frames |
| `PALETTE_HOLD_MS` | `600` | Hold duration for changing palette with B |
| `ROTATION_SECONDS` | `24.0` | Seconds per full revolution; keep positive |
| `AXIAL_TILT_DEG` | `23.4` | Visual tilt of the polar axis |
| `INITIAL_LONGITUDE_DEG` | `15.0` | Longitude initially facing the viewer |
| `STAR_COUNT` | `58` | Number of candidate background stars |

## Desktop simulator

Requirements: CMake 3.16+, a C++17 compiler and optionally ImageMagick for file
optimization. Visual Studio 2022 is used on Windows.

From the repository root:

```powershell
./tools/simulator/make_images.ps1
```

Or build manually:

```powershell
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
./tools/simulator/build/Release/globe_sim.exe docs/images
```

The simulator records a full rotation of each mode at 10 fps and exports PNGs
of the modes, palettes and paused state. It also checks pause/resume, mode switching, short/long button presses and
timer rollover through the real sketch loop. See its
[README](tools/simulator/README.md) for all outputs and Linux/macOS commands.

To rebuild the geographic data with Python 3 (no additional packages):

```sh
python tools/generate_earth.py
```

The source GeoJSON is bundled, so generation works offline. See
[geographic source details](tools/data/README.md).

## Project structure

```text
Globe/                  Arduino sketch, renderer, settings and geographic vertices
tools/generate_earth.py  Offline geographic asset generator
tools/data/             Natural Earth source data and provenance
tools/simulator/        Native simulator, display shim and image exporters
docs/images/            Simulator-generated GIF and PNG assets
```

## License

The Arduino sketch and geographic generator use [Apache-2.0](LICENSE).
The desktop simulator includes reused AGPL-3.0 helpers and is distributed under
[AGPL-3.0](tools/simulator/LICENSE). Natural Earth data is public domain;
the simulator font retains its BSD notice. See
[third-party notices](THIRD_PARTY_NOTICES.md).

Made by [Luis Llamas](https://www.luisllamas.es).
