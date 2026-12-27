// SPDX-License-Identifier: GPL-3.0-or-later
// Quality of life: Return home (Options, Quality of life, confirmed twice).
// The party leaves any dungeon and lands where FLY or the Transer sends it in
// Camineet, Alis's home town, wherever it was, with no message. It stacks the
// two original effects:
//  - EXIT (the dungeon exit, 00:2064 and the Flute's 00:2078) only sets the
//    game mode to 8 (00:208B), loading the map; outside a dungeon the original
//    refuses it, and here it is simply not needed;
//  - FLY's follow-up in the field menu (00:1C5E) plays the sound BFh, sets
//    the game mode to 8 and the party on foot ($C30E), then applies entry
//    $C317 of the three-byte table at 00:1C7C (01:787B): the area and the map
//    position, then 01:7908 clears the scroll state and the sprite table.
// go_home() makes those writes with entry 0 (Camineet) instead of $C317, which
// it leaves alone. The frame driver calls it at the top of the main loop
// (00:00AF) in a walking mode (9 or 11), where the field menu would have
// returned after FLY, so the loop's dispatch loads the map at once.
#pragma once

#include "rando/session.h"

#include <cstdint>
#include <span>

namespace psmodern::app {

inline constexpr std::uint16_t fly_destinations=0x1C7C;   // 00:1C7C, three bytes an entry; 0 is Camineet

// The area and the scroll positions entry `index` of the table gives, as
// 01:787B works them out.
struct FlyDestination { std::uint8_t area; std::uint16_t x,y; };
FlyDestination fly_destination(std::span<const std::uint8_t> rom,unsigned index);
// FLY's follow-up to entry `index`, as 00:1C5E and 01:787B leave the RAM
// (`rom`: the player's cartridge image).
void fly_to(rando::Ram& ram,std::span<const std::uint8_t> rom,unsigned index);
// Return home: fly_to entry 0, Camineet.
inline void go_home(rando::Ram& ram,std::span<const std::uint8_t> rom) { fly_to(ram,rom,0); }

}
