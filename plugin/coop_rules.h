// SPDX-License-Identifier: GPL-3.0-or-later
// Co-op rules chosen in the menu, kept in coop-rules.ini next to coop-input.cfg.
// Same keys and values as 4PlayersCoop's coop.ini, so a copied file keeps its meaning.
#pragma once

#include "coop_aim.h"
#include "coop_health.h"
#include "twinport_i18n.h"

#include <cstdlib>
#include <string>

namespace coop_rules {

struct Rules {
    bool friendlyFire = false;
    bool unlimitedAmmo = false;
    bool autoRevive = false;
    bool markers = true;
    coop_health::Mode healthBars = coop_health::kDefaultMode;
    // Shared camera: on when a second player joins, Smart style unless the player chose otherwise.
    bool dynamicCamera = true;
    int cameraStyle = 1;  // index in kCameraStyles, same order as CoopCamera::Style
    coop_aim::Mode aimMode = coop_aim::Mode::Auto;  // players 2 to 4
    int audioFrom = 2;      // the sound in split screen: 0 player 1, 1 player 2, 2 both
    bool realGuns = false;  // the game's own Jason or Lucia as player 2 may be given found guns: it replaces theirs
    int mapScale = 100;     // both players' maps in split screen, percent
    bool rideRecentre = false;  // player 2's camera goes back behind their car by itself
    bool steadyLight = false;   // a test: the light's history kept per player (the runner's exposure_lux)
    bool operator==(const Rules& o) const {
        return friendlyFire == o.friendlyFire && unlimitedAmmo == o.unlimitedAmmo && autoRevive == o.autoRevive &&
               markers == o.markers && healthBars == o.healthBars && dynamicCamera == o.dynamicCamera &&
               cameraStyle == o.cameraStyle && aimMode == o.aimMode && audioFrom == o.audioFrom && realGuns == o.realGuns && mapScale == o.mapScale &&
               rideRecentre == o.rideRecentre && steadyLight == o.steadyLight;
    }
};

inline constexpr const char* kCameraStyles[] = {"classic", "smart", "aerial"};
inline constexpr const char* kAudioFrom[] = {"player1", "player2", "both"};

inline bool parse_switch(const std::string& value, bool fallback) {
    if (value == "on" || value == "1" || value == "true") return true;
    if (value == "off" || value == "0" || value == "false") return false;
    return fallback;
}

inline Rules parse(const std::string& text) {
    Rules rules;
    const auto values = twinport_i18n::parse(text);
    const auto get = [&](const char* key) {
        const auto it = values.find(key);
        return it == values.end() ? std::string{} : it->second;
    };
    rules.friendlyFire = parse_switch(get("friendly_fire"), rules.friendlyFire);
    rules.unlimitedAmmo = parse_switch(get("infinite_ammo"), rules.unlimitedAmmo);
    rules.markers = parse_switch(get("markers"), rules.markers);
    const auto revive = get("clone_revive");
    rules.autoRevive = revive == "auto" ? true : revive == "manual" ? false : rules.autoRevive;
    rules.healthBars = coop_health::parse(get("health_bars"));
    rules.dynamicCamera = parse_switch(get("dynamic_camera"), rules.dynamicCamera);
    for (int i = 0; i < 3; ++i)
        if (get("camera_style") == kCameraStyles[i]) rules.cameraStyle = i;
    for (int i = 0; i < 3; ++i)
        if (get("audio_from") == kAudioFrom[i]) rules.audioFrom = i;
    if (const int scale = std::atoi(get("map_scale").c_str()); scale >= 50 && scale <= 150) rules.mapScale = scale;
    rules.rideRecentre = parse_switch(get("car_camera_recentres"), rules.rideRecentre);
    rules.steadyLight = parse_switch(get("steady_light"), rules.steadyLight);
    rules.realGuns = parse_switch(get("real_characters_take_guns"), rules.realGuns);
    for (int i = 0; i < 3; ++i) {
        if (get("aim_assist") == coop_aim::kLegacyKeys[i]) rules.aimMode = static_cast<coop_aim::Mode>(i);
        if (get("aim_mode") == coop_aim::kModeKeys[i]) rules.aimMode = static_cast<coop_aim::Mode>(i);
    }
    return rules;
}

inline std::string serialize(const Rules& rules) {
    const auto on = [](bool value) { return value ? "on" : "off"; };
    return std::string("# TwinPort co-op rules, written by the in-game menu\n") +
           "friendly_fire = " + on(rules.friendlyFire) + "\n" +
           "infinite_ammo = " + on(rules.unlimitedAmmo) + "\n" +
           "clone_revive = " + (rules.autoRevive ? "auto" : "manual") + "\n" +
           "health_bars = " + coop_health::keys[static_cast<std::size_t>(rules.healthBars)] + "\n" +
           "markers = " + on(rules.markers) + "\n" +
           "dynamic_camera = " + on(rules.dynamicCamera) + "\n" +
           "camera_style = " + kCameraStyles[rules.cameraStyle] + "\n" +
           "audio_from = " + kAudioFrom[rules.audioFrom] + "\n" +
           "map_scale = " + std::to_string(rules.mapScale) + "\n" +
           "car_camera_recentres = " + on(rules.rideRecentre) + "\n" +
           "steady_light = " + on(rules.steadyLight) + "\n" +
           "real_characters_take_guns = " + on(rules.realGuns) + "\n" +
           "aim_mode = " + coop_aim::kModeKeys[static_cast<int>(rules.aimMode)] + "\n";
}

}  // namespace coop_rules
