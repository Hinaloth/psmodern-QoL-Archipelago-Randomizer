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
//
// The stand-in (ap/core/slot.h) is named after what it stands for: in the
// cartridge's own item-name table (the Classic windows, its first eight
// letters, uppercase) of the session's patched images, which the layer
// renames as play goes, and in full for the Enhanced windows (stand_in()). The
// name follows the chest or fight the game last took up (C2E1), the shop the
// scene picks (C2DB) and the shop row chosen.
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
    // images: the session's patched images (renamed in place) with the
    // originals they were made from (their shop prices).
    struct Image { std::shared_ptr<const Memory::Rom> patched, original; };
    ArchipelagoLayer(SlotStart start, Game game, SlotState state, std::vector<Image> images={});
    void frame(bool portuguese, std::vector<std::string>& notes) override;
    rando::Session::Result service(rando::Ram& ram, bool portuguese, std::uint64_t frame) override;
    bool adding(rando::Ram& ram, std::uint16_t back, std::uint8_t item) override;
    bool give_anyway(rando::Ram& ram, std::uint16_t back, std::uint8_t item) override;
    bool give_worn(rando::Ram& ram, std::uint8_t item) override;
    std::optional<std::string> shop_choice(std::optional<std::uint32_t> row, std::uint8_t item) override;
    const app::retro::StandInNames* stand_in(const rando::Ram& ram, bool portuguese) override;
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
    // The stand-in's names.
    struct Entry { std::shared_ptr<const Memory::Rom> image; std::size_t name=0; std::uint8_t end=0; };
    std::vector<Entry> entries_;
    app::retro::StandInNames names_;
    std::optional<std::uint16_t> named_;              // the location the name follows, if any
    std::optional<std::uint16_t> last_pending_;
    unsigned last_scene_=0x100;
    std::uint64_t frames_=0;
    bool names_portuguese_=false;
    std::string written_;                             // the eight letters in the table now
    void rename(const std::string& full);
    std::vector<std::string> pending_;    // notes made outside the frame call
};

// Another game's item name in the game's fonts: a letter the Enhanced font
// lacks becomes its plain form when it has one (Å A, Ø O, Ł L, Æ AE); any
// other stays (the font shows "?").
std::string font_name(const std::string& name);

// Writes `what` with the time to `root/last-error.txt` (and stderr), for a
// failure the game's general message does not name.
void record_error(const std::filesystem::path& root, const std::string& what);

// The layer for a slot about to be played: the slot's placement and state
// from its folder, the catalog from the session's cartridges as the
// randomizer's session reads them. Throws std::runtime_error, for the player,
// when the folder's placement or state cannot be read.
// patched: the session as played (its images renamed as play goes).
std::shared_ptr<ArchipelagoLayer> make_layer(const SlotStart& start, const app::SessionRoms& session,
                                             const app::SessionRoms& patched);
}
