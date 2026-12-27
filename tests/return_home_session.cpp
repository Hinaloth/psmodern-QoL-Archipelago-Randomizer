// SPDX-License-Identifier: GPL-3.0-or-later
// Return home (Options, Quality of life) in the real frame driver. The
// first-dungeon recording plays until the party walks, in Camineet first and
// then in the dungeon; from there the party stands still and the request is
// made. At the next top of the main loop the map loads, and the party walks in
// Camineet (area 4) at FLY's first destination, on foot, outside any dungeon.
// The screen afterwards is written to the work folder (PPM) to be looked at.
#include "app/frame_driver.h"
#include "app/return_home.h"
#include "game/dungeon.h"
#include "replay/recording.h"
#include "rom/rom.h"
#include "rom/sha1.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

using namespace psmodern;
namespace {
void check(bool condition,const std::string& message) { if(!condition) throw std::runtime_error(message); }

void write_ppm(const std::filesystem::path& file,const auto& picture) {
    std::ofstream out(file,std::ios::binary);
    out<<"P6\n256 192\n255\n";
    for(const auto c:picture) { const char rgb[3]{char((c&3)*85),char((c>>2&3)*85),char((c>>4&3)*85)}; out.write(rgb,3); }
}

// away: first FLY's own trip to that destination (another town), then the
// request from there.
void run(const std::shared_ptr<const Memory::Rom>& rom,const replay::Recording& rec,const std::filesystem::path& work,bool dungeon,
         const std::string& name,unsigned away=0) {
    const auto folder=work/("return-home-"+name);
    std::filesystem::remove_all(folder); std::filesystem::create_directories(folder);
    app::FrameDriver d(rom,app::SaveStore(folder,identify_digest(sha1(*rom))));
    check(!d.choose_options({},false,app::WidescreenMode::off,app::InterfaceMode::original),"options chosen");
    auto& m=d.machine();
    const unsigned walking=dungeon ? game::dungeon::dungeon_mode : 9;
    const std::uint16_t wait=dungeon ? 0x0F48 : 0x0B14;
    auto waits=[&] {
        if(m.cpu().pc.uint16_value!=0x0055 || m.depth()) return false;
        const auto sp=m.cpu().sp.uint16_value;
        return static_cast<std::uint16_t>(m.peek(sp)|(m.peek(static_cast<std::uint16_t>(sp+1))<<8))==wait;
    };
    std::uint64_t still=0, asked=0, flown=0;
    std::uint8_t area_before=0;
    for(std::uint64_t n=0;n<rec.frames;++n) {
        auto input=rec.input_at(n);
        if(!still && (m.peek(0xC202)&31)==walking && m.peek(0xC2D3)==0 && waits()) still=n;
        if(still) {
            input={};
            if(away && !flown && n>=still+30 && waits()) {
                flown=n;
                struct Ram:rando::Ram {
                    Machine& m; explicit Ram(Machine& machine):m(machine) {}
                    std::uint8_t peek(std::uint16_t a) const override { return m.peek(a); }
                    void poke(std::uint16_t a,std::uint8_t v) override { m.memory().write(a,v); }
                } ram(m);
                app::fly_to(ram,*rom,away);
            }
            if(!asked && n>=(away ? flown+300 : still+30) && (!away || flown) && waits()) {
                asked=n; area_before=m.peek(0xC308); d.request_return_home();
                if(away) write_ppm(work/("return-home-"+name+"-before.ppm"),m.picture());
            }
            if(asked && n==asked+400) break;
        }
        d.run(input,true);
    }
    check(asked>0,name+": the party reached a walking moment");
    if(away) check(area_before!=4,name+": FLY took the party away from Camineet first");
    check(!d.return_home_pending(),name+": the request was carried out");
    const auto home=app::fly_destination(*rom,0);
    write_ppm(work/("return-home-"+name+".ppm"),m.picture());
    const auto x=static_cast<unsigned>(m.peek(0xC305)|(m.peek(0xC306)<<8)), y=static_cast<unsigned>(m.peek(0xC301)|(m.peek(0xC302)<<8));
    std::cout<<name<<": asked at "<<asked<<" in area "<<unsigned(area_before)<<"; now mode "<<(m.peek(0xC202)&31)<<", area "
             <<unsigned(m.peek(0xC308))<<", C29E "<<unsigned(m.peek(0xC29E))<<", at "<<std::hex<<x<<","<<y<<std::dec<<"\n";
    check((m.peek(0xC202)&31)==9,name+": the party walks again, on a map");
    check(m.peek(0xC308)==home.area && home.area==4,name+": in Camineet");
    check(m.peek(0xC29E)!=0,name+": outside any dungeon");
    check(m.peek(0xC30E)==0,name+": on foot");
    check(x==home.x && y==home.y,name+": where FLY sets the party down");
}
}

int main(int argc,char** argv) {
    try {
        if(argc<4) { std::cerr<<"usage: return_home_session ROM RECORDINGS WORK\n"; return 2; }
        std::ifstream f(argv[1],std::ios::binary);
        if(!f) return 77;
        auto rom=std::make_shared<Memory::Rom>(Memory::Rom((std::istreambuf_iterator<char>(f)),{}));
        const std::filesystem::path recordings(argv[2]);
        const auto first=replay::read(recordings/"first-dungeon.psrec");
        run(rom,first,argv[3],false,"town");
        run(rom,first,argv[3],true,"dungeon");
        // Far from Camineet: FLY's own trip to another town first.
        run(rom,first,argv[3],false,"away",argc>4 ? unsigned(std::stoul(argv[4])) : 3u);
        std::cout<<"return home session tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
