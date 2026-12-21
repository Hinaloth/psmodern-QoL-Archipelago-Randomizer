// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/client/connection.h"
#include "ap/client/network.h"
#include "ap/core/state.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <list>
#include <map>
#include <system_error>

namespace psmodern::ap {
namespace {
// Received items: from other worlds, and the starting inventory; from this
// world too with Remote Items (bit 1). The slot data says which, so the client
// connects with the narrow set and widens it once it knows.
constexpr int items_others_and_start=0b101, items_all=0b111;

std::string refusal(const std::list<std::string>& reasons) {
    for(const auto& r:reasons) {
        if(r=="InvalidSlot") return "The server has no slot of that name.";
        if(r=="InvalidGame") return "That slot is not a PSModern slot.";
        if(r=="InvalidPassword") return "The password is wrong.";
        if(r=="IncompatibleVersion") return "The server's Archipelago version does not accept this client.";
        if(r=="InvalidItemsHandling") return "The server refused the client's item settings.";
    }
    return reasons.empty() ? "The server refused the slot." : "The server refused the slot ("+reasons.front()+").";
}

void write_text(const std::filesystem::path& path, const std::string& text) {
    auto temporary=path;
    temporary+=".new";
    {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        out<<text;
        if(!out) throw std::runtime_error("Cannot write "+path.string());
    }
    std::filesystem::rename(temporary,path);
}
}

struct Connection::Impl {
    ConnectionOptions options;
    const rando::Catalog catalog;   // a copy: the caller's may not outlive the connection
    std::unique_ptr<Network> client;
    Phase phase=Phase::connecting;
    std::string error, last_socket_error, seed_name;
    std::chrono::steady_clock::time_point started=std::chrono::steady_clock::now();
    bool stop=false;
    Slot slot;
    int player=0;
    std::size_t expected=0;
    std::map<std::uint16_t,Scouted> scouted;
    std::filesystem::path folder;
    rando::Placement placement;

    Impl(ConnectionOptions o, const rando::Catalog& c) : options(std::move(o)), catalog(c) {
        Network::Handlers h;
        h.socket_error=[this](const std::string& e) { last_socket_error=e; };
        h.room_info=[this] { client->connect_slot(options.slot,options.password,items_others_and_start); };
        h.refused=[this](const std::list<std::string>& reasons) { fail(refusal(reasons)); };
        h.connected=[this](const std::string& data) { connected(data); };
        h.located=[this](const std::vector<Network::Item>& items) { located(items); };
        client=std::make_unique<Network>(options.uuid_file.string(),game_name,options.server,options.certificates.string(),std::move(h));
    }

    void fail(std::string why) {
        if(phase==Phase::failed) return;
        phase=Phase::failed;
        error=std::move(why);
        stop=true;
    }

    void connected(const std::string& data) {
        if(phase!=Phase::connecting) return;
        try {
            seed_name=client->seed_name();
            player=client->player();
            slot=read_slot_data(data,catalog,seed_number(seed_name));
        } catch(const std::exception& e) {
            fail(e.what());
            return;
        }
        if(slot.delivery==Delivery::remote_items) client->update_items_handling(items_all);
        std::vector<std::int64_t> locations;
        for(const auto id:client->missing_locations()) locations.push_back(id);
        for(const auto id:client->checked_locations()) locations.push_back(id);
        expected=locations.size();
        phase=Phase::scouting;
        if(expected==0) { finish(); return; }
        client->scout(locations);
    }

    void located(const std::vector<Network::Item>& items) {
        if(phase!=Phase::scouting) return;
        for(const auto& item:items) {
            const auto id=item.location-base_id;
            if(id<0 || id>0xFFFF) { fail("The server sent a location this build does not know."); return; }
            scouted[static_cast<std::uint16_t>(id)]=Scouted{item.item,item.player,item.flags};
        }
        if(scouted.size()>=expected) finish();
    }

    void finish() {
        for(const auto& [id,content]:scouted) {
            bool known=false;
            for(const auto& l:catalog.locations()) if(l.id==id) { known=true; break; }
            if(!known) { fail("The server sent a location this build does not know."); return; }
        }
        try {
            placement=build_placement(catalog,slot,scouted,player);
            folder=options.root/folder_name(seed_name,options.slot);
            std::filesystem::create_directories(folder);
            write_text(folder/"placement.txt",rando::write_placement(catalog,placement));
            write_text(folder/"archipelago.txt","server "+options.server+"\nslot "+options.slot+"\n");
            // The scouted items' flags, which set a stand-in shop row's price
            // with Cheap Key Items, are in the state from the first start on.
            if(auto state=SlotState::load(folder/"state.txt")) {
                for(const auto& [id,content]:scouted) state->flags[id]=content.flags;
                state->save(folder/"state.txt");
            }
        } catch(const std::exception& e) {
            fail(std::string("The slot's folder cannot be written: ")+e.what());
            return;
        }
        phase=Phase::ready;
    }

    void poll() {
        if(client) client->poll();
        if(phase==Phase::connecting &&
           std::chrono::steady_clock::now()-started>std::chrono::seconds(timeout_seconds))
            fail(last_socket_error.empty() ? "The server does not answer." : "The server cannot be reached: "+last_socket_error);
        if(stop) client.reset();
    }
};

Connection::Connection(ConnectionOptions options, const rando::Catalog& catalog)
    : impl_(std::make_unique<Impl>(std::move(options),catalog)) {}
Connection::~Connection()=default;
void Connection::poll() { impl_->poll(); }
Connection::Phase Connection::phase() const { return impl_->phase; }
const std::string& Connection::error() const { return impl_->error; }
const std::filesystem::path& Connection::folder() const { return impl_->folder; }
const Slot& Connection::slot() const { return impl_->slot; }
const rando::Placement& Connection::placement() const { return impl_->placement; }
const std::string& Connection::seed_name() const { return impl_->seed_name; }
int Connection::player() const { return impl_->player; }
SlotStart Connection::start() const {
    SlotStart s;
    s.folder=impl_->folder;
    s.settings=impl_->slot.settings;
    s.delivery=impl_->slot.delivery;
    s.server=impl_->options.server;
    s.slot=impl_->options.slot;
    s.password=impl_->options.password;
    s.certificates=impl_->options.certificates;
    s.uuid_file=impl_->options.uuid_file;
    s.seed_name=impl_->seed_name;
    s.player=impl_->player;
    return s;
}
}
