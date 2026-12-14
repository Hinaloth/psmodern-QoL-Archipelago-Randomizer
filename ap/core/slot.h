// SPDX-License-Identifier: GPL-3.0-or-later
// What an Archipelago slot is to PSModern, without any networking: the IDs
// the apworld gives locations and items, the slot data it sends, and the
// randomizer placement a slot turns into. The apworld (ap/apworld/psmodern)
// mirrors every rule here; its tests and the client's check them against
// each other.
#pragma once
#include "rando/catalog.h"
#include "rando/generator.h"
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace psmodern::ap {
// The apworld's IDs: a location is base_id + its catalog ID; an item is
// base_id + its item number, + 0x100 for a Progressive Companion, + 0x101 for
// Nothing, + 0x10000 + the amount for meseta, + 0x20000 + the amount for XP.
inline constexpr std::int64_t base_id=0x50530000;
inline constexpr std::int64_t companion_offset=0x100, nothing_offset=0x101, money_offset=0x10000, xp_offset=0x20000;
// The slot data's format (data.py FORMAT), raised when its meaning changes.
inline constexpr int slot_format=4;   // 4: link_groups; 3: fight rewards, gifts, buried items and shops hold only own items
inline constexpr const char* game_name="Phantasy Star (PSModern)";

// The catalog written as the apworld's data (data.py without its header),
// and its fingerprint: FNV-1a 64 of that text, in lowercase hex. The apworld
// sends the fingerprint of the data it was built from; a client whose own
// catalog differs refuses the slot.
std::string catalog_data(const rando::Catalog& catalog);
std::string fingerprint(const rando::Catalog& catalog);

// A PSModern item's content in a placement, or nothing when the ID is not one.
std::optional<rando::Content> content_of(std::int64_t item);

enum class Delivery : std::uint8_t { local_items, remote_items };
struct Slot {
    rando::Settings settings;
    Delivery delivery=Delivery::local_items;
    // The item link groups the slot is in: their items count as its own in
    // its game (given in place; the server's copy is counted as given).
    std::set<int> link_groups;
    // With NPC checks: what each hint person tells (the apworld's choice).
    struct Hint {
        std::uint16_t person=0;     // the person's catalog ID
        int player=0;               // whose world holds the item
        std::int64_t location=0;    // its AP location ID there
        std::int64_t item=0;        // the item, one of this slot's (AP ID)
        bool operator==(const Hint&) const = default;
    };
    std::vector<Hint> hints;
};
// The hints alone from slot data (JSON text); none when it has none.
std::vector<Slot::Hint> read_slot_hints(const std::string& json);
// The slot's settings from its slot data (JSON text). The settings' seed is
// the number given; it only names the slot in the spoiler. Throws
// std::runtime_error, with a message for the player, when the slot data is
// not a PSModern slot's, is of another format, or was made from another
// catalog.
Slot read_slot_data(const std::string& json, const rando::Catalog& catalog, std::uint64_t seed);

// What the server says sits at one of the slot's locations.
struct Scouted {
    std::int64_t item=0;
    int player=0;
};
// The kinds of location that hold only the slot's own items, kept in place
// even with Remote Items: the randomizer's patch writes an item number there
// (fight rewards, gifts, buried items, shop slots), so a stand-in of nothing
// cannot stand there, and the game finds gifts, buried items and sales by
// the item they add. The apworld's rule (locations.KEPT_IN_PLACE) matches.
bool kept_in_place(rando::LocationKind kind);

// The slot as the randomizer's placement: each scouted location (keyed by
// catalog ID) holds the slot's own item (or one of its item link groups'), or
// nothing when the item is another
// player's or, with Remote Items, when the location is a chest, a money chest,
// a person or a join (the kept_in_place() kinds hold only the slot's own items
// and keep them); the locations the slot does not have keep their original
// content. The same file the apworld
// writes (placement.py placement_text).
rando::Placement build_placement(const rando::Catalog& catalog, const Slot& slot,
                                 const std::map<std::uint16_t,Scouted>& scouted, int own_player);

// A folder name for a slot: the room's seed name and the slot's name, with
// anything but letters, digits, '-' and '_' replaced by '_'.
std::string folder_name(const std::string& seed_name, const std::string& slot_name);
// A settings seed for the spoiler, from the room's seed name (ten digits at most).
std::uint64_t seed_number(const std::string& seed_name);
}
