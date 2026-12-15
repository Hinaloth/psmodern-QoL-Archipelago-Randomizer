// SPDX-License-Identifier: GPL-3.0-or-later
// Quality of life (the Archipelago branch): Dark Falz at a share of his
// strength. His scene stores enemy 49h at $C2E6 (01:5641) and calls the
// shared enemy-group setup (01:5FFE), which writes each enemy's record from
// its descriptor: HP at +1, maximum HP at +6, attack at +8 and defense at +9
// of eight sixteen-byte records from $C440 (01:608E-01:60A5). When that call
// returns (01:5649), the option scales HP, maximum HP and attack, rounding
// down and never below 1; at 100 nothing changes.
#pragma once

#include "rando/session.h"

#include <array>
#include <cstdint>

namespace psmodern::app {

inline constexpr std::array<unsigned,4> dark_falz_choices{100,75,50,25};
inline constexpr std::uint16_t dark_falz_setup_return=0x5649;   // 01:5649, after the setup call at 01:5646
inline constexpr std::uint16_t enemy_kind=0xC2E6;
inline constexpr std::uint8_t dark_falz_kind=0x49;
inline constexpr std::uint16_t enemy_records=0xC440;

constexpr bool dark_falz_choice(unsigned percent) {
    for(const auto value:dark_falz_choices) if(value==percent) return true;
    return false;
}
// The next (or previous) choice, wrapping.
unsigned next_dark_falz(unsigned percent,bool next);
// Scales the active enemy records when the prepared enemy is Dark Falz and
// percent is below 100. Returns whether a record changed.
bool weaken_dark_falz(rando::Ram& ram,unsigned percent);

}
