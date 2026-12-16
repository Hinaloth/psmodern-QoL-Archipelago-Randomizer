// SPDX-License-Identifier: GPL-3.0-or-later
// The connection while a slot is played (steps 3 and 4). It keeps the slot's
// state (ap/core/state.h) in step with the server whenever it can reach it,
// and the game goes on the same either way:
//
// - Connecting: the slot as at the start (server, name, password kept in
//   memory only). The room must be the one the slot's folder was made for
//   (its seed name); another room, or a refusal, stops the link for this
//   session with a note, and the game plays on offline.
// - Once connected: the room's players are named, the slot's locations are
//   scouted again (the names of other players' items, for notes), the checks
//   found offline are sent, the goal is sent once reached, and the received
//   list is kept whole: a list from index 0 replaces it, the next index
//   extends it, a gap asks the server for the whole list again.
// - Losing the connection, or failing to make it: a new attempt every 5
//   seconds, every 30 seconds after three failures in a row, for as long as
//   the game runs. Each change is told by a note.
// - Every change to the state is saved at once (the save callback).
#pragma once
#include "ap/core/state.h"
#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace psmodern::ap {
class Network;

// What the game needs to play a slot, from the start screen.
struct SlotStart {
    std::filesystem::path folder;
    rando::Settings settings;
    Delivery delivery=Delivery::local_items;
    std::string server, slot, password;
    std::string seed_name;              // the room's, when known (empty: from the state file)
    int player=0;                       // this slot's player number (0: from the state file)
    std::filesystem::path certificates, uuid_file;
};

class Link {
public:
    using Clock=std::chrono::steady_clock;
    static constexpr auto quick_retry=std::chrono::seconds(5), slow_retry=std::chrono::seconds(30);
    static constexpr unsigned quick_attempts=3;           // failures before the slow retries
    static constexpr auto attempt_timeout=std::chrono::seconds(10);

    // state outlives the link; save writes it to disk.
    Link(SlotStart start, SlotState& state, std::function<void()> save);
    ~Link();
    Link(const Link&)=delete;
    Link& operator=(const Link&)=delete;

    // Once a frame: runs the socket and the retries. Notes for the player
    // are appended to `notes`.
    void poll(bool portuguese, std::vector<std::string>& notes, Clock::time_point now=Clock::now());
    // The state has new found locations or the goal: sent at once when connected.
    void send();
    // A hint person told their hint: it is created on the server (now, or at
    // the next connection).
    void told(std::uint16_t person);
    // Where the player is (ap/core/game.h, place_of()): sent to the server's
    // data storage when it changes, and again after each connection. Steps on
    // the same dungeon floor keep the place of arrival, so the server hears of
    // a floor once, with the cell the party came in at.
    void place(const std::string& where);
    bool online() const { return online_; }
    bool stopped() const { return stopped_; }
private:
    void attempt(Clock::time_point now);
    void fail(Clock::time_point now, bool portuguese, std::vector<std::string>& notes);
    void connected(bool portuguese, std::vector<std::string>& notes);
    void name_placed();
    void send_hints();

    SlotStart start_;
    SlotState& state_;
    std::function<void()> save_;
    std::unique_ptr<Network> network_;
    bool online_=false, stopped_=false, ever_online_=false, drop_=false;
    bool was_online_=false;             // the last loss came after being online
    unsigned failures_=0;
    Clock::time_point attempt_at_{}, attempt_started_{};
    std::string slot_data_;             // the slot data of the last connection
    std::string place_, place_sent_;    // where the player is; what the server last heard
    std::string refusal_;               // set by a handler; acted on after the poll
    bool other_room_=false, lost_=false, just_connected_=false;
    unsigned errors_=0;                 // socket errors in this attempt
    std::vector<std::string> pending_notes_;
};
}
