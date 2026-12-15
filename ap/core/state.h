// SPDX-License-Identifier: GPL-3.0-or-later
// What an Archipelago slot keeps on disk beside its saves (state.txt), so
// nothing is lost while the server is out of reach, across any number of
// restarts:
//
// - found: every location of the slot found in play, by catalog ID, and which
//   of them the server has confirmed. The rest are the checks still to send.
// - received: the slot's list of received items, in the server's order. A
//   save remembers how many it has been given (the save tail), so the items
//   after that count are the ones still to deliver: a full bag, an offline
//   start and an older save all simply wait on this list.
// - the names notes need while offline: players and the items other players
//   get from this slot's locations.
// - the hints the slot's people tell, and which people have told theirs.
// - whether the goal is reached, and whether the server knows.
//
// The file is rewritten whole (to a temporary, then renamed) on every change.
#pragma once
#include "ap/core/slot.h"
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace psmodern::ap {
// Received items are always this game's (the game names them).
struct ReceivedItem {
    std::int64_t item=0;        // the AP item ID
    int player=0;               // who found it (0: the server, a starting item)
    std::int64_t location=0;
    std::optional<unsigned> flags;   // the server's item flags (progression 1, useful 2, trap 4); none from older states
};

struct SlotState {
    std::string seed_name;
    int player=0;
    Delivery delivery=Delivery::local_items;
    std::set<std::uint16_t> found, confirmed;       // catalog IDs
    std::vector<ReceivedItem> received;
    std::map<int,std::string> players;
    // Another player's item at one of this slot's locations: its ID, owner
    // and name (empty until the server's data package has named it).
    struct Placed { std::int64_t id=0; int player=0; std::string name; };
    std::map<std::uint16_t,Placed> placed;
    // The slot's own items at its locations (AP item IDs): what a stand-in
    // there is named after, and what the client gives for it.
    std::map<std::uint16_t,std::int64_t> own;
    // The server's item flags for what each scouted location holds (own or
    // another player's): the colour its name is shown in.
    std::map<std::uint16_t,unsigned> flags;
    // With Local Items, the locations whose own content (behind a stand-in)
    // the client gives, in the order they were taken up; the save counts how
    // many it has been given (save_tail::own_given). taken_listed: the list
    // is kept (a state from before it is rebuilt from the found locations).
    std::vector<std::uint16_t> taken;
    bool taken_listed=false;
    // The slot's hints (from its slot data), each with the name of its
    // location when it is in another world (empty until the server's data
    // package has named it), and the hint people heard so far: their hints
    // are created on the server, again at each connection.
    struct Hint { Slot::Hint hint; std::string location_name; };
    std::vector<Hint> hints;
    std::set<std::uint16_t> told;
    bool goal=false, goal_sent=false;

    // The checks still to send.
    std::vector<std::uint16_t> unsent() const;
    std::string player_name(int n) const;

    std::string text() const;
    static std::optional<SlotState> parse(const std::string& text);
    // Missing file: an empty state. Unreadable file: nullopt.
    static std::optional<SlotState> load(const std::filesystem::path& path);
    // Throws std::runtime_error when the file cannot be written.
    void save(const std::filesystem::path& path) const;
};
}
