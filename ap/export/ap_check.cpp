// SPDX-License-Identifier: GPL-3.0-or-later
// Reads a placement file (the randomizer's own format) and says whether the
// randomizer's logic can finish it, or with --patch whether the randomizer's
// patch can write it into the cartridge (a client's placement, with stand-ins).
//
//   psmodern_ap_check [--patch] <cartridge.sms> <placement.txt>
//
// Prints "beatable" (exit 0) or "not beatable" (exit 1); with --patch
// "patchable" (0) or the patch's refusal (1); 2 for an unreadable cartridge
// or placement.
#include "rando/catalog.h"
#include "rando/generator.h"
#include "rando/patch.h"
#include <string>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

using namespace psmodern::rando;

int main(int argc, char** argv) {
    const bool patch=argc==4 && std::string(argv[1])=="--patch";
    if(argc!=3 && !patch) { std::cerr<<"usage: psmodern_ap_check [--patch] <cartridge.sms> <placement.txt>\n"; return 2; }
    if(patch) ++argv;
    try {
        std::ifstream rom(argv[1],std::ios::binary);
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(rom)),{});
        const Catalog catalog(image);
        std::ifstream file(argv[2],std::ios::binary);
        std::ostringstream text; text<<file.rdbuf();
        const auto placement=read_placement(catalog,text.str());
        if(!placement) { std::cerr<<"the placement cannot be read\n"; return 2; }
        if(patch) {
            try { (void)patched_session_image(image,catalog,*placement); }
            catch(const std::exception& e) { std::cout<<"not patchable: "<<e.what()<<"\n"; return 1; }
            std::cout<<"patchable\n";
            return 0;
        }
        const bool ok=beatable(catalog,*placement);
        std::cout<<(ok ? "beatable" : "not beatable")<<"\n";
        return ok ? 0 : 1;
    } catch(const std::exception& e) {
        std::cerr<<"error: "<<e.what()<<"\n";
        return 2;
    }
}
