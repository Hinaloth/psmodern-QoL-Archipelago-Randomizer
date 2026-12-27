// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/return_home.h"

#include <stdexcept>

namespace psmodern::app {

FlyDestination fly_destination(std::span<const std::uint8_t> rom,unsigned index) {
    const std::size_t at=fly_destinations+3u*index;
    if(rom.size()<at+3) throw std::invalid_argument("The image is too small for FLY's destinations.");
    FlyDestination d{rom[at],0,0};
    // 01:7883-789F: the second byte times 16, less 60h in its low byte; a
    // borrow, or a result of C0h or more, takes 40h more and one from the high
    // byte, which keeps three bits.
    unsigned hl=rom[at+1]*16u;
    unsigned low=hl&0xFF, high=hl>>8;
    const unsigned less=(low-0x60u)&0xFF;
    if(low<0x60u || less>=0xC0u) { low=(less-0x40u)&0xFF; high=(high-1u)&0xFF; }
    else low=less;
    d.x=static_cast<std::uint16_t>(((high&7u)<<8)|low);
    // 01:78A4-78B0: the third byte less 8, seven bits, times 16.
    d.y=static_cast<std::uint16_t>(((rom[at+2]-8u)&0x7Fu)*16u);
    return d;
}

void fly_to(rando::Ram& ram,std::span<const std::uint8_t> rom,unsigned index) {
    const auto d=fly_destination(rom,index);
    auto word=[&](std::uint16_t at,std::uint16_t value) {
        ram.poke(at,static_cast<std::uint8_t>(value)); ram.poke(static_cast<std::uint16_t>(at+1),static_cast<std::uint8_t>(value>>8));
    };
    ram.poke(0xC004,0xBF);                       // FLY's sound (00:1C5E)
    ram.poke(0xC202,8);                          // the map-loading mode (00:1C63)
    ram.poke(0xC30E,0);                          // on foot (00:1C68, 01:78B6)
    ram.poke(0xC308,d.area); ram.poke(0xC309,d.area);   // 01:787C
    word(0xC305,d.x); word(0xC311,d.x);         // 01:789C
    word(0xC301,d.y); word(0xC313,d.y);         // 01:78B0
    ram.poke(0xC800,0); ram.poke(0xC900,0xD0);   // as the menu leaves them (00:1C1A)
    ram.poke(0xC2D7,ram.peek(0xC810));           // 01:7908
    for(std::uint16_t a=0xC26F;a<=0xC286;++a) ram.poke(a,0);
    for(std::uint16_t a=0xC800;a<=0xC8FF;++a) ram.poke(a,0);
}

}
