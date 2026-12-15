// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/core/state.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace psmodern::ap {
namespace {
constexpr const char* header="psmodern-ap-state 1";
// Names end their line; tabs and line breaks in them become spaces.
std::string clean(std::string s) {
    for(auto& c:s) if(c=='\t' || c=='\n' || c=='\r') c=' ';
    return s;
}
std::vector<std::string> fields(const std::string& line) {
    std::vector<std::string> out;
    std::string::size_type at=0;
    while(true) {
        const auto tab=line.find('\t',at);
        out.push_back(line.substr(at,tab==std::string::npos ? std::string::npos : tab-at));
        if(tab==std::string::npos) return out;
        at=tab+1;
    }
}
}

std::vector<std::uint16_t> SlotState::unsent() const {
    std::vector<std::uint16_t> out;
    for(const auto id:found) if(!confirmed.count(id)) out.push_back(id);
    return out;
}

std::string SlotState::player_name(int n) const {
    const auto it=players.find(n);
    if(it!=players.end() && !it->second.empty()) return it->second;
    return n==0 ? "Archipelago" : "player "+std::to_string(n);
}

std::string SlotState::text() const {
    std::ostringstream out;
    out<<header<<"\n";
    out<<"seed\t"<<clean(seed_name)<<"\n";
    out<<"player\t"<<player<<"\n";
    out<<"delivery\t"<<(delivery==Delivery::remote_items ? "remote" : "local")<<"\n";
    out<<"goal\t"<<int(goal)<<"\t"<<int(goal_sent)<<"\n";
    for(const auto& [n,name]:players) out<<"name\t"<<n<<"\t"<<clean(name)<<"\n";
    for(const auto id:found) out<<"found\t"<<id<<"\t"<<int(confirmed.count(id)!=0)<<"\n";
    for(const auto id:confirmed) if(!found.count(id)) out<<"found\t"<<id<<"\t2\n";   // confirmed, not seen here
    for(const auto& [id,p]:placed) out<<"placed\t"<<id<<"\t"<<p.id<<"\t"<<p.player<<"\t"<<clean(p.name)<<"\n";
    for(const auto& [id,item]:own) out<<"own\t"<<id<<"\t"<<item<<"\n";
    for(const auto& [id,f]:flags) out<<"flags\t"<<id<<"\t"<<f<<"\n";
    if(taken_listed) out<<"taken-listed\n";
    for(const auto id:taken) out<<"taken\t"<<id<<"\n";
    for(const auto& r:received) out<<"received\t"<<r.item<<"\t"<<r.player<<"\t"<<r.location<<"\t"<<(r.flags ? std::to_string(*r.flags) : std::string("-"))<<"\n";
    for(const auto& h:hints)
        out<<"hint\t"<<h.hint.person<<"\t"<<h.hint.player<<"\t"<<h.hint.location<<"\t"<<h.hint.item<<"\t"<<clean(h.location_name)<<"\n";
    for(const auto person:told) out<<"told\t"<<person<<"\n";
    return out.str();
}

std::optional<SlotState> SlotState::parse(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    if(!std::getline(in,line)) return std::nullopt;
    if(!line.empty() && line.back()=='\r') line.pop_back();
    if(line!=header) return std::nullopt;
    SlotState s;
    try {
        while(std::getline(in,line)) {
            if(!line.empty() && line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            const auto f=fields(line);
            const auto& key=f[0];
            const auto need=[&](std::size_t n) { if(f.size()<n) throw std::invalid_argument("short line"); };
            if(key=="seed") { need(2); s.seed_name=f[1]; }
            else if(key=="player") { need(2); s.player=std::stoi(f[1]); }
            else if(key=="delivery") { need(2); s.delivery=f[1]=="remote" ? Delivery::remote_items : Delivery::local_items; }
            else if(key=="goal") { need(3); s.goal=f[1]=="1"; s.goal_sent=f[2]=="1"; }
            else if(key=="name") { need(3); s.players[std::stoi(f[1])]=f[2]; }
            else if(key=="found") {
                need(3);
                const auto id=static_cast<std::uint16_t>(std::stoul(f[1]));
                if(f[2]!="2") s.found.insert(id);
                if(f[2]!="0") s.confirmed.insert(id);
            } else if(key=="placed") { need(5); s.placed[static_cast<std::uint16_t>(std::stoul(f[1]))]={std::stoll(f[2]),std::stoi(f[3]),f[4]}; }
            else if(key=="received") {
                need(4);
                s.received.push_back({std::stoll(f[1]),std::stoi(f[2]),std::stoll(f[3]),f.size()>4 && f[4]!="-" ? std::optional<unsigned>(static_cast<unsigned>(std::stoul(f[4]))) : std::nullopt});
            }
            else if(key=="taken-listed") s.taken_listed=true;
            else if(key=="taken") { need(2); s.taken.push_back(static_cast<std::uint16_t>(std::stoul(f[1]))); }
            else if(key=="flags") { need(3); s.flags[static_cast<std::uint16_t>(std::stoul(f[1]))]=static_cast<unsigned>(std::stoul(f[2])); }
            else if(key=="hint") {
                need(6);
                s.hints.push_back({{static_cast<std::uint16_t>(std::stoul(f[1])),std::stoi(f[2]),std::stoll(f[3]),std::stoll(f[4])},f[5]});
            }
            else if(key=="own") { need(3); s.own[static_cast<std::uint16_t>(std::stoul(f[1]))]=std::stoll(f[2]); }
            else if(key=="told") { need(2); s.told.insert(static_cast<std::uint16_t>(std::stoul(f[1]))); }
            // Unknown keys are left for a later version.
        }
    } catch(const std::exception&) {
        return std::nullopt;
    }
    return s;
}

std::optional<SlotState> SlotState::load(const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in) return SlotState{};
    std::ostringstream text;
    text<<in.rdbuf();
    return parse(text.str());
}

void SlotState::save(const std::filesystem::path& path) const {
    auto temporary=path;
    temporary+=".new";
    {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        out<<text();
        out.flush();
        if(!out) throw std::runtime_error("Cannot write "+temporary.string());
    }
    std::filesystem::rename(temporary,path);
}
}
