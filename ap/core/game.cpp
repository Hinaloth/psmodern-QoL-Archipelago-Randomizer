// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/core/game.h"
#include <algorithm>
#include <utility>

namespace psmodern::ap {
using namespace rando;

namespace {
constexpr std::uint16_t chest_return=0x2948, buried_return=0x28c2, shop_return=0x2c22;
// The done flag of the object being opened or fought (01:6997 stores it, 00:28F3 sets it).
constexpr std::uint16_t pending_object_flag=0xC2E1;
// The town scene byte: its low five bits pick the shop list (00:38F9).
constexpr std::uint16_t scene_byte=0xC2DB;
std::uint16_t word(const Ram& ram, std::uint16_t at) {
    return static_cast<std::uint16_t>(ram.peek(at)|(ram.peek(static_cast<std::uint16_t>(at+1))<<8));
}
void put(Ram& ram, std::uint16_t at, unsigned v) {
    ram.poke(at,static_cast<std::uint8_t>(v));
    ram.poke(static_cast<std::uint16_t>(at+1),static_cast<std::uint8_t>(v>>8));
}
}

Game::Game(Catalog catalog, Placement placement, Delivery delivery, int player,
           std::span<const std::uint8_t> image, const std::array<std::string,65>* names_pt)
    : catalog_(std::move(catalog)), placement_(std::move(placement)), delivery_(delivery), player_(player) {
    if(names_pt) names_pt_=*names_pt;
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size() && i<placement_.shuffled.size();++i) {
        if(!placement_.shuffled[i]) continue;
        const auto& l=locations[i];
        switch(l.kind) {
        case LocationKind::item_chest: case LocationKind::money_chest: case LocationKind::fight_reward:
            if(l.record && l.record+3<image.size())
                flagged_.push_back({l.id,static_cast<std::uint16_t>(image[l.record+2]|(image[l.record+3]<<8)),false,true});
            break;
        case LocationKind::npc: case LocationKind::join:
            if(l.flag) flagged_.push_back({l.id,l.flag,l.flag_when_zero,false});
            break;
        case LocationKind::gift: {
            // A gift whose code calls 00:279F right after its item (Torch trade,
            // 01:5421) is known by that call's return address: a stand-in, the
            // same item for many gifts, cannot tell them apart. Gifts that jump
            // there instead are told apart by their carry check (asked_).
            for(const auto op:l.item_operands)
                for(std::size_t p=op;p<op+24u && p+2<image.size() && p<0x8000;++p)
                    if((image[p]==0xCD || image[p]==0xC3) && image[p+1]==0x9F && image[p+2]==0x27) {
                        if(image[p]==0xCD) {
                            const auto back=static_cast<std::uint16_t>(p+3);
                            if(gives_.count(back)) gives_[back]=0xFFFF;      // shared: no use
                            else gives_[back]=l.id;
                        }
                        p=op+24u;
                    }
            // A gift handed over as a fight's reward (Dr. Mad's, 01:4A30: the
            // reward's done flag into $C2E1, its item into $C2DF, then the
            // fight) is added through the chests' path: found by that flag.
            if(l.item_operands.empty()) break;
            const auto [low,high]=std::minmax_element(l.item_operands.begin(),l.item_operands.end());
            for(std::size_t at=*low;at+5<image.size() && at<=*high+8u;++at)
                if(image[at]==0x21 && image[at+3]==0x22 && image[at+4]==0xE1 && image[at+5]==0xC2) {
                    flagged_.push_back({l.id,static_cast<std::uint16_t>(image[at+1]|(image[at+2]<<8)),false,true});
                    break;
                }
            break;
        }
        default: break;
        }
    }
    // 00:0603 starts a new game with two object flags already done (`ld hl,nn;
    // ld (hl),FFh` twice): the Compass chest until Odin joins and the Dungeon Key
    // chest until Eppi's elder tells of it. Those clear the flag; opening the
    // chest sets it again.
    for(const std::size_t at:{std::size_t{0x0603},std::size_t{0x0608}}) {
        if(at+4>=image.size() || image[at]!=0x21 || image[at+3]!=0x36 || image[at+4]!=0xFF) continue;
        const auto flag=static_cast<std::uint16_t>(image[at+1]|(image[at+2]<<8));
        for(auto& f:flagged_) if(f.chest && f.flag==flag) f.locked=true;
    }
    if(0x38FA<image.size()) shop_tables_=image[0x38F9]|(image[0x38FA]<<8);
    // Each record's level table in bank 3 (00:17BF holds four
    // `ld iy,record; ld de,table` pairs, ten bytes apart), as the session reads it.
    for(unsigned k=0;k<4;++k) {
        const std::size_t at=0x17BF+10u*k;
        if(at+6<image.size() && image[at]==0xFD && image[at+1]==0x21 && image[at+4]==0x11 &&
           (image[at+2]|(image[at+3]<<8))==party::leader+16u*k) {
            const unsigned table=image[at+5]|(image[at+6]<<8);
            for(unsigned level=1;level<=30;++level) {
                const std::size_t row=3*0x4000u+((table+level*8u+4u)&0x3FFFu);
                if(row+1<image.size()) thresholds_[k][level]=static_cast<std::uint16_t>(image[row]|(image[row+1]<<8));
            }
        }
    }
}

std::optional<std::size_t> Game::index_of(std::uint16_t id) const {
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size();++i) if(locations[i].id==id) return i;
    return std::nullopt;
}

bool Game::in_slot(std::uint16_t location) const {
    const auto i=index_of(location);
    return i && *i<placement_.shuffled.size() && placement_.shuffled[*i];
}

bool Game::given_in_place(const ReceivedItem& r) const {
    if(r.player!=player_) return false;
    const auto id=r.location-base_id;
    if(id<0 || id>0xFFFF) return false;
    const auto i=index_of(static_cast<std::uint16_t>(id));
    if(!i || !placement_.shuffled[*i]) return false;
    const auto c=content_of(r.item);
    return c && !(*c==Content{}) && placement_.contents[*i]==*c;
}

void Game::shop_choice(std::optional<std::uint32_t> row, std::uint8_t item) {
    shop_row_.reset();
    const auto& locations=catalog_.locations();
    if(row)
        for(std::size_t i=0;i<locations.size();++i) {
            const auto& l=locations[i];
            if(l.kind!=LocationKind::shop_slot || !placement_.shuffled[i]) continue;
            if(std::find(l.item_operands.begin(),l.item_operands.end(),*row)!=l.item_operands.end()) { shop_row_=l.id; return; }
        }
    // A row outside the cartridge: the slot's shop slot holding that item.
    for(std::size_t i=0;i<locations.size();++i)
        if(locations[i].kind==LocationKind::shop_slot && placement_.shuffled[i] && placement_.contents[i].item==item) {
            shop_row_=locations[i].id;
            return;
        }
}

Game::Add Game::adding(std::uint16_t back, std::uint8_t item, const SlotState& state, const Ram& ram) {
    Add add;
    add.skip=item==0;
    // A carry check speaks only for the add right after it.
    const auto asked=std::exchange(asked_,std::nullopt);
    // The slot's own content behind a stand-in, given by the client (Local Items).
    const auto take_up=[&](std::uint16_t location) {
        add.skip=true;
        if(delivery_!=Delivery::local_items) return;
        if(state.own.count(location) && std::find(state.taken.begin(),state.taken.end(),location)==state.taken.end()) add.taken=location;
    };
    if(back==chest_return) {                               // chests and fights are found by their flags
        if(item==stand_in_item)
            if(const auto at=pending_object(ram);at && stand_in_at(*at)) take_up(*at);
        return add;
    }
    const auto unfound=[&](std::uint16_t id) { return this->unfound(id,state); };
    if(back==shop_return) {
        if(shop_row_ && unfound(*shop_row_)) { add.location=*shop_row_; events_.push_back(*shop_row_); }
        if(shop_row_ && item==stand_in_item && stand_in_at(*shop_row_)) take_up(*shop_row_);
        shop_row_.reset();
        return add;
    }
    const auto kind=back==buried_return ? LocationKind::search : LocationKind::gift;
    const auto& locations=catalog_.locations();
    if(const auto give=gives_.find(back);give!=gives_.end() && give->second!=0xFFFF) {
        if(unfound(give->second)) { add.location=give->second; events_.push_back(give->second); }
        return add;
    }
    if(asked)
        if(const auto i=index_of(*asked);i && locations[*i].kind==kind && placement_.contents[*i].item==item && unfound(*asked)) {
            add.location=*asked;
            events_.push_back(*asked);
            return add;
        }
    for(std::size_t i=0;i<locations.size();++i) {
        const auto& l=locations[i];
        if(l.kind!=kind || !placement_.shuffled[i] || placement_.contents[i].item!=item || !unfound(l.id)) continue;
        add.location=l.id;
        events_.push_back(l.id);
        break;
    }
    return add;
}

std::string Game::place_of(const Ram& ram) {
    const auto mode=ram.peek(0xC202);
    if(mode==0x0A || mode==0x0B)
        return "dungeon:"+std::to_string(ram.peek(0xC30D))+":"+std::to_string(ram.peek(0xC30C));
    if(mode==0x08 || mode==0x09 || mode==0x0E || mode==0x0F)
        return "map:"+std::to_string(ram.peek(0xC308))+":"+std::to_string(ram.peek(0xC309));
    return {};
}

void Game::list_taken(SlotState& state) const {
    if(state.taken_listed) return;
    state.taken_listed=true;
    if(delivery_!=Delivery::local_items) return;
    for(const auto location:state.found)
        if(stand_in_at(location) && state.own.count(location) &&
           std::find(state.taken.begin(),state.taken.end(),location)==state.taken.end()) state.taken.push_back(location);
}

Tone Game::location_tone(std::uint16_t location, const SlotState& state) const {
    const auto f=state.flags.find(location);
    return f==state.flags.end() ? Tone::none : tone_of(f->second);
}

Tone Game::item_tone(std::int64_t item, const SlotState& state) const {
    std::optional<unsigned> flags;
    const auto add=[&](unsigned f) { flags=flags.value_or(0)|f; };
    for(const auto& r:state.received) if(r.item==item && r.flags) add(*r.flags);
    for(const auto& [location,own]:state.own)
        if(own==item) if(const auto f=state.flags.find(location);f!=state.flags.end()) add(f->second);
    return flags ? tone_of(*flags) : Tone::none;
}

bool Game::unfound(std::uint16_t location, const SlotState& state) const {
    return !state.found.count(location) && std::find(events_.begin(),events_.end(),location)==events_.end();
}

bool Game::carry_check(std::uint16_t back, std::uint8_t item, const SlotState& state, const Ram& ram) {
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size();++i) {
        const auto& l=locations[i];
        if(!placement_.shuffled[i] || placement_.contents[i].item!=item) continue;
        if(std::find(l.carry_checks.begin(),l.carry_checks.end(),back)==l.carry_checks.end()) continue;
        if(l.kind==LocationKind::search && ram.peek(rando::party::area)!=l.area) continue;
        asked_=l.id;
        return unfound(l.id,state) && rando::party::carries(ram,item);
    }
    return false;
}

bool Game::worn_check(std::uint8_t item, const SlotState& state, const Ram& ram) {
    constexpr std::uint16_t noah_armour=0xC43B, tajim_asked=0x5444;   // 01:5438; 00:282E returns to 01:5444
    if(ram.peek(noah_armour)!=item) return false;
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size();++i) {
        const auto& l=locations[i];
        if(!placement_.shuffled[i] || placement_.contents[i].item!=item) continue;
        if(std::find(l.carry_checks.begin(),l.carry_checks.end(),tajim_asked)==l.carry_checks.end()) continue;
        asked_=l.id;
        return unfound(l.id,state);
    }
    return false;
}

std::vector<std::uint16_t> Game::found(const Ram& ram, const SlotState& state) {
    std::vector<std::uint16_t> out;
    for(const auto& f:flagged_) {
        if(state.found.count(f.location)) continue;
        const auto value=ram.peek(f.flag);
        // A chest that starts done counts only once the object check has taken
        // its flag as the pending one (01:6997 keeps it in C2E1 for 00:28F3 to
        // set), which it does only while the flag is clear.
        const bool done=f.chest ? value==0xFF && (!f.locked || word(ram,pending_object_flag)==f.flag)
                                : (f.when_zero ? value==0 : value!=0);
        if(done) out.push_back(f.location);
    }
    for(const auto id:events_)
        if(!state.found.count(id) && std::find(out.begin(),out.end(),id)==out.end()) out.push_back(id);
    events_.clear();
    return out;
}

unsigned Game::given(const Ram& ram) { return word(ram,save_tail::received); }

std::string Game::name(ItemId id, bool portuguese) const {
    if(portuguese && ItemSet::valid(id) && !names_pt_[id].empty()) return names_pt_[id];
    return catalog_.item_name(id);
}

std::string Game::item_name(std::int64_t item, bool portuguese) const {
    const auto c=content_of(item);
    if(!c) return portuguese ? "item desconhecido" : "unknown item";
    if(c->companion) return portuguese ? "Companheiro" : "Progressive Companion";
    if(c->item) return name(c->item,portuguese);
    if(c->money) return std::to_string(c->money)+(portuguese ? " mesetas" : " meseta");
    if(c->xp) return std::to_string(c->xp)+" XP";
    return portuguese ? "Nada" : "Nothing";
}

std::optional<std::string> Game::refused_sale(const SlotState& state, bool portuguese) const {
    if(!shop_row_ || !stand_in_at(*shop_row_)) return std::nullopt;
    if(!state.found.count(*shop_row_) && std::find(events_.begin(),events_.end(),*shop_row_)==events_.end()) return std::nullopt;
    return portuguese ? std::string("Este item já foi comprado") : std::string("This item was already bought");
}

bool Game::stand_in_at(std::uint16_t location) const {
    const auto i=index_of(location);
    return i && placement_.shuffled[*i] && is_stand_in(placement_.contents[*i]);
}

std::string Game::stand_in_label(std::uint16_t location, const SlotState& state, bool portuguese) const {
    if(const auto p=state.placed.find(location);p!=state.placed.end() && !p->second.name.empty()) return p->second.name;
    if(const auto o=state.own.find(location);o!=state.own.end()) return item_name(o->second,portuguese);
    return stand_in_name;
}

std::optional<std::uint16_t> Game::pending_object(const Ram& ram) const {
    const auto flag=word(ram,pending_object_flag);
    for(const auto& f:flagged_) if(f.chest && f.flag==flag) return f.location;
    return std::nullopt;
}

std::vector<std::pair<std::uint32_t,std::uint16_t>> Game::shop_rows(const Ram& ram) const {
    std::vector<std::pair<std::uint32_t,std::uint16_t>> out;
    if(!shop_tables_) return out;
    const unsigned table=shop_tables_+10u*(ram.peek(scene_byte)&31u);
    for(unsigned row=0;row<3;++row) {
        const std::uint32_t at=3*0x4000u+((table+1u+3u*row)&0x3FFFu);
        for(const auto& [offset,location]:stand_in_rows()) if(offset==at) out.push_back({offset,location});
    }
    return out;
}

std::vector<std::pair<std::uint32_t,std::uint16_t>> Game::stand_in_rows() const {
    std::vector<std::pair<std::uint32_t,std::uint16_t>> out;
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size() && i<placement_.shuffled.size();++i) {
        const auto& l=locations[i];
        if(l.kind==LocationKind::shop_slot && placement_.shuffled[i] && is_stand_in(placement_.contents[i]) && !l.item_operands.empty())
            out.push_back({static_cast<std::uint32_t>(l.item_operands.front()),l.id});
    }
    return out;
}

std::vector<std::pair<std::uint32_t,std::uint16_t>> Game::shop_slots() const {
    std::vector<std::pair<std::uint32_t,std::uint16_t>> out;
    const auto& locations=catalog_.locations();
    for(std::size_t i=0;i<locations.size() && i<placement_.shuffled.size();++i) {
        const auto& l=locations[i];
        if(l.kind==LocationKind::shop_slot && placement_.shuffled[i] && !l.item_operands.empty())
            out.push_back({static_cast<std::uint32_t>(l.item_operands.front()),l.id});
    }
    return out;
}

unsigned Game::shown_item(std::uint16_t location) const {
    const auto i=index_of(location);
    if(!i || !placement_.shuffled[*i]) return 0;
    const auto& c=placement_.contents[*i];
    if(c.xp) return item::xp_token;
    if(c.companion) return item::companion_token;
    return c.money ? 0u : c.item;
}

void Game::heard(std::uint16_t message) {
    if(!placement_.settings.npc_checks) return;
    for(const auto& l:catalog_.locations())
        if(l.kind==LocationKind::npc && l.hint && l.hint_message==message &&
           std::find(told_.begin(),told_.end(),l.id)==told_.end()) told_.push_back(l.id);
}

std::vector<std::uint16_t> Game::take_told() { return std::exchange(told_,{}); }

std::string Game::hint_text(const SlotState::Hint& h, const SlotState& state, bool portuguese) const {
    const auto what=toned(item_name(h.hint.item,portuguese),item_tone(h.hint.item,state));
    std::string where;
    if(h.hint.player==player_) {
        const auto id=h.hint.location-base_id;
        for(const auto& l:catalog_.locations())
            if(l.id==id) where=portuguese ? l.region_pt : l.region_en;
        if(where.empty()) where=portuguese ? "algum lugar" : "somewhere";
        return (portuguese ? "Dica: " : "Hint: ")+what+(portuguese ? " está em " : " is in ")+where+".";
    }
    const auto who=state.player_name(h.hint.player);
    if(h.location_name.empty())
        return portuguese ? "Dica: "+what+" está no mundo de "+who+"." : "Hint: "+what+" is in "+who+"'s world.";
    return portuguese ? "Dica: "+what+" está no mundo de "+who+": "+h.location_name+"."
                      : "Hint: "+what+" is in "+who+"'s world: "+h.location_name+".";
}

std::optional<std::uint8_t> Game::found_sound(const Ram& ram) const {
    const auto at=[&](unsigned offset) { return ram.peek(static_cast<std::uint16_t>(party::chest_found+offset)); };
    const std::uint8_t expected[][2]{{0,0x21},{3,0xCD},{4,0xCF},{5,0x31},{6,0xCD},{7,0x9F},{8,0x27},{9,0x3E},{11,0x32},{12,0x00},{13,0xC9}};
    for(const auto& [offset,value]:expected) if(at(offset)!=value) return std::nullopt;
    return at(10);
}

// As the randomizer's XP chests: to every member in the party and alive, and
// banked in the record of each companion still to come; levels at once for
// the active members (the cartridge's thresholds), then the game's refresh.
bool Game::give_experience(Ram& ram, unsigned xp, Session::Result& result, bool portuguese) const {
    const auto record=[](unsigned k) { return static_cast<std::uint16_t>(party::leader+16u*k); };
    for(unsigned k=0;k<4;++k) {
        const auto r=record(k);
        const bool joined=ram.peek(static_cast<std::uint16_t>(r+party::level))!=0;
        const bool active=(ram.peek(r)&1)!=0;
        if(joined ? !active : k==0) continue;
        const auto at=static_cast<std::uint16_t>(r+party::experience);
        put(ram,at,std::min(0xFFFFu,unsigned(word(ram,at))+xp));
    }
    static constexpr const char* names[4]{"Alis","Myau","Odin","Noah"};
    bool raised=false;
    for(unsigned k=0;k<4;++k) {
        if(!thresholds_[k][30]) continue;
        const auto r=record(k);
        const auto level_at=static_cast<std::uint16_t>(r+party::level);
        unsigned level=ram.peek(level_at);
        if(!(ram.peek(r)&1) || level==0 || level>=30) continue;
        const unsigned have=word(ram,static_cast<std::uint16_t>(r+party::experience));
        const unsigned before=level;
        while(level<30 && have>=thresholds_[k][level+1]) ++level;
        if(level==before) continue;
        ram.poke(level_at,static_cast<std::uint8_t>(level));
        result.notices.push_back(std::string(names[k])+(portuguese ? " chegou ao nível " : " reached level ")+std::to_string(level));
        raised=true;
    }
    if(raised) result.calls.push_back({party::refresh,0,0,{}});
    return raised;
}

Session::Result Game::deliver(Ram& ram, const SlotState& state, bool portuguese, std::uint64_t frame) {
    Session::Result result;
    // First the slot's own contents taken up behind stand-ins (Local Items),
    // counted by the save as the received items are.
    if(const unsigned taken=word(ram,save_tail::own_given);taken<state.taken.size()) {
        const auto own=state.own.find(state.taken[taken]);
        const auto item=own!=state.own.end() ? own->second : 0;
        const auto c=content_of(item);
        const auto named=toned(item_name(item,portuguese),item_tone(item,state));
        const auto received=[&] { result.notices.push_back((portuguese ? "Recebeu " : "Received ")+named); };
        if(c && (c->item || c->companion)) {
            const auto count=ram.peek(party::inventory_count);
            if(count>=party::inventory_slots) {
                if(!full_notice_shown_ || frame>=full_notice_frame_+60*30) {
                    full_notice_shown_=true; full_notice_frame_=frame;
                    result.notices.push_back((portuguese ? "Bolsa cheia: libere espaço para " : "Bag full: make room for ")+named);
                }
                return result;
            }
            ram.poke(static_cast<std::uint16_t>(party::inventory+count),c->companion ? item::companion_token : c->item);
            ram.poke(party::inventory_count,static_cast<std::uint8_t>(count+1));
            received();
        } else if(c && c->money) {
            put(ram,party::money,std::min(0xFFFFu,unsigned(word(ram,party::money))+c->money));
            received();
        } else if(c && c->xp) {
            received();
            give_experience(ram,c->xp,result,portuguese);
        }
        put(ram,save_tail::own_given,taken+1);
        return result;
    }
    const unsigned n=given(ram);
    if(n>=state.received.size()) return result;
    const auto& r=state.received[n];
    const auto advance=[&] { put(ram,save_tail::received,n+1); };
    const auto c=content_of(r.item);
    if(given_in_place(r) || !c) { advance(); return result; }
    const std::string from=r.player!=0 && r.player!=player_ ? (portuguese ? " de " : " from ")+state.player_name(r.player) : "";
    const auto named=toned(item_name(r.item,portuguese),r.flags ? tone_of(*r.flags) : item_tone(r.item,state));
    const auto received=[&](const std::string& what) {
        result.notices.push_back((portuguese ? "Recebeu " : "Received ")+what+from);
    };
    if(c->item || c->companion) {
        const auto count=ram.peek(party::inventory_count);
        const auto what=c->companion ? item::companion_token : c->item;
        if(count>=party::inventory_slots) {
            if(!full_notice_shown_ || frame>=full_notice_frame_+60*30) {
                full_notice_shown_=true; full_notice_frame_=frame;
                result.notices.push_back((portuguese ? "Bolsa cheia: libere espaço para " : "Bag full: make room for ")+named);
            }
            return result;                                   // it waits, in order
        }
        ram.poke(static_cast<std::uint16_t>(party::inventory+count),what);
        ram.poke(party::inventory_count,static_cast<std::uint8_t>(count+1));
        if(const auto sound=found_sound(ram)) ram.poke(party::sound_request,*sound);
        received(named);
    } else if(c->money) {
        const unsigned now=std::min(0xFFFFu,unsigned(word(ram,party::money))+c->money);
        put(ram,party::money,now);
        received(named);
    } else if(c->xp) {
        received(named);
        give_experience(ram,c->xp,result,portuguese);
    }
    advance();
    return result;
}
}
