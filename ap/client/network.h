// SPDX-License-Identifier: GPL-3.0-or-later
// The Archipelago client library (apclientpp) behind plain types. It is the
// only file that includes the library, and builds as C++17: the WebSocket
// library under it does not compile as C++20.
#pragma once
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace psmodern::ap {
class Network {
public:
    struct Item { std::int64_t item=0, location=0; int player=0; unsigned flags=0; int index=-1; };
    struct Handlers {
        std::function<void(const std::string&)> socket_error;
        std::function<void()> room_info;
        std::function<void(const std::list<std::string>&)> refused;
        std::function<void(const std::string&)> connected;     // slot data as JSON text
        std::function<void(const std::vector<Item>&)> located;  // answer to scout()
        std::function<void()> disconnected;                     // the socket closed
        // Items for this slot, each with its index in the slot's list
        // (Item::index); a list starting at index 0 is the whole list.
        std::function<void(const std::vector<Item>&)> received;
        std::function<void(const std::vector<std::int64_t>&)> checked;   // locations the server marked
        std::function<void()> names;                             // the data package (item names) arrived
    };
    // server: "host:port", "ws://..." or "wss://..."; without a scheme the
    // library tries both. certificates: a CA bundle, or empty for the system's.
    Network(const std::string& uuid_file, const std::string& game, const std::string& server,
            const std::string& certificates, Handlers handlers);
    ~Network();
    Network(const Network&)=delete;
    Network& operator=(const Network&)=delete;
    // Runs the socket; handlers fire from inside.
    void poll();
    void connect_slot(const std::string& slot, const std::string& password, int items_handling);
    void update_items_handling(int items_handling);
    void scout(const std::vector<std::int64_t>& locations);
    std::string seed_name() const;
    int player() const;
    std::set<std::int64_t> missing_locations() const;
    std::set<std::int64_t> checked_locations() const;
    // Once the slot is connected.
    bool slot_connected() const;
    void check(const std::vector<std::int64_t>& locations);
    void goal();                       // the slot has finished (StatusUpdate GOAL)
    void sync();                       // asks for the whole received list again
    std::string player_name(int player) const;     // "Unknown" before the room's players are known
    std::vector<std::pair<int,std::string>> players() const;   // this team's slots and names
    // An item's name in its player's game; "Unknown" until the data package is in.
    std::string item_name(std::int64_t item, int player) const;
    // A location of the given player's game; "Unknown" before the data package names it.
    std::string location_name(std::int64_t location, int player) const;
    // Hints on the server for these locations of `player` (CreateHints).
    void create_hints(int player, const std::vector<std::int64_t>& locations);
    // Where the player is, for trackers: the data storage key
    // "psmodern_place_<team>_<slot>" is set to `place` (ap/core/game.h, place_of()).
    void set_place(const std::string& place);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
