// SPDX-License-Identifier: GPL-3.0-or-later
// The start screen's ARCHIPELAGO entry: the server, slot name and password
// of a room, typed on the keyboard (or pasted with Ctrl+V), then a connection
// that writes the slot's folder (ap/client/connection.h). Once the slot is
// ready the start loop plays it as it plays a seed.
//
// Typing: text arrives from the window's text input (text()); a frame that
// typed disarms the menu input until it is neutral again, so a letter key
// that is also a menu binding does not act on the screen.
#pragma once
#include "ap/client/connection.h"
#include "app/localization.h"
#include "app/options_menu.h"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>

namespace psmodern::ap {
class ArchipelagoScreen {
public:
    enum Row : unsigned { server, slot, password, connect, folder, back, row_count };
    enum class Result { none, connect, ready, open_folder, back };
    // root: where slot folders are made; the last server and slot are
    // remembered there (last-connection.txt). show_folder adds the row that
    // opens it (desktop only).
    void open(const std::filesystem::path& root, bool show_folder);
    bool visible() const { return visible_; }
    // Typed text (UTF-8) for the selected field, and Backspace.
    void text(const std::string& typed);
    void erase();
    // Accept on CONNECT returns Result::connect: the start loop then calls
    // start() with the cartridge's catalog. While connecting, update() runs
    // the connection and returns Result::ready once the slot's folder is
    // written; cancel gives the connection up.
    Result update(const app::MenuInput& input);
    void start(const rando::Catalog& catalog, const std::filesystem::path& certificates);
    // The ready connection, for the game (the screen closes).
    std::shared_ptr<Connection> take();
    void render(std::span<std::uint32_t> pixels, app::Language language) const;
    const std::string& field(Row row) const { return fields_[row<=password ? row : 0]; }
private:
    bool selectable(unsigned row) const { return row!=folder || show_folder_; }
    void remember() const;
    bool visible_=false, armed_=false, show_folder_=true;
    unsigned selected_=connect;
    std::string fields_[3];
    std::filesystem::path root_;
    std::shared_ptr<Connection> connection_;
    std::string status_;   // the last failure, in English
    bool missing_=false;
};
}
