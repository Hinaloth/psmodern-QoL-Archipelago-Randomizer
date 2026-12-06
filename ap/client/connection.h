// SPDX-License-Identifier: GPL-3.0-or-later
// A connection to an Archipelago server for one PSModern slot (step 2 of the
// AP layer): it connects, checks the slot data against this build's catalog,
// asks the server what sits at each of the slot's locations, and writes the
// slot's folder, which the game then starts from as it starts a seed:
//
//   <root>/<seed name>-<slot>/placement.txt   the randomizer's placement file
//   <root>/<seed name>-<slot>/archipelago.txt server and slot, for reconnecting
//
// Nothing here blocks: poll() runs the socket and must be called repeatedly
// (once a frame). The networking library stays inside connection.cpp.
#pragma once
#include "ap/client/link.h"
#include "ap/core/slot.h"
#include <filesystem>
#include <memory>
#include <string>

namespace psmodern::ap {
struct ConnectionOptions {
    std::string server;          // "host:port", "ws://..." or "wss://..."; port 38281 when none is given
    std::string slot;
    std::string password;
    std::filesystem::path root;  // where slot folders are made
    std::filesystem::path certificates;   // a CA bundle for wss://, or empty for the system's
    std::filesystem::path uuid_file;      // where this machine's client UUID is kept
};

class Connection {
public:
    enum class Phase { connecting, scouting, ready, failed };
    // The catalog is copied.
    Connection(ConnectionOptions options, const rando::Catalog& catalog);
    ~Connection();
    Connection(const Connection&)=delete;
    Connection& operator=(const Connection&)=delete;

    void poll();
    Phase phase() const;
    // Why the connection failed, for the player.
    const std::string& error() const;
    // Once ready: the slot's folder, settings and placement (already written).
    const std::filesystem::path& folder() const;
    const Slot& slot() const;
    const rando::Placement& placement() const;
    // Once ready: what the game needs to play the slot and keep it connected.
    SlotStart start() const;
    // The room's seed name and this slot's player number.
    const std::string& seed_name() const;
    int player() const;
    // Seconds a connection may take before it is given up.
    static constexpr int timeout_seconds=15;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
