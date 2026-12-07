# Desktop simulator

The simulator compiles `Globe/Globe.cpp` and includes the actual
`Globe/Globe.ino`. Fake Arduino and M5Unified headers provide a 135 × 240 RGB565
framebuffer, deterministic time and scripted buttons. No ESP32 hardware or
Arduino installation is required.

Requirements: CMake 3.16+, a C++17 compiler (Visual Studio 2022 on Windows), and
optionally ImageMagick to optimize the generated files.

From the repository root on Windows:

```powershell
./tools/simulator/make_images.ps1
```

Or build and run manually:

```powershell
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
./tools/simulator/build/Release/globe_sim.exe docs/images
```

On Linux/macOS, run `bash tools/simulator/make_images.sh`, or run the built
`tools/simulator/build/globe_sim docs/images` after the CMake commands.

Outputs:

| File | Contents |
| --- | --- |
| `demo.gif` | One full rotation in the default phosphor palette, recorded at 10 fps |
| `lines.gif` | One full rotation in coastline mode, recorded at 10 fps |
| `lines.png`, `modes.png` | Coastline mode and a side-by-side comparison of both modes |
| `phosphor.png`, `ice-blue.png`, `golden-hour.png` | The three palettes at the initial longitude |
| `palettes.png` | The three simulated devices side by side |
| `pacific.png` | The other side of the Earth |
| `paused.png` | Paused rotation after scripted mode and palette changes |

All images show a drawn device frame, not a photograph. PNGs preserve the
RGB565 screen colors at 2× integer scaling. GIFs use weighted median-cut color
quantization and the bundled LZW writer. ImageMagick's optional optimization
stores changes between frames to reduce file size.

The same run verifies that A pauses and resumes rotation, a B click switches
mode, a long B hold changes palette exactly once without switching mode,
both controls preserve the paused state, and rotation continues across the 32-bit
`millis()` rollover. Failures return a nonzero exit code. This verifies software
behavior; it does not measure SPI performance or replace a hardware test.

The reusable display shim, image writer and device-frame helpers originate
from ESP32-BrickBreaker. See [third-party notices](../../THIRD_PARTY_NOTICES.md)
and the simulator's [AGPL-3.0 license](LICENSE).
