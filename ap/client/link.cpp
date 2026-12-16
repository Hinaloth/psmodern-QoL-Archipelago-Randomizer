// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/client/link.h"
#include "ap/client/network.h"
#include <list>
#include <map>

namespace psmodern::ap {
namespace {
constexpr int items_others_and_start=0b101, items_all=0b111;

std::string refusal_text(const std::list<std::string>& reasons, bool pt) {
    for(const auto& r:reasons) {
        if(r=="InvalidSlot") return pt ? "o servidor não tem esse slot" : "the server has no such slot";
        if(r=="InvalidGame") return pt ? "esse slot não é de PSModern" : "that slot is not a PSModern slot";
        if(r=="InvalidPassword") return pt ? "a senha está errada" : "the password is wrong";
        if(r=="IncompatibleVersion") return pt ? "versão do Archipelago incompatível" : "incompatible Archipelago version";
    }
    return reasons.empty() ? std::string(pt ? "recusado" : "refused") : reasons.front();
}
}

Link::Link(SlotStart start, SlotState& state, std::function<void()> save)
    : start_(std::move(start)), state_(state), save_(std::move(save)) {}

Link::~Link()=default;

void Link::attempt(Clock::time_point now) {
    attempt_started_=now;
    lost_=just_connected_=other_room_=false;
    errors_=0;
    refusal_.clear();
    Network::Handlers h;
    h.socket_error=[this](const std::string&) { ++errors_; };
    h.room_info=[this] {
        network_->connect_slot(start_.slot,start_.password,
                               start_.delivery==Delivery::remote_items ? items_all : items_others_and_start);
    };
    // The reason is worded when the poll acts on it (the language is known there).
    h.refused=[this](const std::list<std::string>& reasons) {
        std::string joined;
        for(const auto& r:reasons) joined+=(joined.empty() ? "" : "\n")+r;
        refusal_=joined.empty() ? std::string("?") : joined;
    };
    h.connected=[this](const std::string& data) { slot_data_=data; just_connected_=true; };
    h.disconnected=[this] { lost_=true; };
    h.received=[this](const std::vector<Network::Item>& items) {
        if(items.empty()) return;
        const auto index=static_cast<std::size_t>(std::max(0,items.front().index));
        if(index>state_.received.size()) { network_->sync(); return; }
        state_.received.resize(index);
        for(const auto& i:items) state_.received.push_back({i.item,i.player,i.location,i.flags});
        save_();
    };
    h.checked=[this](const std::vector<std::int64_t>& locations) {
        for(const auto l:locations) {
            const auto id=l-base_id;
            if(id>=0 && id<=0xFFFF) state_.confirmed.insert(static_cast<std::uint16_t>(id));
        }
        save_();
    };
    h.located=[this](const std::vector<Network::Item>& items) {
        for(const auto& i:items) {
            const auto id=i.location-base_id;
            if(id<0 || id>0xFFFF) continue;
            state_.flags[static_cast<std::uint16_t>(id)]=i.flags;
            if(i.player==state_.player) {
                state_.placed.erase(static_cast<std::uint16_t>(id));
                state_.own[static_cast<std::uint16_t>(id)]=i.item;
            } else {
                state_.own.erase(static_cast<std::uint16_t>(id));
                state_.placed[static_cast<std::uint16_t>(id)]={i.item,i.player,{}};
            }
        }
        name_placed();
        save_();
    };
    h.names=[this] { name_placed(); save_(); };
    network_=std::make_unique<Network>(start_.uuid_file.string(),game_name,start_.server,start_.certificates.string(),std::move(h));
}

void Link::name_placed() {
    if(!network_) return;
    for(auto& h:state_.hints) {
        if(!h.location_name.empty() || h.hint.player==state_.player) continue;
        auto name=network_->location_name(h.hint.location,h.hint.player);
        if(name!="Unknown") h.location_name=std::move(name);
    }
    for(auto& [id,p]:state_.placed) {
        if(!p.name.empty()) continue;
        auto name=network_->item_name(p.id,p.player);
        if(name!="Unknown") p.name=std::move(name);
    }
}

void Link::fail(Clock::time_point now, bool pt, std::vector<std::string>& notes) {
    network_.reset();
    online_=false;
    ++failures_;
    if(failures_==1 && !was_online_ && !ever_online_)
        notes.push_back(pt ? "Archipelago offline: nova tentativa a cada 5 segundos" : "Archipelago offline: retrying every 5 seconds");
    if(failures_==quick_attempts)
        notes.push_back(pt ? "Servidor inalcançável: nova tentativa a cada 30 segundos" : "Server unreachable: retrying every 30 seconds");
    attempt_at_=now+(failures_>=quick_attempts ? slow_retry : quick_retry);
}

void Link::connected(bool pt, std::vector<std::string>& notes) {
    const auto seed=network_->seed_name();
    if(!state_.seed_name.empty() && seed!=state_.seed_name) {
        notes.push_back(pt ? "O servidor tem outra sala: jogando offline" : "The server hosts another room: playing offline");
        network_.reset();
        stopped_=true;
        return;
    }
    state_.seed_name=seed;
    state_.player=network_->player();
    online_=true;
    place_sent_.clear();
    if(!place_.empty()) { network_->set_place(place_); place_sent_=place_; }
    failures_=0;
    notes.push_back(ever_online_ ? (pt ? "Reconectado ao Archipelago" : "Reconnected to Archipelago")
                                 : (pt ? "Conectado ao Archipelago" : "Connected to Archipelago"));
    ever_online_=true;
    for(const auto& [n,name]:network_->players()) state_.players[n]=name;
    // The slot's hints, kept with their names while they stay the same.
    std::vector<SlotState::Hint> hints;
    for(const auto& h:read_slot_hints(slot_data_)) {
        SlotState::Hint kept{h,{}};
        for(const auto& old:state_.hints) if(old.hint==h) kept.location_name=old.location_name;
        hints.push_back(std::move(kept));
    }
    state_.hints=std::move(hints);
    name_placed();
    for(const auto l:network_->checked_locations()) {
        const auto id=l-base_id;
        if(id>=0 && id<=0xFFFF) state_.confirmed.insert(static_cast<std::uint16_t>(id));
    }
    std::vector<std::int64_t> slot;
    for(const auto l:network_->missing_locations()) slot.push_back(l);
    for(const auto l:network_->checked_locations()) slot.push_back(l);
    if(!slot.empty()) network_->scout(slot);
    const auto unsent=state_.unsent().size();
    if(unsent)
        notes.push_back(pt ? std::to_string(unsent)+" locais achados offline enviados"
                           : std::to_string(unsent)+(unsent==1 ? " location" : " locations")+" found offline sent");
    send();
    send_hints();
    save_();
}

void Link::told(std::uint16_t person) {
    if(state_.told.insert(person).second) save_();
    send_hints();
}

void Link::send_hints() {
    if(!online_ || !network_) return;
    std::map<int,std::vector<std::int64_t>> by_player;
    for(const auto& h:state_.hints) if(state_.told.count(h.hint.person)) by_player[h.hint.player].push_back(h.hint.location);
    for(const auto& [player,locations]:by_player) network_->create_hints(player,locations);
}

void Link::place(const std::string& where) {
    if(where.empty()) return;
    // "dungeon:<floor>:<cell>": the same floor is the same place.
    auto floor_of=[](const std::string& p) {
        return p.starts_with("dungeon:") ? p.substr(0,p.rfind(':')) : p;
    };
    if(!place_.empty() && where.starts_with("dungeon:") && floor_of(where)==floor_of(place_)) return;
    place_=where;
    if(online_ && network_ && place_!=place_sent_) { network_->set_place(place_); place_sent_=place_; }
}

void Link::send() {
    if(!online_ || !network_) return;
    std::vector<std::int64_t> ids;
    for(const auto id:state_.unsent()) ids.push_back(base_id+id);
    if(!ids.empty()) network_->check(ids);
    if(state_.goal) { network_->goal(); state_.goal_sent=true; }
}

void Link::poll(bool pt, std::vector<std::string>& notes, Clock::time_point now) {
    if(stopped_) return;
    if(!network_) {
        if(now>=attempt_at_) attempt(now);
        return;
    }
    network_->poll();
    if(!refusal_.empty()) {
        std::list<std::string> reasons;
        for(std::string::size_type at=0;at<=refusal_.size();) {
            const auto end=refusal_.find('\n',at);
            reasons.push_back(refusal_.substr(at,end==std::string::npos ? std::string::npos : end-at));
            if(end==std::string::npos) break;
            at=end+1;
        }
        notes.push_back((pt ? "Archipelago recusou o slot (" : "Archipelago refused the slot (")+refusal_text(reasons,pt)+
                        (pt ? "): jogando offline" : "): playing offline"));
        network_.reset();
        online_=false;
        stopped_=true;
        return;
    }
    if(just_connected_) {
        just_connected_=false;
        connected(pt,notes);
        if(stopped_) return;
    }
    if(lost_) {
        lost_=false;
        // A socket closing before the slot connects is the library's own
        // retry (wss:// then ws://): the attempt's timeout decides.
        if(online_) {
            network_.reset();
            online_=false;
            was_online_=true;
            failures_=0;
            notes.push_back(pt ? "Conexão perdida: nova tentativa a cada 5 segundos" : "Connection lost: retrying every 5 seconds");
            attempt_at_=now+quick_retry;
            return;
        }
    }
    // An attempt fails on a socket error (without a scheme the library tries
    // wss:// then ws://, so the second), or when it takes too long.
    const bool scheme=start_.server.rfind("ws://",0)==0 || start_.server.rfind("wss://",0)==0;
    if(!online_ && (errors_>=(scheme ? 1u : 2u) || now-attempt_started_>attempt_timeout)) fail(now,pt,notes);
}
}
