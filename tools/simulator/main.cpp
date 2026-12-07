// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: AGPL-3.0-only
// Runs the real Arduino sketch with deterministic time and scripted buttons.
#include "Arduino.h"
#include "M5Unified.h"
#include "../../Globe/Globe.ino"
#include "GifWriter.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include <stdexcept>
#include <numeric>
// ---------------------------------------------------------------- device frame

static constexpr int SCREEN_W = SimDisplay::PANEL_W, SCREEN_H = SimDisplay::PANEL_H;
static constexpr int PAD_X = 14, PAD_TOP = 20, PAD_BOTTOM = 62, BEZEL = 5;
static constexpr int IMG_W = SCREEN_W + 2 * PAD_X, IMG_H = SCREEN_H + PAD_TOP + PAD_BOTTOM;
static constexpr int SCALE = 2;

static constexpr uint32_t TRANSPARENT_KEY = 0x01000000;   // not a real RGB888 colour
static constexpr uint32_t BODY = 0xFF6A13, BODY_EDGE = 0xC4500C, BEZEL_COLOR = 0x0A0A0C, BUTTON = 0x2A2A30;

static bool InRoundRect(int x, int y, int x0, int y0, int w, int h, int r)
{
	if (x < x0 || y < y0 || x >= x0 + w || y >= y0 + h) return false;
	int cx = x < x0 + r ? x0 + r : (x >= x0 + w - r ? x0 + w - r - 1 : x);
	int cy = y < y0 + r ? y0 + r : (y >= y0 + h - r ? y0 + h - r - 1 : y);
	return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r;
}
static uint32_t Rgb888(uint16_t c)
{
	uint32_t r = (c >> 11) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
	return (r << 16) | (g << 8) | b;
}

// Screen contents drawn inside a stick-shaped body (no logos, just the shape)
static std::vector<uint32_t> ComposeFrame()
{
	std::vector<uint32_t> img(IMG_W * IMG_H, TRANSPARENT_KEY);
	const int buttonW = 46, buttonH = 18;
	const int buttonX = (IMG_W - buttonW) / 2, buttonY = PAD_TOP + SCREEN_H + BEZEL + 18;
	for (int y = 0; y < IMG_H; y++)
		for (int x = 0; x < IMG_W; x++)
		{
			uint32_t c = TRANSPARENT_KEY;
			if (InRoundRect(x, y, 0, 0, IMG_W, IMG_H, 18)) c = BODY_EDGE;
			if (InRoundRect(x, y, 2, 2, IMG_W - 4, IMG_H - 4, 16)) c = BODY;
			if (InRoundRect(x, y, PAD_X - BEZEL, PAD_TOP - BEZEL, SCREEN_W + 2 * BEZEL, SCREEN_H + 2 * BEZEL, 4)) c = BEZEL_COLOR;
			if (InRoundRect(x, y, buttonX, buttonY, buttonW, buttonH, 6)) c = BUTTON;
			img[y * IMG_W + x] = c;
		}
	for (int y = 0; y < SCREEN_H; y++)
		for (int x = 0; x < SCREEN_W; x++)
			img[(y + PAD_TOP) * IMG_W + x + PAD_X] = Rgb888(M5.Display.readPixel(x, y));
	return img;
}

// Several frames side by side, with a transparent gap
static std::vector<uint32_t> SideBySide(const std::vector<std::vector<uint32_t>>& frames, int gap, int& w)
{
	const int n = (int)frames.size();
	w = n * IMG_W + (n - 1) * gap;
	std::vector<uint32_t> img(size_t(w) * IMG_H, TRANSPARENT_KEY);
	for (int i = 0; i < n; i++)
		for (int y = 0; y < IMG_H; y++)
			for (int x = 0; x < IMG_W; x++)
				img[size_t(y) * w + i * (IMG_W + gap) + x] = frames[i][y * IMG_W + x];
	return img;
}

// ---------------------------------------------------------------- PNG (stored deflate, no zlib needed)

static uint32_t Crc32(const uint8_t* data, size_t len, uint32_t crc = 0)
{
	crc = ~crc;
	for (size_t i = 0; i < len; i++)
	{
		crc ^= data[i];
		for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
	}
	return ~crc;
}

static void WritePng(const std::string& path, const std::vector<uint32_t>& img, int imgW, int imgH)
{
	const int w = imgW * SCALE, h = imgH * SCALE;
	std::vector<uint8_t> raw;
	for (int y = 0; y < h; y++)
	{
		raw.push_back(0);   // filter: none
		for (int x = 0; x < w; x++)
		{
			uint32_t c = img[size_t(y / SCALE) * imgW + x / SCALE];
			bool clear = c == TRANSPARENT_KEY;
			raw.push_back(clear ? 0 : (c >> 16) & 255);
			raw.push_back(clear ? 0 : (c >> 8) & 255);
			raw.push_back(clear ? 0 : c & 255);
			raw.push_back(clear ? 0 : 255);
		}
	}

	std::vector<uint8_t> z = { 0x78, 0x01 };
	for (size_t pos = 0; pos < raw.size(); pos += 65535)
	{
		size_t n = std::min<size_t>(65535, raw.size() - pos);
		z.push_back(pos + n == raw.size() ? 1 : 0);
		z.push_back(uint8_t(n & 255)); z.push_back(uint8_t(n >> 8));
		z.push_back(uint8_t(~n & 255)); z.push_back(uint8_t((~n >> 8) & 255));
		z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
	}
	uint32_t a = 1, b = 0;
	for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
	uint32_t adler = (b << 16) | a;
	for (int i = 3; i >= 0; i--) z.push_back((adler >> (i * 8)) & 255);

	FILE* f = fopen(path.c_str(), "wb");
	if (!f) throw std::runtime_error("Cannot write " + path);
	auto be32 = [&](uint32_t v) { uint8_t t[4] = { uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v) }; fwrite(t, 1, 4, f); };
	auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
		be32((uint32_t)data.size());
		std::vector<uint8_t> td(type, type + 4);
		td.insert(td.end(), data.begin(), data.end());
		fwrite(td.data(), 1, td.size(), f);
		be32(Crc32(td.data(), td.size()));
	};
	fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
	std::vector<uint8_t> ihdr = { uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w),
		uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 6, 0, 0, 0 };
	chunk("IHDR", ihdr);
	chunk("IDAT", z);
	chunk("IEND", {});
	fclose(f);
	printf("Wrote %s\n", path.c_str());
}

// Weighted median-cut quantization preserves the dark blue atmosphere and the
// bright land points. GIF encoding uses the same framebuffer as the PNGs.
struct ColorSample { uint32_t color; size_t count; };
struct ColorBox { std::vector<ColorSample> colors; };
static int Channel(uint32_t color, int channel) { return (color >> (16 - 8*channel)) & 255; }
static void WriteGif(const std::string& path, const std::vector<std::vector<uint32_t>>& frames, int delayCs) {
    std::map<uint32_t, size_t> histogram;
    for (const auto& frame : frames)
        for (auto color : frame) if (color != TRANSPARENT_KEY) ++histogram[color];
    ColorBox initial;
    for (auto entry : histogram) initial.colors.push_back({entry.first, entry.second});
    std::vector<ColorBox> boxes{std::move(initial)};
    while (boxes.size() < 255) {
        int selected = -1, channel = 0;
        double bestScore = -1;
        for (int b = 0; b < int(boxes.size()); ++b) {
            if (boxes[b].colors.size() < 2) continue;
            size_t weight = 0;
            int low[3] = {255,255,255}, high[3] = {};
            for (auto sample : boxes[b].colors) {
                weight += sample.count;
                for (int c=0; c<3; ++c) {
                    low[c] = std::min(low[c], Channel(sample.color,c));
                    high[c] = std::max(high[c], Channel(sample.color,c));
                }
            }
            for (int c=0; c<3; ++c) {
                const double score = (high[c]-low[c]) * std::sqrt(double(weight));
                if (score > bestScore) { bestScore=score; selected=b; channel=c; }
            }
        }
        if (selected < 0) break;
        auto& colors = boxes[selected].colors;
        std::sort(colors.begin(), colors.end(), [channel](auto a, auto b) {
            return Channel(a.color,channel) < Channel(b.color,channel);
        });
        size_t total = 0, accumulated = 0, split = 1;
        for (auto s : colors) total += s.count;
        for (; split < colors.size(); ++split) {
            accumulated += colors[split-1].count;
            if (accumulated >= total/2) break;
        }
        split = std::min(split, colors.size()-1);
        ColorBox next;
        next.colors.assign(colors.begin()+split, colors.end());
        colors.erase(colors.begin()+split, colors.end());
        boxes.push_back(std::move(next));
    }
    std::vector<uint32_t> palette{0};
    for (const auto& box : boxes) {
        uint64_t sums[3] = {}, count = 0;
        for (auto sample : box.colors) {
            count += sample.count;
            for (int c=0; c<3; ++c) sums[c] += uint64_t(Channel(sample.color,c))*sample.count;
        }
        palette.push_back(uint32_t((sums[0]/count)<<16 | (sums[1]/count)<<8 | sums[2]/count));
    }
    std::map<uint32_t, uint8_t> indices{{TRANSPARENT_KEY,0}};
    for (auto entry : histogram) {
        int best = 1, distance = 1000000;
        for (int i=1; i<int(palette.size()); ++i) {
            int d = 0;
            for (int c=0; c<3; ++c) {
                int delta = Channel(entry.first,c)-Channel(palette[i],c);
                d += delta*delta;
            }
            if (d < distance) { distance=d; best=i; }
        }
        indices[entry.first] = uint8_t(best);
    }
    GifWriter writer;
    if (!writer.Open(path.c_str(),IMG_W,IMG_H,SCALE,palette)) throw std::runtime_error("Cannot write " + path);
    writer.SetTransparent(0);
    std::vector<uint8_t> pixels(IMG_W*IMG_H);
    for (const auto& frame : frames) {
        for (size_t i=0; i<frame.size(); ++i) pixels[i]=indices.at(frame[i]);
        writer.AddFrame(pixels,delayCs);
    }
    writer.Close();
    printf("Wrote %s (%zu frames)\n",path.c_str(),frames.size());
}

static void Step(uint32_t ms=100) { SimAdvance(ms); loop(); }
static void Click(SimButton& button) { button.pending=true; Step(); button.pending=false; Step(); }
static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        const std::string out = argc>1 ? argv[1] : "docs/images";
        std::filesystem::create_directories(out);
        setup();
        Require(ready,"Framebuffer allocation failed");
        std::vector<std::vector<uint32_t>> gallery;
        const char* names[] = {"phosphor.png","ice-blue.png","golden-hour.png"};
        for (int palette=0; palette<3; ++palette) {
            globe.render();
            gallery.push_back(ComposeFrame());
            WritePng(out+"/"+names[palette],gallery.back(),IMG_W,IMG_H);
            globe.nextPalette();
        }
        int galleryWidth=0;
        auto galleryImage=SideBySide(gallery,12,galleryWidth);
        WritePng(out+"/palettes.png",galleryImage,galleryWidth,IMG_H);
        globe.toggleLines();
        globe.render();
        const auto linePreview=ComposeFrame();
        WritePng(out+"/lines.png",linePreview,IMG_W,IMG_H);
        auto modesImage=SideBySide({gallery.front(),linePreview},12,galleryWidth);
        WritePng(out+"/modes.png",modesImage,galleryWidth,IMG_H);
        globe.toggleLines();
        std::vector<std::vector<uint32_t>> frames;
        // A complete rotation, recorded at 10 fps; the device targets 25 fps.
        const int frameCount=int(Settings::ROTATION_SECONDS*10);
        for (int frame=0; frame<frameCount; ++frame) {
            globe.render();
            frames.push_back(ComposeFrame());
            if (frame==frameCount/2) WritePng(out+"/pacific.png",frames.back(),IMG_W,IMG_H);
            Step();
        }
        WriteGif(out+"/demo.gif",frames,10);
        Click(M5.BtnB);
        Require(globe.lines(),"B did not enable line mode");
        frames.clear();
        for (int frame=0; frame<frameCount; ++frame) {
            globe.render();
            frames.push_back(ComposeFrame());
            Step();
        }
        WriteGif(out+"/lines.gif",frames,10);
        Click(M5.BtnA);
        Require(globe.paused(),"A did not pause rotation");
        const float pausedAngle=globe.angle();
        for (int i=0;i<20;++i) Step();
        Require(globe.angle()==pausedAngle,"Paused Earth kept rotating");
        const auto previousPalette=globe.palette();
        const bool previousLines=globe.lines();
        Click(M5.BtnB);
        Require(globe.lines()!=previousLines,"B did not change rendering mode");
        Require(globe.palette()==previousPalette,"A short B click changed palette");
        Require(globe.angle()==pausedAngle,"Changing mode resumed rotation");
        const bool heldLines=globe.lines();
        M5.BtnB.pending=true;
        for (int i=0;i<9;++i) Step();
        M5.BtnB.pending=false;
        Step();
        Require(globe.palette()==(previousPalette+1)%3,"Holding B did not change palette exactly once");
        Require(globe.lines()==heldLines,"Holding B also changed rendering mode");
        Require(globe.angle()==pausedAngle,"Changing palette resumed rotation");
        WritePng(out+"/paused.png",ComposeFrame(),IMG_W,IMG_H);
        Click(M5.BtnA);
        Require(!globe.paused() && globe.angle()!=pausedAngle,"A did not resume rotation");
        // Exercise uint32_t timer rollover through the real loop.
        g_simMillis=0xfffffff0u;
        lastFrame=g_simMillis;
        const float beforeWrap=globe.angle();
        Step(100);
        Require(std::isfinite(globe.angle()) && globe.angle()!=beforeWrap,"Timer rollover stopped rotation");
        printf("Verified pause, resume, short-click mode switching, long-hold palette cycling and timer rollover.\n");
        return 0;
    } catch (const std::exception& error) {
        fprintf(stderr,"Simulator failed: %s\n",error.what());
        return 1;
    }
}
