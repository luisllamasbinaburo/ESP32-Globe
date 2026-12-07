// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Globe.h"
#include "Config.h"
#include "EarthData.h"
#include "EarthLines.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float GLOBE_PI = 3.14159265358979323846f;
constexpr float GLOBE_RAD_PER_DEG = GLOBE_PI / 180.0f;
uint16_t rgb(int r, int g, int b) {
    return static_cast<uint16_t>(((r & 248) << 8) | ((g & 252) << 3) | (b >> 3));
}
uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
}

bool Globe::begin() {
    width_ = M5.Display.width();
    height_ = M5.Display.height();
    centerX_ = width_ / 2;
    centerY_ = height_ / 2 - 3;
    radius_ = std::min(width_ / 2 - 8, height_ / 2 - 36);
    if (radius_ < 8) return false;
    canvas_.setColorDepth(16);
    if (!canvas_.createSprite(width_, height_)) return false;
    angle_ = -Settings::INITIAL_LONGITUDE_DEG * GLOBE_RAD_PER_DEG;
    buildPalette();
    return true;
}

void Globe::update(uint32_t elapsedMs) {
    if (!paused_) {
        angle_ += static_cast<float>(elapsedMs) * (2 * GLOBE_PI / (Settings::ROTATION_SECONDS * 1000));
        angle_ = std::fmod(angle_, 2 * GLOBE_PI);
    }
}

void Globe::buildPalette() {
    for (int i = 0; i < 32; ++i) {
        const float t = i / 31.0f;
        ocean_[i] = rgb(1 + int(3*t), 5 + int(15*t), 12 + int(30*t));
        halo_[i] = rgb(int(22*t), int(115*t), int(230*t));
        if (palette_ == 0) land_[i] = rgb(int(65 + 165*t), int(125 + 125*t), int(110 + 128*t));
        else if (palette_ == 1) land_[i] = rgb(int(25 + 130*t), int(90 + 150*t), int(135 + 120*t));
        else land_[i] = rgb(int(130 + 125*t), int(65 + 165*t), int(20 + 100*t));
        ice_[i] = rgb(int(100 + 150*t), int(140 + 110*t), int(160 + 95*t));
    }
}

void Globe::drawSpace() {
    canvas_.fillScreen(rgb(0, 0, 4));
    for (int i = 0; i < Settings::STAR_COUNT; ++i) {
        const auto h = hash(static_cast<uint32_t>(i + 827));
        const int x = int(h % uint32_t(width_));
        const int y = int((h >> 16) % uint32_t(height_));
        const int dx = x - centerX_, dy = y - centerY_;
        if (dx * dx + dy * dy < (radius_ + 8) * (radius_ + 8)) continue;
        const int light = 18 + int((h >> 8) % 40);
        canvas_.drawPixel(x, y, rgb(light/2, light*3/4, light));
        if (h % 19 == 0) {
            canvas_.drawPixel(x-1, y, rgb(8, 15, 25));
            canvas_.drawPixel(x+1, y, rgb(8, 15, 25));
        }
    }
}

void Globe::drawSphere() {
    const int outer = radius_ + 4;
    const float invRadius = 1.0f / radius_;
    for (int dy = -outer; dy <= outer; ++dy) {
        for (int dx = -outer; dx <= outer; ++dx) {
            const float distance2 = float(dx*dx + dy*dy) * invRadius * invRadius;
            uint16_t color;
            if (distance2 <= 1.0f) {
                const float z = std::sqrt(1.0f - distance2);
                const float light = std::max(0.0f, -0.40f*dx*invRadius - 0.40f*dy*invRadius + 0.75f*z);
                const float rim = (1-z)*(1-z)*(1-z);
                color = rgb(0, int(3 + 9*light + 35*rim), int(8 + 20*light + 102*rim));
            } else {
                const float distance = std::sqrt(distance2);
                const float glow = std::max(0.0f, 1.0f - (distance - 1)*radius_/4);
                if (glow <= 0) continue;
                color = halo_[int(glow*glow*24)];
            }
            canvas_.drawPixel(centerX_ + dx, centerY_ + dy, color);
        }
    }
}

void Globe::drawContinents() {
    const float sa = std::sin(angle_), ca = std::cos(angle_);
    const float st = std::sin(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    const float ct = std::cos(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    const float unit = 1.0f / 32767;
    for (size_t i = 0; i < EARTH_POINT_COUNT; ++i) {
        const auto& p = EARTH_POINTS[i];
        const float x = (p.x*ca + p.z*sa) * unit;
        const float z = (p.z*ca - p.x*sa) * unit;
        // Back-face culling keeps the far side from bleeding through the globe.
        if (z <= 0.025f) continue;
        const float y = p.y * unit;
        const float tx = x*ct + y*st;
        const float ty = y*ct - x*st;
        const int sx = centerX_ + int(std::lround(tx * radius_));
        const int sy = centerY_ - int(std::lround(ty * radius_));
        const float light = std::max(0.0f, -0.4f*tx + 0.4f*ty + 0.75f*z);
        const float variation = 0.78f + (hash(uint32_t(i)) & 255) * (0.22f/255);
        const int shade = std::min(31, int((0.2f + 0.8f*light)*variation*31));
        const uint16_t color = p.kind == 0 ? ocean_[shade] : p.kind == 2 ? ice_[shade] : land_[shade];
        canvas_.drawPixel(sx, sy, color);
    }
}

void Globe::drawLabels() {
    canvas_.setTextDatum(textdatum_t::top_center);
    canvas_.setTextSize(width_ >= 200 ? 2 : 1);
    canvas_.setTextColor(rgb(165, 215, 225));
    canvas_.drawString("E A R T H", centerX_, 17);
    canvas_.setTextSize(1);
    canvas_.setTextColor(rgb(48, 96, 116));
    if (height_ >= 180) canvas_.drawString("OUR PALE BLUE DOT", centerX_, 34);
    const int baseline = centerY_ + radius_ + 19;
    canvas_.setTextColor(rgb(108, 167, 182));
    canvas_.drawString(paused_ ? "ROTATION PAUSED" : "A WORLD IN MOTION", centerX_, baseline);
    if (height_ - baseline >= 40) {
        canvas_.setTextColor(rgb(50, 93, 112));
        const char* names[] = {"PHOSPHOR", "ICE BLUE", "GOLDEN HOUR"};
        canvas_.drawString(lines_ ? "COASTLINES" : names[palette_], centerX_, baseline + 15);
        canvas_.drawFastHLine(centerX_-14, baseline+32, 28, rgb(20, 72, 96));
    }
}

void Globe::render() {
    buildPalette();
    drawSpace();
    drawSphere();
    if (lines_) drawLines(); else drawContinents();
    drawLabels();
    canvas_.pushSprite(0, 0);
}

void Globe::drawLines() {
    struct Vertex { float x, y, z; };
    const float sa = std::sin(angle_), ca = std::cos(angle_);
    const float st = std::sin(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    const float ct = std::cos(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    auto transform = [&](const EarthLineVertex& p) {
        const float x = (p.x*ca + p.z*sa) / 32767;
        const float y = p.y / 32767.0f;
        return Vertex{x*ct + y*st, y*ct - x*st, (p.z*ca - p.x*sa)/32767};
    };
    for (const auto& path : EARTH_LINE_PATHS) {
        Vertex previous = transform(EARTH_LINE_VERTICES[path.offset]);
        for (uint16_t i = 1; i < path.count; ++i) {
            const Vertex current = transform(EARTH_LINE_VERTICES[path.offset+i]);
            Vertex a = previous, b = current;
            previous = current;
            if (a.z <= 0 && b.z <= 0) continue;
            // Clip each segment at the visible hemisphere. Without clipping,
            // a coastline crossing the limb would draw a chord through Earth.
            if (a.z < 0 || b.z < 0) {
                const float t = a.z / (a.z - b.z);
                const Vertex edge{a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, 0};
                if (a.z < 0) a = edge; else b = edge;
            }
            const float light = std::max(0.0f, -0.2f*(a.x+b.x) + 0.2f*(a.y+b.y) + 0.375f*(a.z+b.z));
            const int shade = std::min(31, int((0.3f+0.7f*light)*31));
            const uint16_t color = path.kind ? land_[shade] : rgb(5, 23+shade/3, 38+shade/2);
            canvas_.drawLine(centerX_+int(std::lround(a.x*radius_)), centerY_-int(std::lround(a.y*radius_)),
                             centerX_+int(std::lround(b.x*radius_)), centerY_-int(std::lround(b.y*radius_)), color);
        }
    }
}
