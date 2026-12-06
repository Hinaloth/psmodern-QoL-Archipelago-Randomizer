// SPDX-License-Identifier: GPL-3.0-or-later
// The Archipelago layer's client, without a server: the IDs, the slot data,
// the placement a slot turns into, the catalog fingerprint the apworld was
// built from, and the ARCHIPELAGO screen.
//
//   psmodern_ap_client_tests [<us.sms> [<picture folder>]]
//
// Without a cartridge the tests that need its catalog are skipped (exit 77
// after the others pass). With a picture folder the screens are written there
// as PPM files, to be looked at.
#include "ap/app/archipelago_screen.h"
#include "ap/core/slot.h"
#include "app/start_screen.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

using namespace psmodern;
namespace {
void check(bool ok, const std::string& text) { if(!ok) throw std::runtime_error(text); }
template<class F> void refuses(F f, const std::string& text) {
    bool refused=false;
    try { f(); } catch(const std::exception&) { refused=true; }
    check(refused,text);
}
struct Temporary {
    std::filesystem::path path=std::filesystem::temp_directory_path()/("psmodern-ap-tests-"+
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ~Temporary() { std::error_code e; std::filesystem::remove_all(path,e); }
};
void write_ppm(const std::filesystem::path& path, const std::vector<std::uint32_t>& pixels) {
    std::ofstream out(path,std::ios::binary);
    out<<"P6\n256 192\n255\n";
    for(const auto p:pixels) { const char rgb[3]={char(p>>16),char(p>>8),char(p)}; out.write(rgb,3); }
}

void ids() {
    using ap::base_id;
    check(ap::content_of(base_id+0x02)==rando::Content{0x02,0,false,0},"an item number is that item");
    check(ap::content_of(base_id+0x100)->companion,"0x100 is a Progressive Companion");
    check(ap::content_of(base_id+0x101)==rando::Content{},"0x101 is Nothing");
    check(ap::content_of(base_id+0x10000+400)->money==400,"0x10000+n is n meseta");
    check(ap::content_of(base_id+0x20000+5000)->xp==5000,"0x20000+n is n XP");
    check(!ap::content_of(base_id+0x50),"an unknown ID is not ours");
    check(!ap::content_of(42),"another game's ID is not ours");
    check(ap::folder_name("123","Alis Landale/2")=="123-Alis_Landale_2","folder names keep letters, digits, - and _");
    check(ap::seed_number("98765432109876543210")<10000000000ull,"the settings seed has ten digits at most");
}

std::string slot_json(const std::string& fingerprint, int format=ap::slot_format, const std::string& extra="") {
    return R"({"item_delivery": 0, "shop_stock": 1, "money_chests": 1, "progressive_companions": true,
               "npc_checks": 0, "cheap_key_items": 1, "empty_chests": 2, "xp_items": 1, "format": )"+
           std::to_string(format)+R"(, "catalog": ")"+fingerprint+"\""+extra+"}";
}

void slot_data(const rando::Catalog& catalog, const std::filesystem::path& source) {
    const auto fp=ap::fingerprint(catalog);
    // The drift check: the apworld in this tree was exported from this catalog.
    std::ifstream data(source/"ap/apworld/psmodern/data.py");
    const std::string text((std::istreambuf_iterator<char>(data)),{});
    std::smatch m;
    check(std::regex_search(text,m,std::regex("FINGERPRINT = \"([0-9a-f]+)\"")),"data.py has a fingerprint");
    check(m[1]==fp,"the apworld's data.py was exported from this randomizer's catalog (run psmodern_ap_export)");
    check(text.find(ap::catalog_data(catalog))!=std::string::npos,"data.py holds this catalog's data");

    const auto slot=ap::read_slot_data(slot_json(fp),catalog,77);
    check(slot.settings.seed==77 && slot.settings.shops==rando::ShopMode::stock && slot.settings.money_chests &&
          slot.settings.companions && !slot.settings.npc_checks && slot.settings.cheap_key_items &&
          slot.settings.empty_chests==rando::EmptyChests::filled && slot.settings.xp_items,"slot data gives the settings");
    check(slot.delivery==ap::Delivery::local_items,"item_delivery 0 is Local Items");
    check(ap::read_slot_data(slot_json(fp,ap::slot_format,R"(, "item_delivery": 1)"),catalog,1).delivery==ap::Delivery::remote_items,
          "item_delivery 1 is Remote Items");
    refuses([&] { ap::read_slot_data(slot_json("0"),catalog,1); },"another catalog's slot is refused");
    refuses([&] { ap::read_slot_data(slot_json(fp,ap::slot_format+1),catalog,1); },"another format is refused");
    refuses([&] { ap::read_slot_data("{}",catalog,1); },"a slot without PSModern data is refused");
    refuses([&] { ap::read_slot_data("not json",catalog,1); },"text that is not JSON is refused");
    refuses([&] { ap::read_slot_data(R"({"format": 1, "catalog": ")"+fp+"\"}",catalog,1); },"missing settings are refused");
    refuses([&] { ap::read_slot_data(slot_json(fp,ap::slot_format,R"(, "empty_chests": 3)"),catalog,1); },"an unknown choice is refused");
}

void placement(const rando::Catalog& catalog) {
    const auto& locations=catalog.locations();
    ap::Slot slot;
    slot.settings.seed=5;
    std::map<std::uint16_t,ap::Scouted> scouted;
    // Three scouted locations: our item, another player's, and our meseta.
    scouted[locations[0].id]={ap::base_id+0x0F,1};
    scouted[locations[1].id]={ap::base_id+0x0F,2};
    scouted[locations[2].id]={ap::base_id+0x10000+20,1};
    const auto local=ap::build_placement(catalog,slot,scouted,1);
    check(local.settings==slot.settings && local.seeded,"the placement carries the slot's settings");
    check(local.contents.size()==locations.size() && local.shuffled.size()==locations.size(),"every catalog location is written");
    check(local.contents[0]==rando::Content{0x0F,0,false,0} && local.shuffled[0],"our own item is placed (Local Items)");
    check(local.contents[1]==rando::Content{} && local.shuffled[1],"another player's item is nothing here");
    check(local.contents[2].money==20,"our meseta is placed");
    check(local.contents[3]==rando::original_content(locations[3]) && !local.shuffled[3],"a location the slot lacks keeps its content");
    slot.delivery=ap::Delivery::remote_items;
    const auto remote=ap::build_placement(catalog,slot,scouted,1);
    check(remote.contents[0]==rando::Content{} && remote.contents[2]==rando::Content{},"Remote Items: every slot location is a stand-in");
    const auto text=rando::write_placement(catalog,local);
    check(rando::read_placement(catalog,text)==local,"the placement round-trips through placement.txt");
}

void screen(const std::filesystem::path& pictures) {
    Temporary root;
    std::filesystem::create_directories(root.path);
    { std::ofstream(root.path/"last-connection.txt")<<"server localhost:38281\r\nslot Alis\n"; }
    ap::ArchipelagoScreen s;
    s.open(root.path,true);
    check(s.visible() && s.field(ap::ArchipelagoScreen::server)=="localhost:38281" &&
          s.field(ap::ArchipelagoScreen::slot)=="Alis","the last server and slot are remembered");
    app::MenuInput none, up, down, accept, cancel;
    up.up=true; down.down=true; accept.accept=true; cancel.cancel=true;
    s.update(none);
    // From CONNECT up to the password, typed and erased one character at a time.
    s.update(up); s.update(none);
    s.text("pã漢");   // the font has ã, not 漢
    check(s.field(ap::ArchipelagoScreen::password)=="pã","typed text goes (a glyph the font lacks is dropped) to the selected field");
    s.erase();
    check(s.field(ap::ArchipelagoScreen::password)=="p","Backspace takes one UTF-8 character");
    // A typed letter that is also a menu binding does not act until a neutral frame.
    s.text("x");
    check(s.update(cancel)==ap::ArchipelagoScreen::Result::none && s.visible(),"a frame that typed ignores the menu");
    s.update(none);
    s.update(accept); s.update(none);
    check(s.update(accept)==ap::ArchipelagoScreen::Result::connect,"accept on a field moves on to CONNECT");
    s.update(none);
    s.text("y");
    check(s.field(ap::ArchipelagoScreen::password)=="px","typing on CONNECT changes nothing");
    if(!pictures.empty()) {
        std::vector<std::uint32_t> pixels(256*192);
        s.render(pixels,app::Language::english);
        write_ppm(pictures/"archipelago_en.ppm",pixels);
        s.render(pixels,app::Language::portuguese);
        write_ppm(pictures/"archipelago_pt.ppm",pixels);
    }
    s.update(none);
    s.update(cancel);
    check(!s.visible(),"cancel goes back");
    // An empty slot name is refused.
    std::filesystem::remove(root.path/"last-connection.txt");
    s.open(root.path,false);
    check(s.field(ap::ArchipelagoScreen::server)=="archipelago.gg:","a first visit offers archipelago.gg");
    s.update(none);
    for(int i=0;i<4;++i) { s.update(down); s.update(none); }
    check(s.update(accept)==ap::ArchipelagoScreen::Result::none,"CONNECT needs a slot name");
}
}

int main(int argc, char** argv) {
    try {
        ids();
        screen(argc>2 ? argv[2] : "");
        if(argc<2 || std::string(argv[1]).empty()) { std::cout<<"no cartridge: catalog tests skipped\n"; return 77; }
        std::ifstream in(argv[1],std::ios::binary);
        if(!in) { std::cout<<"cannot read "<<argv[1]<<": catalog tests skipped\n"; return 77; }
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(in)),{});
        const rando::Catalog catalog(image);
        slot_data(catalog,PSMODERN_SOURCE_DIR);
        placement(catalog);
        if(argc>2) {
            app::RomList list;
            list.us=std::filesystem::path(argv[1]);
            const app::RomFont font(image);
            std::vector<std::uint32_t> pixels(256*192);
            app::StartScreen start(list,app::StartAction::archipelago,true,true,true,true);
            check(start.entries().size()==9 && start.entries()[2]==app::StartAction::archipelago,"ARCHIPELAGO comes under RANDOMIZER");
            start.render(pixels,font);
            write_ppm(std::filesystem::path(argv[2])/"start_screen.ppm",pixels);
        }
        std::cout<<"Archipelago client tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAILED: "<<e.what()<<"\n";
        return 1;
    }
}
