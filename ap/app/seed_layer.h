// SPDX-License-Identifier: GPL-3.0-or-later
// The Archipelago client during play: the frame driver's seed layer
// (app::SeedLayer) over the randomizer's session. It ties the game side
// (ap/core/game.h: locations found, items delivered) to the slot's state on
// disk (ap/core/state.h) and to the server (ap/client/link.h), and turns
// what happens into notes:
//
// - "Sent <item> to <player>" when a location holds another player's item
//   (offline: "... (sent once online)"); a location holding the slot's own
//   item needs no note, the game shows it.
// - "Received <item> from <player>" for each item delivered.
// - the link's notes: connected, lost, retrying, refused.
// - a hint person's hint, after their telling (NPC checks), which is also
//   created on the server.
#pragma once
#include "ap/client/link.h"
#include "ap/core/game.h"
#include "app/frame_driver.h"
#include "app/session_roms.h"
#include <memory>

namespace psmodern::ap {
class ArchipelagoLayer final : public app::SeedLayer {
public:
    // The slot's state file is `start.folder/state.txt`.
    ArchipelagoLayer(SlotStart start, Game game, SlotState state);
    void frame(bool portuguese, std::vector<std::string>& notes) override;
    rando::Session::Result service(rando::Ram& ram, bool portuguese, std::uint64_t frame) override;
    bool adding(rando::Ram& ram, std::uint16_t back, std::uint8_t item) override;
    void shop_choice(std::optional<std::uint32_t> row, std::uint8_t item) override;
    void ending() override;
    void heard(std::uint16_t message) override;
    const SlotState& state() const { return state_; }
private:
    void save();
    // A failure inside the layer does not stop the game: it is noted once,
    // written to the slot's errors.txt, and play goes on.
    void failed(const char* where, const std::exception& e);
    std::filesystem::path file_;
    SlotState state_;
    Game game_;
    Link link_;
    rando::Session::Result serve(rando::Ram& ram, bool portuguese, std::uint64_t frame);
    bool save_failed_=false, failure_noted_=false;
    std::vector<std::string> pending_;    // notes made outside the frame call
};

// Writes `what` with the time to `root/last-error.txt` (and stderr), for a
// failure the game's general message does not name.
void record_error(const std::filesystem::path& root, const std::string& what);

// The layer for a slot about to be played: the slot's placement and state
// from its folder, the catalog from the session's cartridges as the
// randomizer's session reads them. Throws std::runtime_error, for the player,
// when the folder's placement or state cannot be read.
std::shared_ptr<ArchipelagoLayer> make_layer(const SlotStart& start, const app::SessionRoms& session);
}
