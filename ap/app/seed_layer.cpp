// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/app/seed_layer.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>

namespace psmodern::ap {
ArchipelagoLayer::ArchipelagoLayer(SlotStart start, Game game, SlotState state)
    : file_(start.folder/"state.txt"), state_(std::move(state)), game_(std::move(game)),
      link_(std::move(start),state_,[this] { save(); }) {
    save();
}

void ArchipelagoLayer::save() {
    try {
        state_.save(file_);
        save_failed_=false;
    } catch(const std::exception& e) {
        if(!save_failed_) {
            std::cerr<<"Archipelago: "<<e.what()<<"\n";
            pending_.push_back("Archipelago: cannot save the slot's state");
        }
        save_failed_=true;
    }
}

void record_error(const std::filesystem::path& root, const std::string& what) {
    std::cerr<<"Archipelago: "<<what<<"\n";
    std::error_code error;
    std::filesystem::create_directories(root,error);
    std::ofstream out(root/"last-error.txt",std::ios::app);
    const auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    char stamp[32]{};
    std::strftime(stamp,sizeof stamp,"%Y-%m-%d %H:%M:%S",std::localtime(&now));
    out<<stamp<<"  "<<what<<"\n";
}

void ArchipelagoLayer::failed(const char* where, const std::exception& e) {
    record_error(file_.parent_path(),std::string(where)+": "+e.what());
    if(!failure_noted_) pending_.push_back(std::string("Archipelago error (")+where+"): "+e.what());
    failure_noted_=true;
}

void ArchipelagoLayer::frame(bool portuguese, std::vector<std::string>& notes) {
    for(auto& note:pending_) notes.push_back(std::move(note));
    pending_.clear();
    try { link_.poll(portuguese,notes); } catch(const std::exception& e) { failed("link",e); }
}

rando::Session::Result ArchipelagoLayer::service(rando::Ram& ram, bool portuguese, std::uint64_t frame) {
    try { return serve(ram,portuguese,frame); }
    catch(const std::exception& e) { failed("service",e); return {}; }
}

rando::Session::Result ArchipelagoLayer::serve(rando::Ram& ram, bool portuguese, std::uint64_t frame) {
    rando::Session::Result result;
    const auto found=game_.found(ram,state_);
    if(!found.empty()) {
        for(const auto id:found) {
            state_.found.insert(id);
            const auto placed=state_.placed.find(id);
            if(placed==state_.placed.end()) continue;           // the slot's own item: the game shows it
            const auto& p=placed->second;
            const auto who=state_.player_name(p.player);
            std::string note;
            if(portuguese) note=(p.name.empty() ? std::string("Enviou um item") : "Enviou "+p.name)+" para "+who;
            else note=(p.name.empty() ? std::string("Sent an item") : "Sent "+p.name)+" to "+who;
            if(!link_.online()) note+=portuguese ? " (ao conectar)" : " (once online)";
            result.notices.push_back(std::move(note));
        }
        save();
        link_.send();
    }
    // Hints after the people's windows close, as the randomizer's.
    for(const auto person:game_.take_told()) {
        link_.told(person);
        for(const auto& h:state_.hints)
            if(h.hint.person==person) result.hints.push_back(game_.hint_text(h,state_,portuguese));
    }
    auto delivered=game_.deliver(ram,state_,portuguese,frame);
    for(auto& n:delivered.notices) result.notices.push_back(std::move(n));
    result.calls=std::move(delivered.calls);
    return result;
}

bool ArchipelagoLayer::adding(rando::Ram&, std::uint16_t back, std::uint8_t item) {
    try { return game_.adding(back,item,state_).skip; }
    catch(const std::exception& e) { failed("item add",e); return item==0; }
}

void ArchipelagoLayer::shop_choice(std::optional<std::uint32_t> row, std::uint8_t item) { game_.shop_choice(row,item); }

void ArchipelagoLayer::heard(std::uint16_t message) {
    try { game_.heard(message); }
    catch(const std::exception& e) { failed("hint",e); }
}

void ArchipelagoLayer::ending() {
    if(state_.goal) return;
    state_.goal=true;
    save();
    link_.send();
}

std::shared_ptr<ArchipelagoLayer> make_layer(const SlotStart& start, const app::SessionRoms& session) {
    const auto& english=session.images[0];
    const auto& portuguese=session.images[1];
    const auto& base_image=english ? *english : *session.image(session.active);
    rando::Catalog catalog(base_image);
    std::ifstream in(start.folder/"placement.txt",std::ios::binary);
    std::ostringstream text;
    text<<in.rdbuf();
    auto placement=rando::read_placement(catalog,text.str());
    if(!placement) throw std::runtime_error("The Archipelago slot's placement.txt cannot be read.");
    placement->seeded=true;
    auto state=SlotState::load(start.folder/"state.txt");
    if(!state) throw std::runtime_error("The Archipelago slot's state.txt cannot be read; it is kept as it is.");
    if(state->seed_name.empty()) state->seed_name=start.seed_name;
    if(!state->player) state->player=start.player;
    if(!start.seed_name.empty()) state->delivery=start.delivery;
    std::optional<std::array<std::string,65>> names;
    if(portuguese) {
        const rando::Catalog pt(*portuguese);
        names.emplace();
        for(rando::ItemId id=rando::item::first;id<=rando::item::last;++id) (*names)[id]=pt.item_name(id);
    }
    Game game(std::move(catalog),std::move(*placement),state->delivery,state->player,base_image,names ? &*names : nullptr);
    return std::make_shared<ArchipelagoLayer>(start,std::move(game),std::move(*state));
}
}
