// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/client/network.h"
// asio's deprecated rfc2818_verification reads OpenSSL structures that
// OpenSSL 4 made opaque (MSYS2 ships 4.x). Nothing here uses it (the TLS
// layer verifies with host_name_verification), so its header is skipped by
// defining its include guard first. The vendored asio stays unchanged.
#define ASIO_SSL_RFC2818_VERIFICATION_HPP
#include <apclient.hpp>
#include <apuuid.hpp>
#include <filesystem>

namespace psmodern::ap {
struct Network::Impl {
    std::unique_ptr<APClient> client;
};

Network::Network(const std::string& uuid_file, const std::string& game, const std::string& server,
                 const std::string& certificates, Handlers h) : impl_(std::make_unique<Impl>()) {
    std::string uuid;
    try {
        if(!uuid_file.empty()) std::filesystem::create_directories(std::filesystem::path(uuid_file).parent_path());
        uuid=ap_get_uuid(uuid_file);
    } catch(const std::exception&) {
        uuid=ap_get_uuid("");
    }
    auto& c=impl_->client;
    c=std::make_unique<APClient>(uuid,game,server,certificates);
    // Locations count as checked once the server says so (RoomUpdate), not
    // when sent: the client keeps unconfirmed checks to send again.
    c->set_receive_own_locations(true);
    if(h.socket_error) c->set_socket_error_handler(h.socket_error);
    if(h.room_info) c->set_room_info_handler(h.room_info);
    if(h.refused) c->set_slot_refused_handler(h.refused);
    if(h.connected) c->set_slot_connected_handler([f=h.connected](const nlohmann::json& data) { f(data.dump()); });
    if(h.located) c->set_location_info_handler([f=h.located](const std::list<APClient::NetworkItem>& items) {
        std::vector<Item> out;
        for(const auto& i:items) out.push_back({i.item,i.location,i.player,i.flags});
        f(out);
    });
    if(h.disconnected) c->set_socket_disconnected_handler(h.disconnected);
    if(h.received) c->set_items_received_handler([f=h.received](const std::list<APClient::NetworkItem>& items) {
        std::vector<Item> out;
        for(const auto& i:items) out.push_back({i.item,i.location,i.player,i.flags,i.index});
        f(out);
    });
    if(h.checked) c->set_location_checked_handler([f=h.checked](const std::list<int64_t>& locations) {
        f(std::vector<std::int64_t>(locations.begin(),locations.end()));
    });
    if(h.names) c->set_data_package_changed_handler([f=h.names](const nlohmann::json&) { f(); });
}
Network::~Network()=default;
void Network::poll() { impl_->client->poll(); }
void Network::connect_slot(const std::string& slot, const std::string& password, int items_handling) {
    impl_->client->ConnectSlot(slot,password,items_handling,{});
}
void Network::update_items_handling(int items_handling) { impl_->client->ConnectUpdate(true,items_handling,false,{}); }
void Network::scout(const std::vector<std::int64_t>& locations) {
    impl_->client->LocationScouts(std::list<std::int64_t>(locations.begin(),locations.end()));
}
std::string Network::seed_name() const { return impl_->client->get_seed(); }
int Network::player() const { return impl_->client->get_player_number(); }
std::set<std::int64_t> Network::missing_locations() const { return impl_->client->get_missing_locations(); }
std::set<std::int64_t> Network::checked_locations() const { return impl_->client->get_checked_locations(); }
bool Network::slot_connected() const { return impl_->client->get_state()==APClient::State::SLOT_CONNECTED; }
void Network::check(const std::vector<std::int64_t>& locations) {
    impl_->client->LocationChecks(std::list<int64_t>(locations.begin(),locations.end()));
}
void Network::goal() { impl_->client->StatusUpdate(APClient::ClientStatus::GOAL); }
void Network::sync() { impl_->client->Sync(); }
std::string Network::player_name(int player) const { return impl_->client->get_player_alias(player); }
std::vector<std::pair<int,std::string>> Network::players() const {
    std::vector<std::pair<int,std::string>> out;
    for(const auto& p:impl_->client->get_players())
        if(p.team==impl_->client->get_team_number()) out.push_back({p.slot,p.alias});
    return out;
}
std::string Network::item_name(std::int64_t item, int player) const {
    return impl_->client->get_item_name(item,impl_->client->get_player_game(player));
}
std::string Network::location_name(std::int64_t location, int player) const {
    return impl_->client->get_location_name(location,impl_->client->get_player_game(player));
}
void Network::set_place(const std::string& place) {
    const auto& c=*impl_->client;
    const auto key="psmodern_place_"+std::to_string(c.get_team_number())+"_"+std::to_string(c.get_player_number());
    impl_->client->Set(key,"",false,{{"replace",place}});
}
void Network::create_hints(int player, const std::vector<std::int64_t>& locations) {
    impl_->client->CreateHints(std::list<std::int64_t>(locations.begin(),locations.end()),player);
}
}
