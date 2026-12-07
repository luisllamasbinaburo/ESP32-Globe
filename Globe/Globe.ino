// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include <M5Unified.h>
#include "Config.h"
#include "Globe.h"

Globe globe;
uint32_t lastFrame = 0;
bool ready = false;

void setup() {
    auto config = M5.config();
    M5.begin(config);
    M5.Display.setRotation(Settings::DISPLAY_ROTATION);
    M5.Display.setBrightness(Settings::BRIGHTNESS);
    M5.BtnB.setHoldThresh(Settings::PALETTE_HOLD_MS);
    ready = globe.begin();
    if (!ready) {
        M5.Display.fillScreen(0);
        M5.Display.setTextColor(0xFFFF);
        M5.Display.drawString("Canvas unavailable", 2, 10);
        return;
    }
    globe.render();
    lastFrame = millis();
}

void loop() {
    M5.update();
    if (!ready) { delay(100); return; }
    if (M5.BtnA.wasPressed()) globe.togglePause();
    if (M5.BtnB.wasClicked()) globe.toggleLines();
    if (M5.BtnB.wasHold()) globe.nextPalette();
    const uint32_t now = millis();
    const uint32_t elapsed = now - lastFrame;
    if (elapsed < Settings::FRAME_MS) { delay(1); return; }
    lastFrame = now;
    globe.update(elapsed);
    globe.render();
}
