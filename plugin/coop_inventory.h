// SPDX-License-Identifier: GPL-3.0-or-later
// The inventory of the players who are not the game's own: the weapons they have found, the ammunition of
// each and their first aid kits, kept by TwinPort in coop-inventory.ini next to coop-input.cfg. The game has
// no way (none known in build 1794606036) to give a character one weapon: only a whole loadout, in place of
// what they carry. So the bag is the player's inventory, and a weapon the character does not hold is brought
// by the loadout known to contain it.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace coop_inventory {

// In the order of the wheel, clockwise from its top.
enum class Kind { Pistol, Smg, Melee, Sniper, Heavy, Shotgun, Rifle, Item, Count };

struct Weapon {
    std::uint32_t hash;
    const char* name;
    Kind kind;
    std::uint32_t loadout;  // a loadout of the scripts seen, or named, to bring it (what comes is checked), 0 none
};

// WEAPONSPEC_* names of nativedb/db/1794606036/names/weapons.tsv.
inline constexpr Weapon kWeapons[] = {
    {0x5875B5DCu, "Klose K17", Kind::Pistol, 0xC9EF4BC7u},
    {0x58A6DAA2u, "Klose K17 MCD", Kind::Pistol, 0},
    {0x362C337Eu, "Girardi ES9", Kind::Pistol, 0x80F1D872u},
    {0xB46F4EFEu, "Girardi ES18", Kind::Pistol, 0},
    {0x63701876u, "Duke 1922", Kind::Pistol, 0},
    {0x29EB8AE0u, "Kalinga .50", Kind::Pistol, 0},
    {0xA0F6D6A7u, "Nipper .38", Kind::Pistol, 0},
    {0x9FCAD864u, "Schlamm DRX", Kind::Pistol, 0},
    {0x63900E61u, "Mustang .357", Kind::Pistol, 0xA0C88F2Du},
    {0xB0942FB7u, "Hawk & Little .38", Kind::Pistol, 0xA87C1F7Fu},
    {0x40C2BFB8u, "Wortham WCR1", Kind::Pistol, 0x4BD78A34u},
    {0xA96D4140u, "Scorpio Akulus", Kind::Pistol, 0},
    {0x796A1F2Au, "Hawk & Little Morgan", Kind::Pistol, 0},
    {0x9B877501u, "Vom Feuer VF5", Kind::Smg, 0xC0F8999Au},
    {0xEDDA1BF8u, "Vom Feuer VF5C", Kind::Smg, 0},
    {0x78F78BADu, "AdB PD-90", Kind::Smg, 0},
    {0x42A2194Au, "Schlamm DW-9", Kind::Smg, 0},
    {0x5EA6E528u, "BZI Vatra", Kind::Smg, 0},
    {0x817F229Bu, "Zhang Wu Type 9", Kind::Smg, 0},
    {0x241C85A2u, "Wortham W-10", Kind::Smg, 0xD8EB8674u},
    {0x3B209582u, "Deever Tech DSG", Kind::Smg, 0x6484B32Eu},
    {0x298D4E30u, "Duke 556", Kind::Rifle, 0x0541F4BDu},
    {0x5DD5E66Du, "Kozlov KZ-59", Kind::Rifle, 0xB3D00361u},
    {0x01B42DD9u, "Kozlov Hind", Kind::Rifle, 0x30508893u},
    {0xD20C3144u, "AdB FRA", Kind::Rifle, 0},
    {0x1CDD313Eu, "Hillinger Heathen", Kind::Rifle, 0},
    {0xB371B958u, "Vom Feuer VF-G1", Kind::Rifle, 0},
    {0xE685E32Fu, "Hawk & Little Mediator", Kind::Rifle, 0},
    {0x77080F3Eu, "Wortham W-14", Kind::Rifle, 0},
    {0xACBF3E81u, "Hillinger M306", Kind::Rifle, 0},
    {0xCF339C0Du, "Hillinger M306 TMR", Kind::Rifle, 0},
    {0x5694B416u, "Wortham W-22", Kind::Rifle, 0},
    {0x13A8DC79u, "Laird 350", Kind::Sniper, 0},
    {0xF6F083A9u, "Fairview FF-50", Kind::Sniper, 0},
    {0x3DB03763u, "Shrewsbury SM-69", Kind::Sniper, 0},
    {0xC4E9D4EDu, "Shrewsbury SMS-01", Kind::Sniper, 0},
    {0x2F824957u, "Fairview FF-SR", Kind::Sniper, 0x4995C90Bu},
    {0xD1882243u, "AdB M350", Kind::Heavy, 0x2D58B65Eu},
    {0xF2FB85F4u, "Goodwin LMG 6", Kind::Heavy, 0},
    {0x9A605B86u, "Hillinger Boomer", Kind::Heavy, 0},
    {0x7115D13Au, "Deever Tech GLR40", Kind::Heavy, 0},
    {0x1FEF3CBDu, "Hauners H-AT", Kind::Heavy, 0x232CF73Fu},
    {0xF238661Cu, "Moreland 850", Kind::Shotgun, 0x652D94E1u},
    {0x73C0E6BDu, "Gorse 425", Kind::Shotgun, 0},
    {0xA4C51AAEu, "Girardi Super400", Kind::Shotgun, 0x301C9F50u},
    {0x62315124u, "Kozlov KVGA-12", Kind::Shotgun, 0},
    {0x8A47693Cu, "Goodwin Comshot 12", Kind::Shotgun, 0},
    {0x6EE185ACu, "Longshot", Kind::Shotgun, 0x3A813518u},
    {0xDD26FA33u, "Shortstraw", Kind::Shotgun, 0},
    {0x3A7F4DE1u, "Shrewsbury Drifter", Kind::Shotgun, 0},
    {0xF6A49C8Cu, "Shrewsbury Hobo", Kind::Shotgun, 0},
    {0x2E40179Cu, "Girardi AZ1200", Kind::Shotgun, 0},
    {0x218CBD7Du, "Girardi Verro", Kind::Shotgun, 0},
    {0xED6E6008u, "Machete", Kind::Melee, 0x859497C4u},
    {0x29E48687u, "Baseball Bat", Kind::Melee, 0xB8E29F0Eu},
    {0xA856495Au, "Aluminum Bat", Kind::Melee, 0},
    {0xD5B28DE0u, "Cleaver", Kind::Melee, 0},
    {0xF59F9D17u, "Claw Hammer", Kind::Melee, 0},
    {0x4969611Cu, "Combat Knife", Kind::Melee, 0},
    {0x6B992EEEu, "Hunting Knife", Kind::Melee, 0x87628C8Eu},
    {0x3DEF9F33u, "Switchblade", Kind::Melee, 0},
    {0xE9578D10u, "Brass Knuckles", Kind::Melee, 0},
    {0x25DCBACCu, "Pool Cue", Kind::Melee, 0},
    {0xDC972F17u, "Pipe Wrench", Kind::Melee, 0},
};

inline const Weapon* find(std::uint32_t hash) {
    for (const auto& w : kWeapons)
        if (w.hash == hash) return &w;
    return nullptr;
}

// The weapon itself when a loadout brings it, else the one of its kind that does.
inline const Weapon* bringable(std::uint32_t hash) {
    const Weapon* w = find(hash);
    if (!w || w->loadout) return w;
    for (const auto& other : kWeapons)
        if (other.kind == w->kind && other.loadout) return &other;
    return nullptr;
}

inline constexpr int kMaxFirstAid = 5;
inline constexpr int kMaxAmmo = 999;

struct Entry {
    std::uint32_t weapon = 0;
    int ammo = 0;
    bool carried = false;  // the character holds it now, with this ammunition: not kept in the file
};

struct Bag {
    std::string key;  // whose it is ("p2.lucia"), empty before the first reading
    std::vector<Entry> weapons;
    int firstAid = 0;
    std::uint32_t held = 0;
    bool dirty = false;

    Entry* entry(std::uint32_t weapon) {
        for (auto& e : weapons)
            if (e.weapon == weapon) return &e;
        return nullptr;
    }
    // True for a weapon not in the bag before.
    bool add(std::uint32_t weapon, int ammo) {
        dirty = true;
        ammo = std::clamp(ammo, 0, kMaxAmmo);
        if (Entry* e = entry(weapon)) {
            e->ammo = std::min(kMaxAmmo, e->ammo + ammo);
            return false;
        }
        weapons.push_back({weapon, ammo, false});
        return true;
    }
};

inline std::string serialize(const Bag& bag) {
    char word[48];
    std::snprintf(word, sizeof(word), "aid:%d held:%08X", bag.firstAid, static_cast<unsigned>(bag.held));
    std::string out = word;
    for (const auto& e : bag.weapons) {
        std::snprintf(word, sizeof(word), " %08X:%d", static_cast<unsigned>(e.weapon), e.ammo);
        out += word;
    }
    return out;
}

// Unknown words and weapons are left out: a damaged file never gives more than the list above.
inline Bag parse(const std::string& key, const std::string& text) {
    Bag bag;
    bag.key = key;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t end = std::min(text.find(' ', at), text.size());
        const std::string word = text.substr(at, end - at);
        at = end + 1;
        const std::size_t colon = word.find(':');
        if (colon == std::string::npos) continue;
        const std::string name = word.substr(0, colon);
        const char* value = word.c_str() + colon + 1;
        if (name == "aid") bag.firstAid = std::clamp(std::atoi(value), 0, kMaxFirstAid);
        else if (name == "held") bag.held = static_cast<std::uint32_t>(std::strtoul(value, nullptr, 16));
        else {
            const auto hash = static_cast<std::uint32_t>(std::strtoul(name.c_str(), nullptr, 16));
            if (find(hash) && !bag.entry(hash)) bag.add(hash, std::atoi(value));
        }
    }
    if (!bag.entry(bag.held)) bag.held = 0;
    bag.dirty = false;
    return bag;
}

}  // namespace coop_inventory
