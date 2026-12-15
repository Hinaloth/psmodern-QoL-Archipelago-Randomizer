// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>

namespace psmodern::app { struct TranslationVariant; }
namespace psmodern::app::retro {
// A seed layer's stand-in item (ap/), named after what it stands for: the
// name now, and per shop row (the row's item byte as an image offset).
struct StandInNames {
    unsigned item=0;                       // 0: none
    std::string current;
    std::map<std::uint32_t,std::string> rows;
    // Archipelago tones (0 none, 1 progression, 2 useful, 3 filler, 4 trap;
    // retro::toned()): the item the location being opened shows and its tone,
    // the tone of each shop row holding a check (by the row's ROM offset), and
    // the tone of each of the slot's own items, by cartridge item.
    unsigned current_item=0,current_tone=0;
    std::map<std::uint32_t,unsigned> row_tones;
    std::array<std::uint8_t,256> item_tones{};
};
// A read-only view of the selected cartridge and one captured work-RAM image.
// Slot 2 reads name the desired bank explicitly and never touch the live mapper.
class Cartridge {
public:
    Cartridge(std::span<const std::uint8_t> rom, std::span<const std::uint8_t,8192> ram,
              const TranslationVariant* translation=nullptr,const StandInNames* stand_in=nullptr)
        : translation_(translation),stand_in_(stand_in),rom_(rom),ram_(ram) {}
    const TranslationVariant* translation() const {return translation_;}
    unsigned byte(unsigned address, unsigned bank=0) const;
    unsigned word(unsigned address, unsigned bank=0) const;
    std::string name(unsigned address, unsigned width, unsigned bank=0) const;
    std::string member_name(unsigned member) const;
    std::string item_name(unsigned item) const;
    // The item a message names (00:C2C4), drawn in its Archipelago tone in
    // Enhanced windows; item_name() without stand-in names.
    std::string given_item_name(unsigned item) const;
    std::string enemy_name() const;
    // Reads a row of pre-tiled letters in the ROM window layout.
    std::string tile_row(unsigned address, unsigned columns, unsigned bank=27) const;
    unsigned spell_id(unsigned group, unsigned index) const;
    std::string spell_name(unsigned group, unsigned index) const;
    unsigned spell_cost(unsigned spell) const;
    struct ShopItem { unsigned id, price; };
    ShopItem shop_item(unsigned row) const;
    // A shop row's item name: a stand-in row's own name, else item_name().
    std::string shop_item_name(unsigned row) const;
    unsigned shop_count() const;
    struct Comparison {
        unsigned slot, before, after;
        bool equipment, eligible, equipped;
    };
    Comparison compare(unsigned member, unsigned item) const;
    std::optional<unsigned> next_experience(unsigned member) const;
private:
    const TranslationVariant* translation_;
    const StandInNames* stand_in_=nullptr;
    unsigned level_row(unsigned member, unsigned level) const;
    unsigned shop_table() const;
    std::span<const std::uint8_t> rom_;
    std::span<const std::uint8_t,8192> ram_;
};
char cartridge_character(unsigned code);
}
