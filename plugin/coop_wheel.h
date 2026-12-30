// SPDX-License-Identifier: GPL-3.0-or-later
// The second player's weapon wheel and ammunition, laid out as the game shows the first player's: a dark ring
// of eight kinds of weapon, the one pointed at lit, its name and ammunition in the middle. The overlay draws
// rectangles and text only: the ring is made of thin rows, the weapons are plain silhouettes of our own.
#pragma once

#include "coop_inventory.h"

#include <shvi/vi_ui.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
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
inline constexpr Color kWhite{255, 255, 255, 255}, kDim{255, 255, 255, 120}, kPink{255, 92, 158, 255};

// The slot a stick points at, clockwise from the top.
inline int slot_at(float right, float up) {
    const int s = static_cast<int>(std::lround(std::atan2(right, up) * kSlots / (2.0f * kPi)));
    return (s % kSlots + kSlots) % kSlots;
}

// Silhouettes in a box 1 wide and 0.5 tall, the muzzle on the right: x, y, w, h.
struct Bar { float x, y, w, h; };
inline std::vector<Bar> shape(coop_inventory::Kind kind) {
    using coop_inventory::Kind;
    switch (kind) {
    case Kind::Melee:   return {{0.12f, 0.20f, 0.20f, 0.09f}, {0.32f, 0.16f, 0.03f, 0.17f}, {0.35f, 0.20f, 0.50f, 0.07f}};
    case Kind::Pistol:  return {{0.25f, 0.10f, 0.50f, 0.12f}, {0.27f, 0.22f, 0.13f, 0.22f}, {0.40f, 0.22f, 0.10f, 0.05f}};
    case Kind::Smg:     return {{0.18f, 0.12f, 0.50f, 0.13f}, {0.68f, 0.16f, 0.14f, 0.05f}, {0.28f, 0.25f, 0.10f, 0.15f},
                                {0.48f, 0.25f, 0.08f, 0.21f}, {0.06f, 0.14f, 0.12f, 0.05f}};
    case Kind::Rifle:   return {{0.02f, 0.15f, 0.20f, 0.13f}, {0.22f, 0.13f, 0.44f, 0.11f}, {0.66f, 0.16f, 0.32f, 0.04f},
                                {0.32f, 0.24f, 0.08f, 0.14f}, {0.47f, 0.24f, 0.09f, 0.19f}, {0.34f, 0.08f, 0.16f, 0.03f}};
    case Kind::Sniper:  return {{0.00f, 0.18f, 0.22f, 0.13f}, {0.22f, 0.18f, 0.34f, 0.08f}, {0.56f, 0.20f, 0.44f, 0.03f},
                                {0.28f, 0.08f, 0.24f, 0.06f}, {0.30f, 0.26f, 0.07f, 0.12f}};
    case Kind::Heavy:   return {{0.02f, 0.15f, 0.18f, 0.12f}, {0.20f, 0.11f, 0.46f, 0.16f}, {0.66f, 0.16f, 0.32f, 0.05f},
                                {0.36f, 0.27f, 0.20f, 0.16f}, {0.78f, 0.21f, 0.03f, 0.22f}};
    case Kind::Shotgun: return {{0.02f, 0.18f, 0.24f, 0.13f}, {0.26f, 0.15f, 0.22f, 0.11f}, {0.48f, 0.15f, 0.48f, 0.04f},
                                {0.54f, 0.20f, 0.24f, 0.06f}};
    default:            return {{0.41f, 0.05f, 0.18f, 0.40f}, {0.30f, 0.16f, 0.40f, 0.18f}};  // a cross: first aid
    }
}

inline void append_shape(DrawList& out, coop_inventory::Kind kind, float cx, float cy, float width, Color color) {
    const float height = width * kAspect;  // so the box is square on the screen
    for (const Bar& b : shape(kind))
        out.push_back({DrawCmd::Rect, cx + (b.x - 0.5f) * width, cy + (b.y - 0.25f) * height, b.w * width, b.h * height, color, {}});
}

inline void append_text(DrawList& out, float x, float y, const std::string& text, float scale, Color color, Align align) {
    out.push_back({DrawCmd::Text, x + 0.0010f, y + 0.0018f, 0, 0, {0, 0, 0, 190}, text, scale, font::Bold, align});
    out.push_back({DrawCmd::Text, x, y, 0, 0, color, text, scale, font::Bold, align});
}

// The rows of the ring part between the angles a0 and a1 (radians, clockwise from the top), of radius 1:
// x0, x1, y0, height. Worked out once for each part: the wheel has seventeen.
struct Row { float x0, x1, y, h; };
inline const std::vector<Row>& sector_rows(float inner, float a0, float a1) {
    struct Part { float inner, a0, a1; std::vector<Row> rows; };
    static std::vector<std::unique_ptr<Part>> parts;
    for (const auto& p : parts)
        if (std::fabs(p->inner - inner) < 1e-4f && p->a0 == a0 && p->a1 == a1) return p->rows;
    constexpr int kRows = 180, kSteps = 720;
    const float row = 2.0f / kRows, step = 2.0f / kSteps, middle = 0.5f * (a0 + a1), reach = 0.5f * (a1 - a0);
    auto part = std::make_unique<Part>(Part{inner, a0, a1, {}});
    for (int r = 0; r < kRows; ++r) {
        const float y = -1.0f + (r + 0.5f) * row;
        int from = -1;
        for (int s = 0; s <= kSteps; ++s) {
            const float x = -1.0f + (s + 0.5f) * step, d = std::hypot(x, y);
            const bool in = s < kSteps && d >= inner && d <= 1.0f &&
                std::fabs(std::remainder(std::atan2(x, -y) - middle, 2.0f * kPi)) <= reach;
            if (in && from < 0) from = s;
            if (!in && from >= 0) {
                part->rows.push_back({-1.0f + from * step, -1.0f + s * step, y - 0.5f * row, row});
                from = -1;
            }
        }
    }
    parts.push_back(std::move(part));
    return parts.back()->rows;
}

inline void append_sector(DrawList& out, float cx, float cy, float inner, float outer, float a0, float a1, Color color) {
    for (const Row& r : sector_rows(inner / outer, a0, a1))
        out.push_back({DrawCmd::Rect, cx + r.x0 * outer / kAspect, cy + r.y * outer, (r.x1 - r.x0) * outer / kAspect, r.h * outer, color, {}});
}

struct Slot {
    bool filled = false;
    std::string name;   // of the weapon shown there
    std::string ammo;   // "30 / 120", or a count
    int index = 0, count = 0;
};

// `w`, `h`: the player's picture in design units.
inline void append_wheel(DrawList& out, const std::vector<Slot>& slots, int chosen, float w, float h) {
    const float cx = 0.5f * w, cy = 0.5f * h;
    const float outer = std::min(0.43f * h, 0.45f * w * kAspect) * (h > 1.5f ? 0.78f : 0.95f), inner = 0.54f * outer;
    const float half = kPi / kSlots;
    out.push_back({DrawCmd::Rect, 0, 0, w, h, {6, 6, 12, 105}, {}});
    for (int i = 0; i < kSlots && i < static_cast<int>(slots.size()); ++i) {
        const float a = i * 2.0f * half;
        const bool on = i == chosen;
        append_sector(out, cx, cy, inner, outer, a - half + 0.018f, a + half - 0.018f,
                      on ? Color{255, 255, 255, 60} : Color{12, 12, 20, 185});
        if (on) append_sector(out, cx, cy, outer * 1.012f, outer * 1.045f, a - half + 0.018f, a + half - 0.018f, kPink);
        const float r = 0.5f * (inner + outer);
        const float x = cx + std::sin(a) * r / kAspect, y = cy - std::cos(a) * r;
        append_shape(out, static_cast<coop_inventory::Kind>(i), x, y, 0.20f * outer, slots[i].filled ? kWhite : Color{255, 255, 255, 45});
        if (slots[i].count > 1)
            append_text(out, x, y + 0.115f * outer, std::to_string(slots[i].index + 1) + "/" + std::to_string(slots[i].count),
                        0.32f, on ? kWhite : kDim, Align::Center);
    }
    if (chosen < 0 || chosen >= static_cast<int>(slots.size())) return;
    const Slot& s = slots[chosen];
    const float room = 1.6f * inner / kAspect;
    append_text(out, cx, cy - 0.055f, shvi::ui::FitText(s.name, room, 0.54f, font::Bold, shvi::ui::Style{}), 0.54f,
                s.filled ? kWhite : kDim, Align::Center);
    if (!s.ammo.empty()) append_text(out, cx, cy + 0.010f, s.ammo, 0.46f, s.filled ? kPink : kDim, Align::Center);
}

// The weapon in hand at the top right of the player's picture: magazine in white, reserve in grey.
inline void append_ammo(DrawList& out, coop_inventory::Kind kind, const std::string& clip, const std::string& reserve, float w) {
    const float right = w - 0.030f, y = 0.045f;
    const float reserveW = reserve.empty() ? 0.0f : shvi::ui::TextWidth(reserve, 0.40f, font::Bold, shvi::ui::Style{}) + 0.008f;
    if (!reserve.empty()) append_text(out, right, y + 0.006f, reserve, 0.40f, {205, 205, 210, 210}, Align::Right);
    append_text(out, right - reserveW, y, clip, 0.52f, kWhite, Align::Right);
    const float clipW = shvi::ui::TextWidth(clip, 0.52f, font::Bold, shvi::ui::Style{});
    append_shape(out, kind, right - reserveW - clipW - 0.045f, y + 0.022f, 0.060f, kWhite);
}

// A few words at the left of the picture, as the game tells what was picked up.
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
