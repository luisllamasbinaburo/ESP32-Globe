// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Globe.h"
#include "Config.h"
#include "EarthData.h"
#include "EarthLines.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
constexpr float GLOBE_PI = 3.14159265358979323846f;
constexpr float GLOBE_RAD_PER_DEG = GLOBE_PI / 180.0f;
constexpr int HALO_PX = 6;       // Bright atmospheric rim outside the disk.
constexpr int STAR_MARGIN = 14;  // Keep stars out of the atmospheric glow.

// Light comes from the upper left, slightly in front (screen x right, y up, z out).
constexpr float LIGHT_X = -0.4f, LIGHT_Y = 0.4f, LIGHT_Z = 0.75f;

uint16_t rgb(int r, int g, int b) {
    r = std::min(255, std::max(0, r));
    g = std::min(255, std::max(0, g));
    b = std::min(255, std::max(0, b));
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
    centerY_ = height_ / 2;
    radius_ = std::min(width_, height_) / 2 - HALO_PX - 1;
    if (radius_ < 8) return false;
    canvas_.setColorDepth(16);
    if (!canvas_.createSprite(width_, height_)) return false;
    background_.setColorDepth(16);
    cachedBackground_ = background_.createSprite(width_, height_) != nullptr;
    if (cachedBackground_) drawBackground(background_);
    angle_ = -Settings::INITIAL_LONGITUDE_DEG * GLOBE_RAD_PER_DEG;
    buildPalette();
    return true;
}

void Globe::update(uint32_t elapsedMs) {
    clock_ += elapsedMs;
    if (!paused_) {
        angle_ += static_cast<float>(elapsedMs) * (2 * GLOBE_PI / (Settings::ROTATION_SECONDS * 1000));
        angle_ = std::fmod(angle_, 2 * GLOBE_PI);
    }
}

void Globe::nextPalette() {
    palette_ = (palette_ + 1) % 3;
    buildPalette();
}

void Globe::buildPalette() {
    for (int i = 0; i < 32; ++i) {
        const float t = i / 31.0f;
        ocean_[i] = rgb(2 + int(5*t), 8 + int(26*t), 20 + int(48*t));
        if (palette_ == 0) land_[i] = rgb(int(25 + 205*t), int(70 + 185*t), int(60 + 175*t));
        else if (palette_ == 1) land_[i] = rgb(int(15 + 155*t), int(55 + 200*t), int(95 + 160*t));
        else land_[i] = rgb(int(85 + 170*t), int(40 + 190*t), int(10 + 115*t));
        ice_[i] = rgb(int(90 + 165*t), int(130 + 125*t), int(150 + 105*t));
    }
}

// Runs once (or every frame only if there is no RAM for the cache), so it can
// afford square roots and a specular highlight for every pixel.
void Globe::drawBackground(M5Canvas& target) {
    // Half vector between the light and the viewer, for the ocean highlight.
    float hx = LIGHT_X, hy = LIGHT_Y, hz = LIGHT_Z + 1.0f;
    const float hl = std::sqrt(hx*hx + hy*hy + hz*hz);
    hx /= hl; hy /= hl; hz /= hl;
    const float invRadius = 1.0f / radius_;
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const float nx = (x - centerX_) * invRadius;
            const float ny = (centerY_ - y) * invRadius;
            const float d2 = nx*nx + ny*ny;
            float r, g, b;
            if (d2 <= 1.0f) {
                const float nz = std::sqrt(1.0f - d2);
                const float light = std::max(0.0f, LIGHT_X*nx + LIGHT_Y*ny + LIGHT_Z*nz);
                const float spec = std::pow(std::max(0.0f, hx*nx + hy*ny + hz*nz), 40.0f);
                const float rim = (1 - nz) * (1 - nz) * (1 - nz);
                r = 2 + 10*spec;
                g = 4 + 14*light + 40*rim + 40*spec;
                b = 10 + 30*light + 110*rim + 70*spec;
            } else {
                // Thin bright rim plus a faint wide bloom, stronger on the lit side.
                const float above = (std::sqrt(d2) - 1) * radius_;
                const float side = 0.55f + 0.45f * std::max(0.0f, (LIGHT_X*nx + LIGHT_Y*ny) / std::sqrt(d2) / 0.566f);
                const float rimGlow = std::exp(-above / 1.8f);
                const float bloom = 0.22f * std::exp(-above / 7.0f);
                const float glow = (rimGlow + bloom) * side;
                r = 26*glow;
                g = 4 + 120*glow;
                b = 10 + 235*glow;
                if (above > HALO_PX + 8) { r = 0; g = 1; b = 6; }
            }
            target.drawPixel(x, y, rgb(int(r), int(g), int(b)));
        }
    }
}

void Globe::drawStars() {
    const int keepOut = (radius_ + STAR_MARGIN) * (radius_ + STAR_MARGIN);
    for (int i = 0; i < Settings::STAR_COUNT; ++i) {
        const uint32_t h = hash(static_cast<uint32_t>(i + 827));
        const int x = int(h % uint32_t(width_));
        const int y = int((h >> 16) % uint32_t(height_));
        const int dx = x - centerX_, dy = y - centerY_;
        if (dx*dx + dy*dy < keepOut) continue;
        int light = 30 + int((h >> 8) % 70);
        if (h % 3 == 0) {
            // Triangle wave instead of sin(): a slow, cheap twinkle.
            const int phase = int(((clock_ >> 4) + (h >> 20)) & 255);
            const int wave = phase < 128 ? phase : 255 - phase;
            light = light * (48 + wave) / 176;
        }
        canvas_.drawPixel(x, y, rgb(light*3/4, light*7/8, light));
        if (h % 13 == 0) {
            const uint16_t dim = rgb(light/4, light/3, light*2/5);
            canvas_.drawPixel(x-1, y, dim); canvas_.drawPixel(x+1, y, dim);
            canvas_.drawPixel(x, y-1, dim); canvas_.drawPixel(x, y+1, dim);
        }
    }
}

void Globe::drawContinents() {
    const float sa = std::sin(angle_), ca = std::cos(angle_);
    const float st = std::sin(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    const float ct = std::cos(Settings::AXIAL_TILT_DEG * GLOBE_RAD_PER_DEG);
    const float unit = 1.0f / 32767;
    const float scale = radius_ * unit;
    for (size_t i = 0; i < EARTH_POINT_COUNT; ++i) {
        const auto& p = EARTH_POINTS[i];
        const float z = (p.z*ca - p.x*sa) * unit;
        // Back-face culling keeps the far side from bleeding through the globe.
        if (z <= 0.025f) continue;
        const float x = p.x*ca + p.z*sa;
        const float tx = x*ct + p.y*st;
        const float ty = p.y*ct - x*st;
        const int sx = centerX_ + int(std::lround(tx * scale));
        const int sy = centerY_ - int(std::lround(ty * scale));
        const float light = std::max(0.0f, (LIGHT_X*tx + LIGHT_Y*ty) * unit + LIGHT_Z*z);
        const float variation = 0.8f + (hash(uint32_t(i)) & 255) * (0.2f/255);
        const int shade = std::min(31, int((0.12f + 0.95f*light)*variation*31));
        const uint16_t color = p.kind == 0 ? ocean_[shade] : p.kind == 2 ? ice_[shade] : land_[shade];
        canvas_.drawPixel(sx, sy, color);
    }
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
            const float light = std::max(0.0f, 0.5f*(LIGHT_X*(a.x+b.x) + LIGHT_Y*(a.y+b.y) + LIGHT_Z*(a.z+b.z)));
            const int shade = std::min(31, int((0.2f+0.85f*light)*31));
            const uint16_t color = path.kind ? land_[shade] : rgb(6, 26+shade/2, 44+shade);
            canvas_.drawLine(centerX_+int(std::lround(a.x*radius_)), centerY_-int(std::lround(a.y*radius_)),
                             centerX_+int(std::lround(b.x*radius_)), centerY_-int(std::lround(b.y*radius_)), color);
        }
    }
}

void Globe::render() {
    if (cachedBackground_)
        std::memcpy(canvas_.getBuffer(), background_.getBuffer(), size_t(width_) * height_ * 2);
    else
        drawBackground(canvas_);
    drawStars();
    if (lines_) drawLines(); else drawContinents();
    canvas_.pushSprite(0, 0);
}
