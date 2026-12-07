// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstdint>

namespace Settings {
constexpr uint8_t DISPLAY_ROTATION = 0;
constexpr uint8_t BRIGHTNESS = 180;
constexpr uint32_t FRAME_MS = 40; // Target 25 fps; rotation uses elapsed time.
constexpr uint32_t PALETTE_HOLD_MS = 600;
constexpr float ROTATION_SECONDS = 24.0f;
constexpr float AXIAL_TILT_DEG = 23.4f;
constexpr float INITIAL_LONGITUDE_DEG = 15.0f;
constexpr int STAR_COUNT = 90; // Candidates; those near the globe are skipped.
}
