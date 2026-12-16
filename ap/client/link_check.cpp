// SPDX-License-Identifier: GPL-3.0-or-later
// The in-game link against a real server, without the game (driven by
// ap/tools/link_check.py, which hosts the room and stops and restarts the
// server when told):
//
//   psmodern_ap_link_check <cartridge.sms> <server> <slot A> <slot B> <folder>
//
// 1. Both slots connect as the start screen does, then play through links.
// 2. B finds a location holding one of A's items: the server confirms it
//    and A receives the item.
// 3. The server stops (the tool prints "STOP SERVER" and waits for a line on
//    stdin): A notes the loss, finds a location offline, keeps retrying and
//    after three failures says it retries every 30 seconds.
// 2b. B (with NPC checks) has its people's hints from the slot data, those
//    in A's world named; B's people tell them, and the server creates them
//    ("CHECK HINTS n": the tool answers whether its log shows them).
// 2c. A says where it is: the server's data storage holds it ("CHECK PLACE
//    <team> <slot> <place>": the tool reads the key back and answers).
// 4. A is closed and opened again from its folder (a restart) while the
//    server is down, then the server comes back ("START SERVER"): A
//    reconnects, sends the location found offline, and the server confirms it.
//
// Prints each step and every note; exits 0 when all hold.
#include "ap/client/connection.h"
#include "ap/client/link.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

using namespace psmodern;
namespace {
using Clock=std::chrono::steady_clock;
struct Player {
    ap::SlotStart start;
    ap::SlotState state;
    std::unique_ptr<ap::Link> link;
    std::vector<std::string> notes;
    void open() {
        state=*ap::SlotState::load(start.folder/"state.txt");
        if(state.seed_name.empty()) state.seed_name=start.seed_name;
        if(!state.player) state.player=start.player;
        link=std::make_unique<ap::Link>(start,state,[this] { state.save(start.folder/"state.txt"); });
    }
    void poll() {
        std::vector<std::string> fresh;
        link->poll(false,fresh);
        for(auto& n:fresh) { std::cout<<"  ["<<start.slot<<"] "<<n<<std::endl; notes.push_back(std::move(n)); }
    }
    bool noted(const std::string& start_of) const {
        for(const auto& n:notes) if(n.rfind(start_of,0)==0) return true;
        return false;
    }
};
template<class F> bool wait(std::vector<Player*> players, F done, int seconds) {
    const auto until=Clock::now()+std::chrono::seconds(seconds);
    while(Clock::now()<until) {
        for(auto* p:players) p->poll();
        if(done()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return false;
}
void step(bool ok, const char* what) {
    std::cout<<(ok ? "ok: " : "FAILED: ")<<what<<std::endl;
    if(!ok) std::exit(1);
}
ap::SlotStart connect(const rando::Catalog& catalog, const std::string& server, const std::string& slot,
                      const std::filesystem::path& root) {
    ap::ConnectionOptions o;
    o.server=server; o.slot=slot; o.root=root; o.uuid_file=root/"uuid";
    ap::Connection c(o,catalog);
    while(c.phase()==ap::Connection::Phase::connecting || c.phase()==ap::Connection::Phase::scouting) {
        c.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    if(c.phase()!=ap::Connection::Phase::ready) { std::cout<<"FAILED: "<<slot<<" cannot connect: "<<c.error()<<std::endl; std::exit(1); }
    return c.start();
}
}

int main(int argc, char** argv) {
    if(argc<6) { std::cerr<<"usage: psmodern_ap_link_check <cartridge.sms> <server> <slot A> <slot B> <folder>\n"; return 2; }
    std::ifstream in(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(in)),{});
    const rando::Catalog catalog(image);
    const std::filesystem::path root=argv[5];
    Player a, b;
    a.start=connect(catalog,argv[2],argv[3],root);
    b.start=connect(catalog,argv[2],argv[4],root);
    a.open(); b.open();
    step(wait({&a,&b},[&] { return a.link->online() && b.link->online(); },20),"both slots connect and play");
    step(wait({&a,&b},[&] {
        for(const auto& [id,p]:b.state.placed) if(p.player==a.state.player) return true;
        return false;
    },10),"B's locations are scouted, one holds an item of A's");
    std::uint16_t for_a=0;
    std::int64_t item=0;
    for(const auto& [id,p]:b.state.placed) if(p.player==a.state.player) { for_a=id; item=p.id; break; }
    std::cout<<"  B finds location "<<std::hex<<for_a<<std::dec<<" (item "<<item<<" for A)"<<std::endl;
    b.state.found.insert(for_a);
    b.link->send();
    step(wait({&a,&b},[&] { return b.state.confirmed.count(for_a)!=0; },10),"the server confirms B's location");
    step(wait({&a,&b},[&] {
        for(const auto& r:a.state.received) if(r.item==item && r.player==b.state.player) return true;
        return false;
    },10),"A receives the item from B");

    step(!b.state.hints.empty() && b.state.hints.size()<=4,"B has its people's hints");
    step(wait({&a,&b},[&] {
        for(const auto& h:b.state.hints) if(h.hint.player!=b.state.player && h.location_name.empty()) return false;
        return true;
    },10),"B's hints in other worlds are named");
    for(const auto& h:b.state.hints) b.link->told(h.hint.person);
    wait({&a,&b},[] { return false; },1);
    std::cout<<"CHECK HINTS "<<b.state.hints.size()<<std::endl;
    std::string answer;
    std::getline(std::cin,answer);
    step(answer=="hints ok","the server creates the hints B's people tell");

    a.link->place("dungeon:16:101");
    a.link->place("dungeon:16:102");   // a step on the same floor: still the arrival
    wait({&a,&b},[] { return false; },1);
    std::cout<<"CHECK PLACE 0 "<<a.state.player<<" dungeon:16:101"<<std::endl;
    std::getline(std::cin,answer);
    step(answer=="place ok","the server's data storage holds where A is");

    std::cout<<"STOP SERVER"<<std::endl;
    std::string line;
    std::getline(std::cin,line);
    step(wait({&a,&b},[&] { return a.noted("Connection lost"); },15),"A notes the lost connection");
    std::uint16_t offline=0;
    for(const auto& l:catalog.locations())
        if(a.state.placed.count(l.id) && !a.state.confirmed.count(l.id)) { offline=l.id; break; }
    if(!offline)
        for(const auto& l:catalog.locations()) if(!a.state.confirmed.count(l.id) && !a.state.found.count(l.id)) { offline=l.id; break; }
    a.state.found.insert(offline);
    a.state.save(a.start.folder/"state.txt");
    a.link->send();
    step(a.state.unsent()==std::vector<std::uint16_t>{offline},"A keeps the location found offline");
    step(wait({&a,&b},[&] { return a.noted("Server unreachable: retrying every 30"); },40),
         "after three failed attempts, five seconds apart, A retries every 30 seconds");

    // A restart while the server is down: the queue comes back from disk.
    a.link.reset();
    a.notes.clear();
    a.open();
    step(a.state.unsent()==std::vector<std::uint16_t>{offline},"after a restart A still holds the unsent location");
    step(wait({&a},[&] { return a.noted("Archipelago offline"); },15),"the restarted A starts offline and retries");
    std::cout<<"START SERVER"<<std::endl;
    std::getline(std::cin,line);
    step(wait({&a,&b},[&] { return a.link->online(); },20),"A reconnects within the 5-second retries");
    step(a.noted("1 location found offline sent"),"A says it sent the location found offline");
    step(wait({&a,&b},[&] { return a.state.confirmed.count(offline)!=0; },10),"the server confirms A's offline location");
    a.state.goal=true;
    a.link->send();
    step(wait({&a,&b},[&] { return a.state.goal_sent; },5),"A sends its goal");
    std::cout<<"link check passed"<<std::endl;
    return 0;
}
