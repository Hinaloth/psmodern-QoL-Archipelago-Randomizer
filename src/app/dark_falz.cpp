// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/dark_falz.h"

namespace psmodern::app {

unsigned next_dark_falz(unsigned percent,bool next) {
    unsigned index=0;
    while(index<dark_falz_choices.size() && dark_falz_choices[index]!=percent) ++index;
    if(index==dark_falz_choices.size()) return dark_falz_choices.front();
    const auto count=static_cast<unsigned>(dark_falz_choices.size());
    return dark_falz_choices[(index+(next ? 1 : count-1))%count];
}

bool weaken_dark_falz(rando::Ram& ram,unsigned percent) {
    if(percent>=100 || !dark_falz_choice(percent) || (ram.peek(enemy_kind)&0x7F)!=dark_falz_kind) return false;
    const auto scale=[&](std::uint16_t at) {
        const unsigned value=ram.peek(at);
        if(!value) return;
        const unsigned scaled=value*percent/100;
        ram.poke(at,static_cast<std::uint8_t>(scaled ? scaled : 1));
    };
    bool changed=false;
    for(unsigned n=0;n<8;++n) {
        const auto record=static_cast<std::uint16_t>(enemy_records+16u*n);
        if(!ram.peek(record)) continue;                 // no enemy in this record
        scale(static_cast<std::uint16_t>(record+1));     // HP
        scale(static_cast<std::uint16_t>(record+6));     // maximum HP
        scale(static_cast<std::uint16_t>(record+8));     // attack
        changed=true;
    }
    return changed;
}

}
