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
#include "ap/core/game.h"
#include "app/retro_cartridge.h"
#include "app/retro_font.h"
#include "ap/app/seed_layer.h"
#include "ap/core/slot.h"
#include "ap/core/state.h"
#include "app/start_screen.h"
#include "rando/patch.h"
#include <algorithm>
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
    check(ap::read_slot_data(slot_json(fp,ap::slot_format,R"(, "link_groups": [3, 5])"),catalog,1).link_groups==std::set<int>{3,5},
          "item link groups come from the slot data");
    check(slot.link_groups.empty(),"no link groups without the key");
    const auto hinted=ap::read_slot_data(slot_json(fp,ap::slot_format,
        ", \"hints\": [["+std::to_string(ap::base_id+0x2200)+", 2, 77, "+std::to_string(ap::base_id+0x0F)+"], [1, 2], \"x\"]"),catalog,1);
    check(hinted.hints.size()==1 && hinted.hints[0].person==0x2200 && hinted.hints[0].player==2 && hinted.hints[0].location==77 &&
          hinted.hints[0].item==ap::base_id+0x0F,"hints come from the slot data; malformed entries are skipped");
    check(slot.hints.empty() && ap::read_slot_hints("not json").empty(),"no hints without the key");
}

void placement(const rando::Catalog& catalog, const std::vector<std::uint8_t>& image) {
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
    const rando::Content stand_in{ap::stand_in_item,0,false,0};
    check(local.contents[1]==stand_in && local.shuffled[1],"another player's item is the stand-in here");
    check(local.contents[2].money==20,"our meseta is placed");
    check(local.contents[3]==rando::original_content(locations[3]) && !local.shuffled[3],"a location the slot lacks keeps its content");
    slot.delivery=ap::Delivery::remote_items;
    const auto remote=ap::build_placement(catalog,slot,scouted,1);
    check(remote.contents[0]==stand_in && remote.contents[2]==stand_in,"Remote Items: every slot location is a stand-in");
    // A fight reward or a shop slot takes the slot's own item, and the stand-in
    // for its meseta (the patch places money only in chests).
    {
        const auto first_of=[&](rando::LocationKind kind) {
            for(const auto& l:locations) if(l.kind==kind && (kind!=rando::LocationKind::shop_slot || !l.fixed)) return l.id;
            throw std::runtime_error("no such location");
        };
        const auto fight=first_of(rando::LocationKind::fight_reward), sale=first_of(rando::LocationKind::shop_slot);
        const auto index=[&](std::uint16_t id) { for(std::size_t i=0;i<locations.size();++i) if(locations[i].id==id) return i; return std::size_t{0}; };
        ap::Slot local_slot; local_slot.settings=slot.settings;
        std::map<std::uint16_t,ap::Scouted> kinds{{fight,{ap::base_id+ap::money_offset+50,1}},{sale,{ap::base_id+0x0F,1}}};
        auto p=ap::build_placement(catalog,local_slot,kinds,1);
        check(p.contents[index(fight)]==stand_in && p.contents[index(sale)]==rando::Content{0x0F,0,false,0},
              "own meseta at a fight is a stand-in, an own item in a shop is itself");
        kinds[fight]={ap::base_id+ap::companion_offset,1};
        p=ap::build_placement(catalog,local_slot,kinds,1);
        check(p.contents[index(fight)].companion,"an own companion stays at a fight (its placeholder)");
    }
    // Every location holding another player's item, or a stand-in with
    // Remote Items: the randomizer's patch must take it (the game starts).
    {
        std::map<std::uint16_t,ap::Scouted> all;
        for(const auto& l:catalog.locations())
            all[l.id]={ap::kept_in_place(l.kind) ? ap::base_id+rando::original_content(l).item+0 : ap::base_id+0x0F,
                       ap::kept_in_place(l.kind) ? 1 : 2};
        ap::Slot s2; s2.settings=slot.settings;
        for(const auto delivery:{ap::Delivery::local_items,ap::Delivery::remote_items}) {
            s2.delivery=delivery;
            const auto stand_ins=ap::build_placement(catalog,s2,all,1);
            bool patched=true;
            try { (void)rando::patched_session_image(image,catalog,stand_ins); } catch(const std::exception&) { patched=false; }
            check(patched,"the randomizer's patch takes a slot of stand-ins");
        }
    }
    // An item link group's item counts as the slot's own.
    {
        ap::Slot linked=slot;
        linked.delivery=ap::Delivery::local_items;
        linked.link_groups={3};
        auto with_group=scouted;
        with_group[locations[1].id]={ap::base_id+0x0F,3};
        check(ap::build_placement(catalog,linked,with_group,1).contents[1]==rando::Content{0x0F,0,false,0},
              "an item link group's item is placed like the slot's own");
    }
    const auto text=rando::write_placement(catalog,local);
    check(rando::read_placement(catalog,text)==local,"the placement round-trips through placement.txt");
}

// A machine's address space for the game-side tests: RAM, and the cartridge
// in the first 48 KiB (bank 0 to 2), so the chest's pickup code reads as it does.
struct FakeRam final : rando::Ram {
    std::vector<std::uint8_t> bytes=std::vector<std::uint8_t>(0x10000);
    explicit FakeRam(const std::vector<std::uint8_t>& image) { std::copy_n(image.begin(),0xC000,bytes.begin()); }
    std::uint8_t peek(std::uint16_t a) const override { return bytes[a]; }
    void poke(std::uint16_t a, std::uint8_t v) override { bytes[a]=v; }
};

void state_file() {
    ap::SlotState s;
    s.seed_name="12345"; s.player=2; s.delivery=ap::Delivery::remote_items;
    s.found={0x1001,0x2003}; s.confirmed={0x1001,0x3000};
    s.received={{ap::base_id+0x0F,1,ap::base_id+0x1001,1u},{ap::base_id+0x10000+20,0,-2,std::nullopt}};
    s.flags={{0x1001,1},{0x2003,0}};
    s.players={{1,"Bob\twith a tab"},{2,"Alis"}};
    s.placed[0x1001]={77,1,"Hookshot"};
    s.goal=true;
    s.hints={{{0x2200,1,ap::base_id+0x1001,ap::base_id+0x0F},""},{{0x2201,3,99,ap::base_id+0x100},"Bob's\tChest"}};
    s.told={0x2201};
    const auto back=ap::SlotState::parse(s.text());
    check(back && back->seed_name=="12345" && back->player==2 && back->delivery==ap::Delivery::remote_items,"state header round-trips");
    check(back->found==s.found && back->confirmed==s.confirmed,"found and confirmed round-trip (confirmed elsewhere too)");
    check(back->unsent()==std::vector<std::uint16_t>{0x2003},"the unsent checks are the found ones not confirmed");
    check(back->received.size()==2 && back->received[1].location==-2 && back->received[0].player==1,"received items round-trip");
    check(back->received[0].flags==1u && !back->received[1].flags && back->flags==s.flags,"item flags round-trip, unknown ones too");
    check(ap::SlotState::parse("psmodern-ap-state 1\nreceived\t5\t1\t7\n")->received.front().flags==std::nullopt,"an older state's items have no flags");
    check(back->players.at(1)=="Bob with a tab" && back->placed.at(0x1001).name=="Hookshot" && back->placed.at(0x1001).id==77,
          "names round-trip, tabs made spaces");
    check(back->goal && !back->goal_sent,"the goal round-trips");
    check(back->hints.size()==2 && back->hints[0].hint==s.hints[0].hint && back->hints[1].location_name=="Bob's Chest" &&
          back->told==s.told,"hints and the people who told them round-trip");
    check(!ap::SlotState::parse("something else\n"),"another file is refused");
    check(ap::SlotState::parse("psmodern-ap-state 1\nfuture\tkey\n").has_value(),"unknown lines are left for later versions");
    Temporary dir;
    std::filesystem::create_directories(dir.path);
    s.save(dir.path/"state.txt");
    check(ap::SlotState::load(dir.path/"state.txt")->text()==s.text(),"the state survives a restart");
    check(ap::SlotState::load(dir.path/"missing.txt")->found.empty(),"no file is an empty state");
}

void game_side(const rando::Catalog& catalog, const std::vector<std::uint8_t>& image) {
    const auto& locations=catalog.locations();
    const auto first=[&](rando::LocationKind kind, auto&& extra) -> const rando::Location& {
        for(const auto& l:locations) if(l.kind==kind && extra(l)) return l;
        throw std::runtime_error("no such location");
    };
    const auto& chest=first(rando::LocationKind::item_chest,[](const auto& l) { return l.record!=0; });
    const auto& npc=first(rando::LocationKind::npc,[](const auto& l) { return l.flag!=0 && !l.flag_when_zero; });
    const auto& gift=first(rando::LocationKind::gift,[](const auto&) { return true; });
    const auto& buried=first(rando::LocationKind::search,[](const auto&) { return true; });
    const auto& shop=first(rando::LocationKind::shop_slot,[](const auto& l) { return !l.fixed && !l.item_operands.empty(); });
    ap::Slot slot;
    slot.settings.npc_checks=true;
    slot.settings.companions=true;
    std::map<std::uint16_t,ap::Scouted> scouted;
    const auto own=[](rando::ItemId id) { return ap::Scouted{ap::base_id+id,1}; };
    scouted[chest.id]={ap::base_id+0x0F,2};        // another player's
    scouted[npc.id]=own(0x0B);
    scouted[gift.id]=own(0x2E);
    scouted[buried.id]=own(0x1C);
    scouted[shop.id]=own(0x21);
    const auto p=ap::build_placement(catalog,slot,scouted,1);
    ap::Game g(catalog,p,ap::Delivery::local_items,1,image);
    ap::SlotState state;
    state.player=1;
    FakeRam ram(image);
    check(g.found(ram,state).empty(),"nothing found at the start");
    const auto flag=static_cast<std::uint16_t>(image[chest.record+2]|(image[chest.record+3]<<8));
    check(flag==0xC600,"the first item chest is the Compass chest, which the new game starts done");
    ram.poke(0xC600,0xFF);                         // 00:0603, as a new game leaves them
    ram.poke(0xC604,0xFF);
    check(g.found(ram,state).empty(),"the chests a new game starts done are not found");
    ram.poke(0xC2E1,static_cast<std::uint8_t>(flag)); // the object check took the cleared flag (01:6997)
    ram.poke(0xC2E2,static_cast<std::uint8_t>(flag>>8));
    ram.poke(npc.flag,1);
    auto found=g.found(ram,state);
    check(found.size()==2 && std::count(found.begin(),found.end(),chest.id) && std::count(found.begin(),found.end(),npc.id),
          "a chest's done flag and a person's byte find their locations");
    state.found.insert(found.begin(),found.end());
    check(g.found(ram,state).empty(),"found locations are reported once");
    // Gifts and buried items by the item the game adds.
    check(!g.adding(0x4910,0x2E,state,ram).skip,"the slot's own gift is added");
    check(g.adding(0x28c2,0x1C,state,ram).location==buried.id,"a buried item by its item (00:28C2)");
    check(g.adding(0x2948,0x2E,state,ram).location==std::nullopt,"a chest's add is left to its flag");
    check(g.adding(0x1234,0,state,ram).skip,"an item 0 is never added");
    // A row chosen but not bought is forgotten once the party walks again, so
    // it cannot name a later chest or gift.
    g.shop_choice(static_cast<std::uint32_t>(shop.item_operands.front()),0x21);
    check(g.chosen_row()==shop.id,"the chosen row is remembered in the shop");
    {
        FakeRam in_shop(image); in_shop.poke(0xC202,0x0D);
        g.walking(in_shop); check(g.chosen_row()==shop.id,"still in the shop's scene: remembered");
        FakeRam walking(image); walking.poke(0xC202,0x0A);
        g.walking(walking); check(!g.chosen_row(),"walking a dungeon again: forgotten");
    }
    g.shop_choice(static_cast<std::uint32_t>(shop.item_operands.front()),0x21);
    check(g.adding(0x2c22,0x21,state,ram).location==shop.id,"a shop sale by its row (00:2BE6, then 00:2C22)");
    found=g.found(ram,state);
    check(found.size()==3 && std::count(found.begin(),found.end(),gift.id),"gift, buried item and sale are found at the next wait");
    state.found.insert(found.begin(),found.end());
    check(!g.adding(0x4910,0x2E,state,ram).location,"a gift found once is not found again");

    {
        // A gift's or buried item's carry check (00:282E) names the location
        // for the add that follows, and, while it is not yet sent, a carried
        // item is given anyway (a filler carried already, a second Laconian Pot).
        const auto named=[&](const char* name) -> const rando::Location& {
            return first(rando::LocationKind::gift,[&](const auto& l) { return l.name==name; });
        };
        const auto& cake=named("Cake seller");
        const auto& hapsby=named("Hapsby");
        const auto& hovercraft=named("Hovercraft");
        const auto& flute=first(rando::LocationKind::search,[](const auto& l) { return l.name=="Buried flute"; });
        const auto& shield=first(rando::LocationKind::search,[](const auto& l) { return l.name=="Buried shield"; });
        std::map<std::uint16_t,ap::Scouted> twins{{cake.id,own(0x25)},{hapsby.id,own(0x25)},{hovercraft.id,own(0x38)},
                                                  {flute.id,own(0x25)},{shield.id,own(0x25)}};
        ap::Game t(catalog,ap::build_placement(catalog,slot,twins,1),ap::Delivery::local_items,1,image);
        ap::SlotState ts; ts.player=1;
        FakeRam bag(image);
        bag.poke(rando::party::inventory,0x25);
        bag.poke(rando::party::inventory_count,1);
        check(t.carry_check(hapsby.carry_checks.front(),0x25,ts,bag),"a carried filler at an unsent gift is given anyway");
        check(t.adding(0x1234,0x25,ts,bag).location==hapsby.id,"and the add is that gift's, not the first gift holding the item");
        ts.found.insert(hapsby.id);
        check(!t.carry_check(hapsby.carry_checks.front(),0x25,ts,bag),"sent: the spot asks as the cartridge does");
        bag.poke(rando::party::inventory,0);
        check(!t.carry_check(cake.carry_checks.front(),0x25,ts,bag),"not carried: the game gives it itself");
        check(t.adding(0x1234,0x25,ts,bag).location==cake.id,"the cake seller's add");
        check(!t.carry_check(hovercraft.carry_checks.front()-10,0x25,ts,bag),"another check of the same gift (the Hovercraft's need of Hapsby) is not its own");
        bag.poke(rando::party::inventory,0x38);
        check(t.carry_check(hovercraft.carry_checks.front(),0x38,ts,bag),"a second Laconian Pot is given while the first is carried");
        check(t.adding(0x1234,0x38,ts,bag).location==hovercraft.id,"the Hovercraft spot's add");
        bag.poke(rando::party::area,1);
        bag.poke(rando::party::inventory,0x25);
        check(t.carry_check(0x28B7,0x25,ts,bag),"the buried shield's spot, by its location number");
        check(!t.adding(0x2948,0x30,ts,bag).location && t.adding(0x28c2,0x25,ts,bag).location==flute.id,
              "a check speaks only for the add right after it (a chest's came between)");
        check(t.carry_check(0x28B7,0x25,ts,bag),"the shield's spot asks again");
        check(t.adding(0x28c2,0x25,ts,bag).location==shield.id,"the shield's search, not the flute's");
        check(!t.carry_check(0x28B7,0x24,ts,bag) && !t.adding(0x1234,0x24,ts,bag).location,"an item placed nowhere there asks as always");
    }
    {
        // Gifts holding stand-ins (one item for all) are told apart by where
        // their code calls 00:279F: the Torch trade returns to 01:5424.
        const auto& nekise=first(rando::LocationKind::gift,[](const auto& l) { return l.name=="Nekise's gift"; });
        const auto& torch=first(rando::LocationKind::gift,[](const auto& l) { return l.name=="Torch trade"; });
        ap::Game t(catalog,ap::build_placement(catalog,slot,{{nekise.id,{ap::base_id+0x0F,2}},{torch.id,{ap::base_id+0x10,2}}},1),
                   ap::Delivery::remote_items,1,image);
        ap::SlotState ts; ts.player=1;
        FakeRam bag(image);
        check(t.adding(0x5424,ap::stand_in_item,ts,bag).location==torch.id,"the Torch trade's stand-in is the Torch trade's");
        ts.found.insert(torch.id);
        check(!t.adding(0x5424,ap::stand_in_item,ts,bag).location,"once sent it is not sent again");
        check(t.adding(0x4910,ap::stand_in_item,ts,bag).location==nekise.id,"Nekise's by his own call");
    }
    {
        // Dr. Mad's reward is the fight's (01:4A30): found by its done flag
        // ($C518), and named while pending like a chest.
        const auto& mad=first(rando::LocationKind::gift,[](const auto& l) { return l.name=="Dr. Mad's reward"; });
        ap::Game t(catalog,ap::build_placement(catalog,slot,{{mad.id,{ap::base_id+0x0F,2}}},1),ap::Delivery::remote_items,1,image);
        ap::SlotState ts; ts.player=1;
        FakeRam fight(image);
        check(t.found(fight,ts).empty(),"before the fight Dr. Mad's reward is not found");
        fight.poke(0xC2E1,0x18); fight.poke(0xC2E2,0xC5);
        check(t.pending_object(fight)==mad.id,"his reward pending: the opened object is his gift");
        check(t.adding(0x2948,ap::stand_in_item,ts,fight).skip,"the stand-in reward is not added to the bag");
        fight.poke(0xC518,0xFF);
        const auto won=t.found(fight,ts);
        check(won.size()==1 && won.front()==mad.id,"once won, the reward's flag finds it");
    }
    {
        // Tajim (01:5438) refuses at once when Noah wears the item he gives: an
        // equipped item is not in the bag, so the carry check never hears of it.
        const auto& tajim=first(rando::LocationKind::gift,[](const auto& l) { return l.name=="Tajim's reward"; });
        ap::Game t(catalog,ap::build_placement(catalog,slot,{{tajim.id,own(0x18)}},1),ap::Delivery::local_items,1,image);
        ap::SlotState ts; ts.player=1;
        FakeRam worn(image);
        check(!t.worn_check(0x18,ts,worn),"Noah not wearing it: Tajim checks the bag as the cartridge does");
        worn.poke(0xC43B,0x18);
        check(t.worn_check(0x18,ts,worn),"Noah wears Tajim's item, unsent: the duel goes on");
        check(t.adding(0x54CB,0x18,ts,worn).location==tajim.id,"and the add is Tajim's");
        check(!t.worn_check(0x19,ts,worn),"another item is not his");
        ts.found.insert(tajim.id);
        check(!t.worn_check(0x18,ts,worn),"sent: he refuses as in the cartridge");
    }

    // Delivery: one received item per wait, counted in the save's tail.
    state.players[2]="Bob";
    state.received={{ap::base_id+0x02,2,ap::base_id+0x1234},{ap::base_id+0x10000+300,0,-2},
                    {ap::base_id+ap::companion_offset,2,1},{ap::base_id+0x03,2,2}};
    ram.poke(rando::party::inventory_count,0);
    auto r=g.deliver(ram,state,false,0);
    check(ram.peek(rando::party::inventory)==0x02 && ram.peek(rando::party::inventory_count)==1 && ap::Game::given(ram)==1,
          "an item goes into the bag and the count advances");
    check(r.notices.size()==1 && r.notices[0]=="Received "+catalog.item_name(0x02)+" from Bob","the note names the sender");
    r=g.deliver(ram,state,true,1);
    check((ram.peek(rando::party::money)|(ram.peek(rando::party::money+1)<<8))==300 && r.notices[0]=="Recebeu 300 mesetas",
          "meseta into the purse; a starting item has no sender");
    g.deliver(ram,state,false,2);
    check(ram.peek(rando::party::inventory+1)==rando::item::companion_token,"a Progressive Companion arrives as the ALLY item");
    ram.poke(rando::party::inventory_count,rando::party::inventory_slots);
    r=g.deliver(ram,state,false,3);
    check(ap::Game::given(ram)==3 && r.notices.size()==1 && r.notices[0].rfind("Bag full",0)==0,"a full bag keeps the item waiting");
    r=g.deliver(ram,state,false,4);
    check(r.notices.empty(),"the full bag's note is not repeated at once");
    ram.poke(rando::party::inventory_count,5);
    g.deliver(ram,state,false,5);
    check(ap::Game::given(ram)==4 && ram.peek(rando::party::inventory+5)==0x03,"the waiting item comes once there is room");
    check(g.deliver(ram,state,false,6).notices.empty() && ap::Game::given(ram)==4,"nothing more to deliver");
    // An older save (count back to 0) is given everything again.
    ram.poke(ap::save_tail::received,0); ram.poke(ap::save_tail::received+1,0);
    g.deliver(ram,state,false,7);
    check(ap::Game::given(ram)==1,"an older save is given the items after its count");

    // Where the party is, for trackers.
    {
        FakeRam where(image);
        where.poke(0xC202,0x0B); where.poke(0xC30D,16); where.poke(0xC30C,0x65);
        check(ap::Game::place_of(where)=="dungeon:16:101","a dungeon floor and cell");
        where.poke(0xC202,0x09); where.poke(0xC308,1); where.poke(0xC309,12);
        check(ap::Game::place_of(where)=="map:1:12","a map: its area and location");
        where.poke(0xC202,0x0D);
        check(ap::Game::place_of(where).empty(),"elsewhere (a battle, a scene): nothing new");
    }

    // Tones: the server's flags colour an item's name in the notes (the
    // host font's markers, the same as retro::toned()).
    check(ap::tone_of(1)==ap::Tone::progression && ap::tone_of(3)==ap::Tone::progression && ap::tone_of(2)==ap::Tone::useful &&
          ap::tone_of(4)==ap::Tone::trap && ap::tone_of(0)==ap::Tone::filler,"the server's flags name the tone");
    for(const auto tone:{ap::Tone::none,ap::Tone::progression,ap::Tone::useful,ap::Tone::filler,ap::Tone::trap})
        check(ap::toned("Laconian Pot",tone)==app::retro::toned("Laconian Pot",static_cast<unsigned>(tone)),"both sides write the same markers");
    {
        ap::SlotState toned=state;
        toned.received={{ap::base_id+0x02,2,ap::base_id+0x1234,1u}};
        FakeRam room(image);
        room.poke(rando::party::inventory_count,0);
        const auto n=g.deliver(room,toned,false,0);
        check(n.notices.size()==1 && n.notices[0]=="Received "+ap::toned(catalog.item_name(0x02),ap::Tone::progression)+" from Bob",
              "a progression item's name in its tone");
        check(g.item_tone(ap::base_id+0x02,toned)==ap::Tone::progression && g.item_tone(ap::base_id+0x03,toned)==ap::Tone::none,
              "an item's tone is the flags it came with; unknown, none");
        toned.flags[0x1234]=2;
        check(g.location_tone(0x1234,toned)==ap::Tone::useful && g.location_tone(0x1235,toned)==ap::Tone::none,"a location's tone, scouted");
        // Enhanced windows: the item a message names, in its tone; the
        // location being opened decides for the item it shows.
        app::retro::StandInNames names;
        names.item_tones[0x25]=3;
        static const std::array<std::uint8_t,8192> work{};
        const app::retro::Cartridge plain(image,work);
        const app::retro::Cartridge cart(image,work,nullptr,&names);
        const auto burger=plain.item_name(0x25);
        check(plain.given_item_name(0x25)==burger && cart.item_name(0x25)==burger,"no tones without Archipelago; lists stay plain");
        check(cart.given_item_name(0x25)==app::retro::toned(burger,3) && cart.given_item_name(0x24)==plain.item_name(0x24),
              "a message's own item in its tone; an item without one as it is");
        names.current_item=0x25; names.current_tone=1;
        check(cart.given_item_name(0x25)==app::retro::toned(burger,1),"the opened location's tone first");
    }

    // Experience: to Alis in the party, levels at once and the game's refresh.
    FakeRam xp(image);
    ram.poke(ap::save_tail::received,0);
    xp.poke(rando::party::leader,1);                                    // active
    xp.poke(rando::party::leader+rando::party::level,1);
    ap::SlotState s2;
    s2.player=1;
    s2.received={{ap::base_id+ap::xp_offset+5000,2,1}};
    r=g.deliver(xp,s2,false,0);
    check((xp.peek(rando::party::leader+3)|(xp.peek(rando::party::leader+4)<<8))==5000,"XP reaches Alis's record");
    check(xp.peek(rando::party::leader+rando::party::level)>1 && !r.calls.empty() && r.calls[0].routine==rando::party::refresh,
          "Alis gains her levels at once, then the game's refresh");

    // An item link group's item found at one of the slot's own chests was
    // given there: the server's copy is counted, not given again.
    {
        ap::Slot linked;
        linked.settings=slot.settings;
        linked.link_groups={3};
        auto with_group=scouted;
        with_group[chest.id]={ap::base_id+0x0F,3};
        ap::Game lg(catalog,ap::build_placement(catalog,linked,with_group,1),ap::Delivery::local_items,1,image);
        FakeRam lr(image);
        ap::SlotState s4; s4.player=1;
        s4.received={{ap::base_id+0x0F,1,ap::base_id+chest.id},{ap::base_id+0x0F,2,ap::base_id+chest.id}};
        lg.deliver(lr,s4,false,0);
        check(ap::Game::given(lr)==1 && lr.peek(rando::party::inventory_count)==0,"a linked item found here is not given twice");
        lg.deliver(lr,s4,false,1);
        check(lr.peek(rando::party::inventory_count)==1,"the same item found by another player is given");
    }
    // Remote Items: the slot's own gift is kept in place, the server's copy is counted silently.
    slot.delivery=ap::Delivery::remote_items;
    const auto remote=ap::build_placement(catalog,slot,scouted,1);
    ap::Game rg(catalog,remote,ap::Delivery::remote_items,1,image);
    FakeRam rr(image);
    ap::SlotState s3;
    s3.player=1;
    s3.received={{ap::base_id+0x2E,1,ap::base_id+gift.id},{ap::base_id+0x0B,1,ap::base_id+npc.id}};
    r=rg.deliver(rr,s3,false,0);
    check(r.notices.empty() && ap::Game::given(rr)==1 && rr.peek(rando::party::inventory_count)==0,
          "Remote Items: an own gift's copy from the server is not given twice");
    r=rg.deliver(rr,s3,false,1);
    check(rr.peek(rando::party::inventory)==0x0B && r.notices[0]=="Received "+catalog.item_name(0x0B),
          "Remote Items: an own person's item comes from the server, with no sender named");

    // Hints: a hint person's telling, and its text for this world and another.
    const auto& person=first(rando::LocationKind::npc,[](const auto& l) { return l.hint!=0; });
    g.heard(static_cast<std::uint16_t>(person.hint_message+1000));
    check(g.take_told().empty(),"another message tells nothing");
    g.heard(person.hint_message); g.heard(person.hint_message);
    check(g.take_told()==std::vector<std::uint16_t>{person.id} && g.take_told().empty(),"a telling is handed over once");
    ap::SlotState hs; hs.player=1; hs.players[2]="Bob";
    const ap::SlotState::Hint at_home{{person.id,1,ap::base_id+chest.id,ap::base_id+0x0F},""};
    check(g.hint_text(at_home,hs,false)=="Hint: "+catalog.item_name(0x0F)+" is in "+chest.region_en+".","a hint in this world names the region");
    check(g.hint_text(at_home,hs,true).rfind("Dica: ",0)==0 && g.hint_text(at_home,hs,true).find(chest.region_pt)!=std::string::npos,
          "and in Portuguese");
    const ap::SlotState::Hint other{{person.id,2,1234,ap::base_id+ap::companion_offset},"Bob's Chest"};
    check(g.hint_text(other,hs,false)=="Hint: Progressive Companion is in Bob's world: Bob's Chest.","a hint in another world names it");
    check(g.hint_text({other.hint,""},hs,false)=="Hint: Progressive Companion is in Bob's world.","before its name is known");

    // The stand-in: another player's item in a chest and a shop slot, our
    // meseta at a fight reward (Local Items).
    {
        const auto& fight=first(rando::LocationKind::fight_reward,[](const auto&) { return true; });
        std::map<std::uint16_t,ap::Scouted> sc{{chest.id,{ap::base_id+0x0F,2}},{shop.id,{ap::base_id+0x10,2}},
                                               {fight.id,{ap::base_id+ap::money_offset+50,1}}};
        ap::Slot local; local.settings=slot.settings;
        ap::Game sg(catalog,ap::build_placement(catalog,local,sc,1),ap::Delivery::local_items,1,image);
        check(sg.stand_in_at(chest.id) && sg.stand_in_at(shop.id) && sg.stand_in_at(fight.id),"the three are stand-ins");
        ap::SlotState ss; ss.player=1; ss.players[2]="Bob";
        ss.placed[chest.id]={ap::base_id+0x0F,2,"Hookshot"};
        ss.placed[shop.id]={ap::base_id+0x10,2,""};
        ss.own[fight.id]=ap::base_id+ap::money_offset+50;
        check(sg.stand_in_label(chest.id,ss,false)=="Hookshot" && sg.stand_in_label(shop.id,ss,false)=="AP ITEM" &&
              sg.stand_in_label(fight.id,ss,false)=="50 meseta","a stand-in is named after what it stands for");
        FakeRam sr(image);
        const auto flag_of=[&](const rando::Location& l) { return static_cast<std::uint16_t>(image[l.record+2]|(image[l.record+3]<<8)); };
        const auto pend=[&](std::uint16_t flag) { sr.poke(0xC2E1,static_cast<std::uint8_t>(flag)); sr.poke(0xC2E2,static_cast<std::uint8_t>(flag>>8)); };
        pend(flag_of(chest));
        check(sg.pending_object(sr)==chest.id,"the pending done flag names the chest");
        check(sg.adding(0x2948,ap::stand_in_item,ss,sr).skip,"a chest's stand-in is never added");
        check(sg.deliver(sr,ss,false,0).notices.empty(),"another player's item gives nothing here");
        pend(flag_of(fight));
        const auto took=sg.adding(0x2948,ap::stand_in_item,ss,sr);
        check(took.skip && took.taken==fight.id,"a fight's stand-in is never added; its own content is to be given");
        ss.taken.push_back(*took.taken);
        check(!sg.adding(0x2948,ap::stand_in_item,ss,sr).taken,"taken once");
        sr.poke(rando::party::money,0); sr.poke(rando::party::money+1,0);
        auto given=sg.deliver(sr,ss,false,1);
        check(sr.peek(rando::party::money)==50 && given.notices.size()==1 && given.notices[0]=="Received 50 meseta" &&
              (sr.peek(ap::save_tail::own_given)|(sr.peek(ap::save_tail::own_given+1)<<8))==1,
              "our meseta behind a stand-in is given by the client, and the save counts it");
        check(sg.deliver(sr,ss,false,2).notices.empty() && sr.peek(rando::party::money)==50,"given once to this save");
        // An older save (or one reloaded before it was given) is given it again,
        // like the received items: the list is kept in state.txt.
        sr.poke(ap::save_tail::own_given,0);
        given=sg.deliver(sr,ss,false,3);
        check(sr.peek(rando::party::money)==100 && given.notices.size()==1,"a save that never got it is given it");
        const auto back=ap::SlotState::parse(ss.text());
        check(back && back->taken==ss.taken,"the taken list round-trips");
        // A state from before the list: rebuilt from the found stand-ins with own content.
        ap::SlotState old; old.player=1; old.own=ss.own; old.found={fight.id,chest.id};
        sg.list_taken(old);
        check(old.taken_listed && old.taken==std::vector<std::uint16_t>{fight.id},"an older state's taken list is rebuilt");
        old.found.insert(shop.id); sg.list_taken(old);
        check(old.taken.size()==1,"and only once");
        check(sg.stand_in_rows().size()==1 && sg.stand_in_rows()[0].second==shop.id,"the stand-in shop row is known");
        sg.shop_choice(static_cast<std::uint32_t>(shop.item_operands.front()),ap::stand_in_item);
        check(!sg.refused_sale(ss,false),"a stand-in sells once");
        const auto sale=sg.adding(0x2c22,ap::stand_in_item,ss,sr);
        check(sale.location==shop.id && sale.skip,"the sale finds its slot and is never added");
        ss.found.insert(shop.id);
        sg.shop_choice(static_cast<std::uint32_t>(shop.item_operands.front()),ap::stand_in_item);
        check(sg.refused_sale(ss,false)==std::optional<std::string>("This item was already bought"),"and is refused after");
        check(ap::font_name("\u00c6ther Cryst\u00e5l \u00d8verlord \u00e9t\u00e9")=="AEther Crystal Overlord \u00e9t\u00e9",
              "letters the font lacks become their plain form, the ones it has stay");
    }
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
        state_file();
        screen(argc>2 ? argv[2] : "");
        if(argc<2 || std::string(argv[1]).empty()) { std::cout<<"no cartridge: catalog tests skipped\n"; return 77; }
        std::ifstream in(argv[1],std::ios::binary);
        if(!in) { std::cout<<"cannot read "<<argv[1]<<": catalog tests skipped\n"; return 77; }
        const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(in)),{});
        const rando::Catalog catalog(image);
        slot_data(catalog,PSMODERN_SOURCE_DIR);
        placement(catalog,image);
        game_side(catalog,image);
        if(argc>2) {
            app::RomList list;
            list.us=std::filesystem::path(argv[1]);
            std::vector<std::uint32_t> pixels(256*192);
            app::StartScreen start(list,app::StartAction::archipelago,true,true,true,true);
            check(start.entries().size()==9 && start.entries()[2]==app::StartAction::archipelago,"ARCHIPELAGO comes under RANDOMIZER");
            start.render(pixels);
            write_ppm(std::filesystem::path(argv[2])/"start_screen.ppm",pixels);
        }
        std::cout<<"Archipelago client tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAILED: "<<e.what()<<"\n";
        return 1;
    }
}
