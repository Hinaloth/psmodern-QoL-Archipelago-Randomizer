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
    struct Item { std::int64_t item=0, location=0; int player=0; unsigned flags=0; };
    struct Handlers {
        std::function<void(const std::string&)> socket_error;
        std::function<void()> room_info;
        std::function<void(const std::list<std::string>&)> refused;
        std::function<void(const std::string&)> connected;     // slot data as JSON text
        std::function<void(const std::vector<Item>&)> located;  // answer to scout()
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
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
