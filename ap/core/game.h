// SPDX-License-Identifier: GPL-3.0-or-later
// An Archipelago slot inside the running game (steps 3 and 4), without any
// networking: which of the slot's locations the player has found, and the
// delivery of received items.
//
// Finding a location:
// - chests, money chests and fight rewards: the object's done flag (the word
//   in its record) reads FFh;
// - people (NPC checks) and joins: the byte the catalog names, as the
//   randomizer's session reads it;
// - story gifts and buried items: the game adds their item with 00:279F (a
//   buried item returning to 00:28C2, a gift from anywhere but a chest or a
//   shop list); the location is the one whose carry check (00:282E) last
//   asked for that item (carry_check()), else the slot's unfound gift (or
//   buried item) holding that item. These locations only ever hold this
//   slot's own items (the apworld's rule).
// - shop slots: the row chosen at 00:2BE6 (its image offset), confirmed when
//   the shop list adds the item (00:279F returning to 00:2C22). Shop slots
//   also hold only this slot's own items.
//
// Delivering: the save counts the received items it has been given (two
// bytes at 00:C6D9, in the save's free tail), so the items after that count
// are delivered one per exploration wait: an item into the bag (waiting while
// the bag is full, with the randomizer's "Bag full" note), meseta into the
// purse, experience to the party (levels at once, then the game's refresh),
// a Progressive Companion as the ALLY item, which the randomizer's session
// turns into the next companion. An item the game already gave in place
// (found by this slot at one of its locations holding that very content: an
// item link group's item, or with Remote Items an item kept in place) is
// counted without being given again.
#pragma once
#include "ap/core/state.h"
#include "rando/session.h"
#include <array>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace psmodern::ap {
namespace save_tail {
inline constexpr std::uint16_t received=0xC6D9;   // 2 bytes, little-endian: received items given to this save
inline constexpr std::uint16_t own_given=0xC6DB;  // 2 bytes: SlotState::taken entries given to this save
}

class Game {
public:
    // catalog and image: the English cartridge's when present (as the
    // randomizer's session). names_pt: the Brazilian cartridge's item names.
    Game(rando::Catalog catalog, rando::Placement placement, Delivery delivery, int player,
         std::span<const std::uint8_t> image, const std::array<std::string,65>* names_pt=nullptr);

    // 00:279F is about to add `item`, returning to `back`. The location it
    // finds, if any (not yet in `state`), and whether the add is to be skipped
    // (an item number of 0 is never added).
    // A stand-in's add is always skipped (the game never carries it); with
    // Local Items one standing for the slot's own content queues that
    // content for the next wait.
    // location: the gift, buried item or shop row found; taken: a stand-in
    // whose own content the client is to give (append it to SlotState::taken).
    struct Add { std::optional<std::uint16_t> location; bool skip=false; std::optional<std::uint16_t> taken; };
    Add adding(std::uint16_t back, std::uint8_t item, const SlotState& state, const rando::Ram& ram);
    // 00:282E asks whether the party carries `item`, returning to `back`. At a
    // gift's or buried item's carry check (Location::carry_checks) for the
    // item placed there, the location is remembered for adding(); true while
    // it is not yet found and the party carries the item: the game is to give
    // it anyway, so the location is sent (a filler carried already, a second
    // Laconian Pot). Found, the spot asks as in the cartridge.
    bool carry_check(std::uint16_t back, std::uint8_t item, const SlotState& state, const rando::Ram& ram);
    // Tajim's reward checks Noah's armour ($C43B) before the carry check
    // (01:5438): an equipped item is not in the bag, and he refuses at once. True
    // while his location holds `item`, is not yet found and Noah wears it: the
    // client lets the carry check answer instead (the location is remembered for
    // adding(), as carry_check() does).
    bool worn_check(std::uint8_t item, const SlotState& state, const rando::Ram& ram);
    // A state from before SlotState::taken was kept: the found stand-ins with
    // own content, by location, so a save that never got them is given them.
    void list_taken(SlotState& state) const;
    // Where the party is, for trackers: "dungeon:<floor>:<cell>" (the floor
    // number at $C30D, the cell at $C30C) while walking or loading a dungeon
    // floor (mode 0Ah/0Bh at $C202); the cell tells apart the dungeons that
    // share a floor (Link::place keeps the cell of arrival on the floor);
    // "map:<area>:<location>" ($C308, $C309) on a map, in a town or on a road
    // (modes 08h, 09h, 0Eh, 0Fh); empty anywhere else (a battle, a scene, a
    // menu), where the last place stands. Areas: 0 Palma, 1 Motavia, 2
    // Dezoris; 4 to 10 the towns' areas (00:0DC1).
    static std::string place_of(const rando::Ram& ram);
    // The tone an item's name is shown in (slot.h): for what a location holds,
    // its scouted flags; for an item of this game, the flags it arrived with
    // or those of the slot's own locations holding it. Tone::none when the
    // server has not told.
    Tone location_tone(std::uint16_t location, const SlotState& state) const;
    Tone item_tone(std::int64_t item, const SlotState& state) const;
    // 00:2BE6: the chosen shop row's item byte, as an image offset when the
    // row is in the cartridge.
    void shop_choice(std::optional<std::uint32_t> row, std::uint8_t item);
    // A shop row chosen but not bought is forgotten once the party walks again
    // (place_of() names a place): it must not name later chests or gifts.
    void walking(const rando::Ram& ram) { if(!place_of(ram).empty()) shop_row_.reset(); }
    // After shop_choice: a note refusing the sale when the row is a stand-in
    // whose location is already found (it is bought once).
    std::optional<std::string> refused_sale(const SlotState& state, bool portuguese) const;
    // The shop slot last chosen, until its add.
    std::optional<std::uint16_t> chosen_row() const { return shop_row_; }
    // The slot's locations the RAM shows done and `state` does not have yet,
    // and those adding() found since the last call.
    std::vector<std::uint16_t> found(const rando::Ram& ram, const SlotState& state);

    // What a stand-in is called (full name): the item it stands for, from the
    // state (another player's, once named, or the slot's own); "AP ITEM"
    // while unknown.
    std::string stand_in_label(std::uint16_t location, const SlotState& state, bool portuguese) const;
    // The location whose object (chest or fight) the game last took up: the
    // pending done flag (C2E1) as a location of the slot.
    std::optional<std::uint16_t> pending_object(const rando::Ram& ram) const;
    // The shop slots of the shop the scene byte (C2DB) picks, as the image
    // offsets of their item bytes with their locations.
    std::vector<std::pair<std::uint32_t,std::uint16_t>> shop_rows(const rando::Ram& ram) const;
    // Every stand-in shop row: its item byte's image offset and location.
    std::vector<std::pair<std::uint32_t,std::uint16_t>> stand_in_rows() const;
    // Every shuffled shop row (its item byte's image offset) and its location.
    std::vector<std::pair<std::uint32_t,std::uint16_t>> shop_slots() const;
    // The cartridge item a shuffled location shows (the stand-in, the EXP or
    // companion placeholder, or its own item); 0 for meseta or none.
    unsigned shown_item(std::uint16_t location) const;
    bool stand_in_at(std::uint16_t location) const;

    // At an exploration wait: delivers the next received item, if any.
    rando::Session::Result deliver(rando::Ram& ram, const SlotState& state, bool portuguese, std::uint64_t frame);
    // How many received items this save has been given.
    static unsigned given(const rando::Ram& ram);

    // Names for notes: one of this game's items (by AP ID), in English or Portuguese.
    std::string item_name(std::int64_t item, bool portuguese) const;

    // Hints (with NPC checks). A message started through 01:575A: a hint
    // person's telling is kept until take_told() hands it over.
    void heard(std::uint16_t message);
    std::vector<std::uint16_t> take_told();
    // "Hint: <item> is in <place>." for this slot's world (the location's
    // region, as the randomizer's hints say), "Hint: <item> is in <player>'s
    // world: <location>." for another.
    std::string hint_text(const SlotState::Hint& hint, const SlotState& state, bool portuguese) const;
    const rando::Catalog& catalog() const { return catalog_; }
    const rando::Placement& placement() const { return placement_; }
    bool in_slot(std::uint16_t location) const;
    // Whether a received item is one the game already gave in place: found
    // by this slot at one of its locations whose placed content is that item.
    bool given_in_place(const ReceivedItem& r) const;
private:
    std::optional<std::size_t> index_of(std::uint16_t id) const;
    std::string name(rando::ItemId id, bool portuguese) const;
    std::optional<std::uint8_t> found_sound(const rando::Ram& ram) const;
    bool give_experience(rando::Ram& ram, unsigned xp, rando::Session::Result& result, bool portuguese) const;

    rando::Catalog catalog_;
    rando::Placement placement_;
    Delivery delivery_;
    int player_;
    std::array<std::string,65> names_pt_{};
    // `locked` marks a chest the new game starts as done (00:0603: the
    // Compass and Dungeon Key chests), which an event opens later.
    struct Flagged { std::uint16_t location; std::uint16_t flag; bool when_zero; bool chest; bool locked=false; };
    std::vector<Flagged> flagged_;                   // chests, fights, people and joins of the slot
    std::vector<std::uint16_t> events_;              // gifts, buried items and shop slots found by adding()
    std::map<std::uint16_t,std::uint16_t> gives_;    // a gift's call to 00:279F: its return address -> the gift
    std::optional<std::uint16_t> shop_row_;          // the shop slot chosen at 00:2BE6
    std::optional<std::uint16_t> asked_;             // the gift or buried item whose carry check asked last
    bool unfound(std::uint16_t location, const SlotState& state) const;
    std::vector<std::uint16_t> told_;                // hint people heard since take_told()
    unsigned shop_tables_=0;                         // 00:38F9's operand: the shop lists in bank 3
    std::array<std::array<std::uint16_t,31>,4> thresholds_{};
    std::uint64_t full_notice_frame_=0;
    bool full_notice_shown_=false;
};
}
