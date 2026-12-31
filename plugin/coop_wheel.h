// SPDX-License-Identifier: GPL-3.0-or-later
// The second player's weapon wheel and weapon in hand, laid out as the game shows the first player's: eight
// tiles on a thin ring, the ammunition in a strip under each picture, the name in the middle; and at the top
// right the rounds above the weapon. The overlay draws rectangles and text only and cannot show the game's own
// pictures: these are drawings of our own, made of thin rows.
#pragma once

#include "coop_inventory.h"

#include <shvi/vi_ui.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace coop_wheel {

using shvi::ui::Align;
using shvi::ui::Color;
using shvi::ui::DrawCmd;
using shvi::ui::DrawList;
namespace font = shvi::ui::font;

inline constexpr float kAspect = 16.0f / 9.0f;
inline constexpr float kPi = 3.14159265f;
inline constexpr int kSlots = static_cast<int>(coop_inventory::Kind::Count);
inline constexpr Color kWhite{255, 255, 255, 255}, kDim{255, 255, 255, 150}, kPink{255, 92, 158, 255};

// The slot a stick points at, clockwise from the top.
inline int slot_at(float right, float up) {
    const int s = static_cast<int>(std::lround(std::atan2(right, up) * kSlots / (2.0f * kPi)));
    return (s % kSlots + kSlots) % kSlots;
}

struct Point { float x, y; };
struct Shape { std::vector<Point> points; Color color; };

// Drawings in a box 1 wide and 0.6 tall, the muzzle on the left as the game shows them.
inline std::vector<Shape> drawing(coop_inventory::Kind kind, bool fist) {
    using coop_inventory::Kind;
    constexpr Color body{92, 98, 108, 255}, dark{58, 62, 71, 255}, light{140, 147, 158, 255}, wood{128, 88, 58, 255};
    if (fist) {
        constexpr Color skin{226, 146, 118, 255}, shade{178, 98, 84, 255}, lit{246, 184, 154, 255};
        return {{{{0.62f, 0.20f}, {0.95f, 0.17f}, {0.95f, 0.45f}, {0.62f, 0.47f}}, skin},
                {{{0.22f, 0.14f}, {0.34f, 0.07f}, {0.58f, 0.09f}, {0.68f, 0.20f}, {0.66f, 0.47f}, {0.50f, 0.54f}, {0.28f, 0.52f}, {0.18f, 0.40f}}, skin},
                {{{0.24f, 0.14f}, {0.34f, 0.08f}, {0.56f, 0.10f}, {0.52f, 0.16f}, {0.28f, 0.19f}}, lit},
                {{{0.20f, 0.23f}, {0.42f, 0.21f}, {0.42f, 0.235f}, {0.20f, 0.255f}}, shade},
                {{{0.18f, 0.32f}, {0.42f, 0.30f}, {0.42f, 0.325f}, {0.18f, 0.345f}}, shade},
                {{{0.20f, 0.41f}, {0.42f, 0.39f}, {0.42f, 0.415f}, {0.20f, 0.435f}}, shade},
                {{{0.40f, 0.20f}, {0.62f, 0.26f}, {0.60f, 0.35f}, {0.44f, 0.34f}}, lit}};
    }
    switch (kind) {
    case Kind::Melee:
        return {{{{0.04f, 0.31f}, {0.16f, 0.22f}, {0.62f, 0.22f}, {0.62f, 0.33f}, {0.10f, 0.35f}}, light},
                {{{0.10f, 0.33f}, {0.62f, 0.295f}, {0.62f, 0.33f}, {0.10f, 0.35f}}, body},
                {{{0.62f, 0.17f}, {0.66f, 0.17f}, {0.66f, 0.38f}, {0.62f, 0.38f}}, dark},
                {{{0.66f, 0.22f}, {0.95f, 0.21f}, {0.97f, 0.36f}, {0.66f, 0.33f}}, wood}};
    case Kind::Pistol:
        return {{{{0.10f, 0.10f}, {0.80f, 0.10f}, {0.86f, 0.14f}, {0.84f, 0.25f}, {0.10f, 0.25f}}, body},
                {{{0.10f, 0.10f}, {0.80f, 0.10f}, {0.82f, 0.13f}, {0.10f, 0.13f}}, light},
                {{{0.10f, 0.21f}, {0.52f, 0.21f}, {0.52f, 0.27f}, {0.12f, 0.27f}}, dark},
                {{{0.56f, 0.24f}, {0.82f, 0.24f}, {0.94f, 0.56f}, {0.70f, 0.58f}}, dark},
                {{{0.62f, 0.28f}, {0.76f, 0.28f}, {0.86f, 0.53f}, {0.74f, 0.55f}}, body},
                {{{0.40f, 0.27f}, {0.58f, 0.27f}, {0.60f, 0.38f}, {0.44f, 0.38f}, {0.44f, 0.35f}, {0.55f, 0.35f}, {0.54f, 0.29f}, {0.40f, 0.29f}}, dark}};
    case Kind::Smg:
        return {{{{0.02f, 0.19f}, {0.18f, 0.19f}, {0.18f, 0.24f}, {0.02f, 0.24f}}, dark},
                {{{0.16f, 0.13f}, {0.72f, 0.13f}, {0.72f, 0.28f}, {0.16f, 0.28f}}, body},
                {{{0.16f, 0.13f}, {0.72f, 0.13f}, {0.72f, 0.16f}, {0.16f, 0.16f}}, light},
                {{{0.34f, 0.28f}, {0.46f, 0.28f}, {0.42f, 0.58f}, {0.31f, 0.56f}}, dark},
                {{{0.58f, 0.28f}, {0.69f, 0.28f}, {0.75f, 0.48f}, {0.64f, 0.49f}}, dark},
                {{{0.72f, 0.16f}, {0.97f, 0.16f}, {0.97f, 0.40f}, {0.92f, 0.40f}, {0.92f, 0.20f}, {0.72f, 0.20f}}, dark}};
    case Kind::Rifle:
        return {{{{0.00f, 0.205f}, {0.20f, 0.205f}, {0.20f, 0.24f}, {0.00f, 0.24f}}, dark},
                {{{0.18f, 0.17f}, {0.42f, 0.17f}, {0.42f, 0.28f}, {0.18f, 0.27f}}, dark},
                {{{0.40f, 0.15f}, {0.72f, 0.15f}, {0.72f, 0.28f}, {0.40f, 0.29f}}, body},
                {{{0.18f, 0.165f}, {0.72f, 0.15f}, {0.72f, 0.175f}, {0.18f, 0.19f}}, light},
                {{{0.44f, 0.09f}, {0.62f, 0.09f}, {0.62f, 0.13f}, {0.44f, 0.13f}}, dark},
                {{{0.42f, 0.28f}, {0.53f, 0.28f}, {0.47f, 0.52f}, {0.37f, 0.49f}}, dark},
                {{{0.61f, 0.28f}, {0.69f, 0.28f}, {0.75f, 0.45f}, {0.66f, 0.46f}}, dark},
                {{{0.72f, 0.17f}, {0.99f, 0.17f}, {0.99f, 0.36f}, {0.90f, 0.35f}, {0.72f, 0.24f}}, body}};
    case Kind::Sniper:
        return {{{{0.00f, 0.225f}, {0.40f, 0.215f}, {0.40f, 0.245f}, {0.00f, 0.245f}}, dark},
                {{{0.32f, 0.21f}, {0.72f, 0.20f}, {0.72f, 0.30f}, {0.32f, 0.28f}}, wood},
                {{{0.42f, 0.18f}, {0.70f, 0.18f}, {0.70f, 0.225f}, {0.42f, 0.225f}}, body},
                {{{0.40f, 0.08f}, {0.46f, 0.07f}, {0.68f, 0.09f}, {0.74f, 0.07f}, {0.74f, 0.16f}, {0.68f, 0.14f}, {0.46f, 0.14f}, {0.40f, 0.15f}}, dark},
                {{{0.64f, 0.28f}, {0.72f, 0.28f}, {0.77f, 0.40f}, {0.69f, 0.42f}}, wood},
                {{{0.72f, 0.21f}, {0.99f, 0.23f}, {0.99f, 0.40f}, {0.72f, 0.30f}}, wood}};
    case Kind::Heavy:
        return {{{{0.00f, 0.19f}, {0.24f, 0.19f}, {0.24f, 0.23f}, {0.00f, 0.23f}}, dark},
                {{{0.12f, 0.23f}, {0.15f, 0.23f}, {0.10f, 0.50f}, {0.07f, 0.50f}}, dark},
                {{{0.22f, 0.13f}, {0.74f, 0.12f}, {0.74f, 0.29f}, {0.22f, 0.28f}}, body},
                {{{0.22f, 0.13f}, {0.74f, 0.12f}, {0.74f, 0.15f}, {0.22f, 0.16f}}, light},
                {{{0.38f, 0.28f}, {0.60f, 0.28f}, {0.60f, 0.50f}, {0.38f, 0.50f}}, dark},
                {{{0.66f, 0.29f}, {0.73f, 0.29f}, {0.78f, 0.45f}, {0.70f, 0.46f}}, dark},
                {{{0.74f, 0.16f}, {0.99f, 0.15f}, {0.99f, 0.38f}, {0.74f, 0.27f}}, dark}};
    case Kind::Shotgun:
        return {{{{0.00f, 0.17f}, {0.58f, 0.17f}, {0.58f, 0.205f}, {0.00f, 0.205f}}, light},
                {{{0.04f, 0.215f}, {0.50f, 0.215f}, {0.50f, 0.25f}, {0.04f, 0.25f}}, dark},
                {{{0.18f, 0.20f}, {0.42f, 0.20f}, {0.42f, 0.29f}, {0.18f, 0.29f}}, wood},
                {{{0.50f, 0.16f}, {0.70f, 0.16f}, {0.70f, 0.29f}, {0.50f, 0.28f}}, body},
                {{{0.70f, 0.18f}, {0.99f, 0.27f}, {0.99f, 0.43f}, {0.80f, 0.36f}, {0.68f, 0.29f}}, wood}};
    default: {
        constexpr Color bag{148, 44, 48, 255}, edge{104, 28, 34, 255};
        return {{{{0.38f, 0.06f}, {0.62f, 0.06f}, {0.62f, 0.14f}, {0.57f, 0.14f}, {0.57f, 0.10f}, {0.43f, 0.10f}, {0.43f, 0.14f}, {0.38f, 0.14f}}, dark},
                {{{0.18f, 0.13f}, {0.82f, 0.13f}, {0.82f, 0.55f}, {0.18f, 0.55f}}, bag},
                {{{0.18f, 0.47f}, {0.82f, 0.47f}, {0.82f, 0.55f}, {0.18f, 0.55f}}, edge},
                {{{0.46f, 0.20f}, {0.54f, 0.20f}, {0.54f, 0.46f}, {0.46f, 0.46f}}, kWhite},
                {{{0.37f, 0.29f}, {0.63f, 0.29f}, {0.63f, 0.37f}, {0.37f, 0.37f}}, kWhite}};
    }
    }
}

// The rows of a drawing: worked out once for each kind.
struct Row { float x0, x1, y; Color color; };
inline constexpr int kRowsPerPicture = 44;
inline const std::vector<Row>& picture(coop_inventory::Kind kind, bool fist) {
    static std::vector<Row> made[kSlots + 1];
    auto& rows = made[fist ? kSlots : static_cast<int>(kind)];
    if (!rows.empty()) return rows;
    constexpr float step = 0.6f / kRowsPerPicture;
    for (const Shape& shape : drawing(kind, fist)) {
        for (int r = 0; r < kRowsPerPicture; ++r) {
            const float y = (r + 0.5f) * step;
            std::vector<float> cuts;
            for (std::size_t i = 0; i < shape.points.size(); ++i) {
                const Point a = shape.points[i], b = shape.points[(i + 1) % shape.points.size()];
                if ((a.y <= y) != (b.y <= y)) cuts.push_back(a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x));
            }
            std::sort(cuts.begin(), cuts.end());
            for (std::size_t i = 0; i + 1 < cuts.size(); i += 2) rows.push_back({cuts[i], cuts[i + 1], r * step, shape.color});
        }
    }
    return rows;
}

// With the dark outline of the game's pictures. `mono`: in shades of light grey, as at the top right.
inline void append_picture(DrawList& out, coop_inventory::Kind kind, bool fist, float cx, float cy, float width, bool mono,
                           std::uint8_t alpha = 255) {
    const float unit = width * kAspect, height = 0.6f * unit;  // so that both directions have one scale
    const float x = cx - 0.5f * width, y = cy - 0.5f * height, row = 0.6f / kRowsPerPicture * unit;
    const float line = 0.016f;
    const auto& rows = picture(kind, fist);
    for (const Row& r : rows)
        out.push_back({DrawCmd::Rect, x + (r.x0 - line) * width, y + r.y * unit - line * unit, (r.x1 - r.x0 + 2 * line) * width,
                       row + 2 * line * unit, {10, 10, 14, alpha}, {}});
    for (const Row& r : rows) {
        Color c = r.color;
        if (mono) {
            const auto grey = static_cast<std::uint8_t>(std::min(255, 105 + (c.r + c.g + c.b) / 3));
            c = {grey, grey, static_cast<std::uint8_t>(std::min(255, grey + 6)), 255};
        }
        c.a = alpha;
        out.push_back({DrawCmd::Rect, x + r.x0 * width, y + r.y * unit, (r.x1 - r.x0) * width, row, c, {}});
    }
}

// Outlined, as the game's own.
inline void append_text(DrawList& out, float x, float y, const std::string& text, float scale, Color color, Align align) {
    const float d = 0.0032f * scale / 0.5f;
    for (const auto [sx, sy] : {std::pair{-1.f, 0.f}, {1.f, 0.f}, {0.f, -1.f}, {0.f, 1.f}})
        out.push_back({DrawCmd::Text, x + sx * d / kAspect, y + sy * d, 0, 0, {0, 0, 0, color.a}, text, scale, font::Bold, align});
    out.push_back({DrawCmd::Text, x, y, 0, 0, color, text, scale, font::Bold, align});
}

struct Slot {
    bool filled = false;
    bool fist = false;
    bool inHand = false;
    std::string name;     // of the weapon shown there
    std::string clip;     // in white under the picture: rounds in the magazine, or a count
    std::string reserve;  // in grey after it
    int index = 0, count = 0;
};

// Where the tiles stand, from the middle of the wheel, in heights of the picture's design unit: measured on the
// game's wheel in a left and right split at 3840x2160 (31 December 2026).
struct Place { float x, y; };
inline constexpr Place kPlaces[kSlots] = {{0.0f, -0.359f}, {0.306f, -0.213f}, {0.385f, 0.001f}, {0.306f, 0.215f},
                                          {0.0f, 0.360f}, {-0.306f, 0.215f}, {-0.385f, 0.001f}, {-0.306f, -0.213f}};
inline constexpr float kTileW = 0.250f, kTileH = 0.161f, kStrip = 0.041f;

// `w`, `h`: the player's picture in design units.
inline void append_wheel(DrawList& out, const std::vector<Slot>& slots, int chosen, const std::string& title,
                         const std::string& inHand, float w, float h) {
    const auto rect = [&](float x, float y, float rw, float rh, Color c) { out.push_back({DrawCmd::Rect, x, y, rw, rh, c, {}}); };
    const float s = std::min(1.0f, h / 1.15f);  // a picture as wide as two and one tall: smaller
    const float cx = 0.5f * w, cy = 0.5f * h - (h > 1.5f ? 0.018f : 0.0f) + (h > 1.5f ? 0.0f : 0.03f);
    const float tw = kTileW * s / kAspect, th = kTileH * s, strip = kStrip * s;
    const float lineY = 0.0014f, lineX = lineY / kAspect;
    rect(0, 0, w, h, {6, 6, 10, 120});
    // The thin ring, but where a tile stands.
    for (int i = 0; i < 360; ++i) {
        const float a = i * kPi / 180.0f;
        const float x = cx + std::sin(a) * 0.372f * s / kAspect, y = cy - std::cos(a) * 0.372f * s;
        bool free = true;
        for (const Place& p : kPlaces)
            free = free && (std::fabs(x - cx - p.x * s / kAspect) > 0.5f * tw || std::fabs(y - cy - p.y * s) > 0.5f * th);
        if (free) rect(x, y, 2.2f * lineX, 2.2f * lineY, {20, 20, 24, 150});
    }
    for (int i = 0; i < kSlots && i < static_cast<int>(slots.size()); ++i) {
        const Slot& slot = slots[i];
        const bool on = i == chosen;
        const float x = cx + kPlaces[i].x * s / kAspect - 0.5f * tw, y = cy + kPlaces[i].y * s - 0.5f * th;
        if (on) {
            const float b = 0.0055f * s;
            rect(x - b / kAspect, y - b, tw + 2 * b / kAspect, b, kWhite);
            rect(x - b / kAspect, y + th, tw + 2 * b / kAspect, b, kWhite);
            rect(x - b / kAspect, y, b / kAspect, th, kWhite);
            rect(x + tw, y, b / kAspect, th, kWhite);
        }
        const Color edge{20, 20, 24, 110};
        rect(x, y, tw, lineY, edge);
        rect(x, y + th - lineY, tw, lineY, edge);
        rect(x, y, lineX, th, edge);
        rect(x + tw - lineX, y, lineX, th, edge);
        if (!slot.filled) {
            rect(x, y, tw, th, {200, 190, 180, 24});
            continue;
        }
        // Lighter toward the bottom; a pink light from above on the tile pointed at, a yellow one from below on
        // the weapon in hand.
        constexpr int kShades = 14;
        for (int k = 0; k < kShades; ++k) {
            const float f = static_cast<float>(k) / (kShades - 1);
            const auto tone = [&](int from, int to) { return static_cast<std::uint8_t>(from + (to - from) * f); };
            Color c = slot.inHand ? Color{tone(52, 128), tone(52, 118), tone(60, 98), 205} : Color{tone(124, 150), tone(112, 136), tone(100, 120), 150};
            rect(x, y + k * th / kShades, tw, th / kShades, c);
        }
        const auto glow = [&](float from, float grow, Color c) {
            for (int k = 0; k < 8; ++k) {
                const float part = 1.0f - k / 8.0f, gw = tw * (0.45f + 0.5f * part);
                rect(x + 0.5f * (tw - gw), from + grow * k * 0.0028f * s, gw, 0.0028f * s,
                     {c.r, c.g, c.b, static_cast<std::uint8_t>(170 * part)});
            }
        };
        const bool strips = !slot.clip.empty();
        const float bottom = y + th - (strips ? strip : 0.0f);
        if (on) glow(y, 1.0f, {255, 120, 170, 255});
        if (slot.inHand) glow(bottom - 0.0028f * s, -1.0f, {255, 206, 84, 255});
        append_picture(out, static_cast<coop_inventory::Kind>(i), slot.fist, x + 0.5f * tw, 0.5f * (y + bottom), 0.44f * tw, false);
        if (strips) {
            rect(x, bottom, tw, strip, {50, 47, 54, 235});
            const float scale = 0.50f * s;
            const float a = shvi::ui::TextWidth(slot.clip, scale, font::Bold, shvi::ui::Style{});
            const float gap = slot.reserve.empty() ? 0.0f : 0.006f;
            const float b = slot.reserve.empty() ? 0.0f : shvi::ui::TextWidth(slot.reserve, scale, font::Bold, shvi::ui::Style{});
            const float left = x + 0.5f * (tw - a - gap - b), top = bottom + 0.006f * s;
            append_text(out, left, top, slot.clip, scale, kWhite, Align::Left);
            if (b > 0) append_text(out, left + a + gap, top, slot.reserve, scale, {165, 165, 170, 255}, Align::Left);
        }
        if (slot.count > 1)
            append_text(out, x + tw - 0.006f, y + 0.005f, std::to_string(slot.index + 1) + "/" + std::to_string(slot.count),
                        0.26f, {225, 225, 230, 255}, Align::Right);
    }
    // The title over the wheel, black on white.
    const float titleW = shvi::ui::TextWidth(title, 0.52f * s, font::Bold, shvi::ui::Style{}) + 0.022f;
    const float titleY = cy - 0.570f * s;
    rect(cx - 0.5f * titleW, titleY, titleW, 0.046f * s, {245, 245, 245, 255});
    out.push_back({DrawCmd::Text, cx, titleY + 0.007f * s, 0, 0, {14, 14, 18, 255}, title, 0.52f * s, font::Bold, Align::Center});
    if (chosen < 0 || chosen >= static_cast<int>(slots.size())) return;
    const Slot& s0 = slots[chosen];
    const float room = 0.42f * s / kAspect;
    append_text(out, cx, cy - 0.040f * s, shvi::ui::FitText(s0.name, room, 0.60f * s, font::Bold, shvi::ui::Style{}), 0.60f * s,
                s0.filled ? kWhite : kDim, Align::Center);
    if (s0.inHand) append_text(out, cx, cy + 0.012f * s, inHand, 0.48f * s, {165, 165, 170, 255}, Align::Center);
}

// The weapon in hand at the top right of the player's picture, as the game's: the rounds, magazine in white and
// reserve in grey, above the weapon.
inline void append_ammo(DrawList& out, coop_inventory::Kind kind, const std::string& clip, const std::string& reserve, float w) {
    const float right = w - 0.0175f, y = 0.024f;
    const float reserveW = reserve.empty() ? 0.0f : shvi::ui::TextWidth(reserve, 0.60f, font::Bold, shvi::ui::Style{}) + 0.009f;
    if (!reserve.empty()) append_text(out, right, y, reserve, 0.60f, {170, 170, 175, 255}, Align::Right);
    append_text(out, right - reserveW, y, clip, 0.60f, kWhite, Align::Right);
    append_picture(out, kind, false, right - 0.017f, 0.083f, 0.034f, true);
}

// A few words at the left of the picture, as the game tells what was picked up.
// A player's own map: places from -1 to 1 round them, x east and y north.
struct MapView {
    struct Road { float x, y, w, h; };
    struct Mark { float x, y; Color color; };
    std::vector<Road> roads;
    std::vector<Mark> marks;  // held at the edge when outside
    float headX = 0, headY = 1;
};

// At the bottom left; answers its top edge.
inline float append_map(DrawList& out, const MapView& map, float h, float scale) {
    const float w = 0.20f * scale, tall = 0.24f * scale, left = 0.030f, top = h - 0.040f - tall;
    // One length on both axes: the width shows the whole reach.
    const float ux = 0.5f * w, uy = ux * kAspect, cx = left + 0.5f * w, cy = top + 0.5f * tall;
    const auto rect = [&](float x0, float y0, float x1, float y1, Color c) {
        x0 = std::max(x0, left), y0 = std::max(y0, top), x1 = std::min(x1, left + w), y1 = std::min(y1, top + tall);
        if (x1 > x0 && y1 > y0) out.push_back({DrawCmd::Rect, x0, y0, x1 - x0, y1 - y0, c, {}});
    };
    rect(left, top, left + w, top + tall, {22, 26, 34, 205});
    for (const auto& r : map.roads)
        rect(cx + r.x * ux, cy - (r.y + r.h) * uy, cx + (r.x + r.w) * ux, cy - r.y * uy, {150, 156, 168, 230});
    const float mx = 0.0042f, my = mx * kAspect;
    for (const auto& m : map.marks) {
        const float x = std::clamp(cx + m.x * ux, left + mx, left + w - mx), y = std::clamp(cy - m.y * uy, top + my, top + tall - my);
        rect(x - mx, y - my, x + mx, y + my, {0, 0, 0, 220});
        rect(x - 0.72f * mx, y - 0.72f * my, x + 0.72f * mx, y + 0.72f * my, m.color);
    }
    // The player, and a trail of points the way they face.
    for (int k = 4; k >= 0; --k) {
        const float s = (k ? 0.5f - 0.08f * k : 1.0f) * mx, x = cx + map.headX * 0.0048f * k, y = cy - map.headY * 0.0048f * k * kAspect;
        rect(x - s, y - s * kAspect, x + s, y + s * kAspect, kWhite);
    }
    return top;
}

// What the interaction button does here, at the bottom right as the game's own: the words, then the button.
inline void append_prompt(DrawList& out, const std::string& button, const std::string& text, float w, float h) {
    const float right = w - 0.030f, y = h - 0.095f, key = 0.0235f;  // "Y" or "L1"
    const float width = shvi::ui::TextWidth(text, 0.36f, font::Bold, shvi::ui::Style{});
    out.push_back({DrawCmd::Rect, right - key - width - 0.024f, y, width + key + 0.030f, 0.046f, {8, 8, 14, 170}, {}});
    out.push_back({DrawCmd::Rect, right - key, y + 0.004f, key, 0.038f, {240, 240, 245, 255}, {}});
    out.push_back({DrawCmd::Text, right - 0.5f * key, y + 0.010f, 0, 0, {15, 15, 20, 255}, button, 0.36f, font::Bold, Align::Center});
    out.push_back({DrawCmd::Text, right - key - 0.010f, y + 0.010f, 0, 0, kWhite, text, 0.36f, font::Bold, Align::Right});
}

inline void append_notice(DrawList& out, const std::string& text, float h, float fade) {
    const auto alpha = static_cast<std::uint8_t>(std::clamp(fade, 0.0f, 1.0f) * 200.0f);
    const float width = shvi::ui::TextWidth(text, 0.32f, font::Bold, shvi::ui::Style{}) + 0.024f;
    const float y = h - 0.16f;
    out.push_back({DrawCmd::Rect, 0.030f, y, width, 0.042f, {8, 8, 14, alpha}, {}});
    out.push_back({DrawCmd::Rect, 0.030f, y, 0.0022f, 0.042f, {kPink.r, kPink.g, kPink.b, alpha}, {}});
    out.push_back({DrawCmd::Text, 0.042f, y + 0.009f, 0, 0, {255, 255, 255, static_cast<std::uint8_t>(std::min(255, alpha + 55))},
                   text, 0.32f, font::Bold, Align::Left});
}

}  // namespace coop_wheel
