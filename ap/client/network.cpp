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
    if(h.socket_error) c->set_socket_error_handler(h.socket_error);
    if(h.room_info) c->set_room_info_handler(h.room_info);
    if(h.refused) c->set_slot_refused_handler(h.refused);
    if(h.connected) c->set_slot_connected_handler([f=h.connected](const nlohmann::json& data) { f(data.dump()); });
    if(h.located) c->set_location_info_handler([f=h.located](const std::list<APClient::NetworkItem>& items) {
        std::vector<Item> out;
        for(const auto& i:items) out.push_back({i.item,i.location,i.player,i.flags});
        f(out);
    });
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
}
