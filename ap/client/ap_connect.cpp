// SPDX-License-Identifier: GPL-3.0-or-later
// Connects to an Archipelago server as one PSModern slot and writes the
// slot's folder, as the game's ARCHIPELAGO entry does, without playing:
//
//   psmodern_ap_connect <cartridge.sms> <server> <slot> <folder> [<password>]
//
// Prints the slot folder and exits 0, or prints why it failed and exits 1.
#include "ap/client/connection.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

int main(int argc, char** argv) {
    using namespace psmodern;
    if(argc<5) { std::cerr<<"usage: psmodern_ap_connect <cartridge.sms> <server> <slot> <folder> [<password>]\n"; return 2; }
    try {
        std::ifstream in(argv[1],std::ios::binary);
        if(!in) { std::cerr<<"cannot read "<<argv[1]<<"\n"; return 2; }
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(in)),{});
        const rando::Catalog catalog(image);
        ap::ConnectionOptions options;
        options.server=argv[2]; options.slot=argv[3]; options.root=argv[4];
        if(argc>5) options.password=argv[5];
        options.uuid_file=options.root/"uuid";
        ap::Connection connection(options,catalog);
        while(connection.phase()==ap::Connection::Phase::connecting || connection.phase()==ap::Connection::Phase::scouting) {
            connection.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if(connection.phase()==ap::Connection::Phase::failed) { std::cerr<<connection.error()<<"\n"; return 1; }
        std::cout<<connection.folder().string()<<"\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"error: "<<e.what()<<"\n";
        return 1;
    }
}
