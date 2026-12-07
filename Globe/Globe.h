// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <M5Unified.h>
#include <cstdint>

class Globe {
public:
    bool begin();
    void update(uint32_t elapsedMs);
    void render();
    void togglePause() { paused_ = !paused_; }
    void nextPalette() { palette_ = (palette_ + 1) % 3; }
    void toggleLines() { lines_ = !lines_; }
    bool paused() const { return paused_; }
    uint8_t palette() const { return palette_; }
    bool lines() const { return lines_; }
    float angle() const { return angle_; }

private:
    M5Canvas canvas_{&M5.Display};
    int width_ = 0, height_ = 0, centerX_ = 0, centerY_ = 0, radius_ = 0;
    float angle_ = 0;
    bool paused_ = false;
    bool lines_ = false;
    uint8_t palette_ = 0;
    uint16_t ocean_[32]{}, land_[32]{}, ice_[32]{}, halo_[32]{};
    void buildPalette();
    void drawSpace();
    void drawSphere();
    void drawContinents();
    void drawLines();
    void drawLabels();
};
