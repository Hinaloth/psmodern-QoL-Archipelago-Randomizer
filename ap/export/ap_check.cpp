// SPDX-License-Identifier: GPL-3.0-or-later
// Reads a placement file the apworld wrote (the randomizer's own format) and
// says whether the randomizer's logic can finish it.
//
//   psmodern_ap_check <cartridge.sms> <placement.txt>
//
// Prints "beatable" (exit 0) or "not beatable" (exit 1); 2 for an unreadable
// cartridge or placement.
#include "rando/catalog.h"
#include "rando/generator.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

using namespace psmodern::rando;

int main(int argc, char** argv) {
    if(argc!=3) { std::cerr<<"usage: psmodern_ap_check <cartridge.sms> <placement.txt>\n"; return 2; }
    try {
        std::ifstream rom(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(rom)),{});
        const Catalog catalog(image);
        std::ifstream file(argv[2],std::ios::binary);
        std::ostringstream text; text<<file.rdbuf();
        const auto placement=read_placement(catalog,text.str());
        if(!placement) { std::cerr<<"the placement cannot be read\n"; return 2; }
        const bool ok=beatable(catalog,*placement);
        std::cout<<(ok ? "beatable" : "not beatable")<<"\n";
        return ok ? 0 : 1;
    } catch(const std::exception& e) {
        std::cerr<<"error: "<<e.what()<<"\n";
        return 2;
    }
}
