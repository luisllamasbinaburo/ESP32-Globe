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
    void nextPalette();
    void toggleLines() { lines_ = !lines_; }
    bool paused() const { return paused_; }
    uint8_t palette() const { return palette_; }
    bool lines() const { return lines_; }
    float angle() const { return angle_; }

private:
    M5Canvas canvas_{&M5.Display};
    // Space, ocean disk and atmosphere never change, so they are rendered once
    // and copied into the frame. Falls back to per-frame drawing without RAM.
    M5Canvas background_{&M5.Display};
    bool cachedBackground_ = false;
    int width_ = 0, height_ = 0, centerX_ = 0, centerY_ = 0, radius_ = 0;
    float angle_ = 0;
    uint32_t clock_ = 0;
    bool paused_ = false;
    bool lines_ = false;
    uint8_t palette_ = 0;
    uint16_t ocean_[32]{}, land_[32]{}, ice_[32]{};
    void buildPalette();
    void drawBackground(M5Canvas& target);
    void drawStars();
    void drawContinents();
    void drawLines();
};
