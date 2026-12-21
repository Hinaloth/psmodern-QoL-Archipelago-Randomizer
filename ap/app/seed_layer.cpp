// SPDX-License-Identifier: GPL-3.0-or-later
#include "ap/app/seed_layer.h"
#include "app/retro_font.h"
#include "rando/patch.h"
#include <map>
#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>

namespace psmodern::ap {
std::string font_name(const std::string& name) {
    static const std::map<char32_t,const char*> plain{
        {U'Ä',"A"},{U'Å',"A"},{U'Ā',"A"},{U'Ą',"A"},{U'å',"a"},{U'ā',"a"},{U'ą',"a"},{U'Æ',"AE"},{U'æ',"ae"},
        {U'Ć',"C"},{U'Č',"C"},{U'ć',"c"},{U'č',"c"},{U'Ď',"D"},{U'Ð',"D"},{U'ď',"d"},{U'ð',"d"},
        {U'Ë',"E"},{U'Ē',"E"},{U'Ę',"E"},{U'Ě',"E"},{U'ë',"e"},{U'ē',"e"},{U'ę',"e"},{U'ě',"e"},
        {U'Ğ',"G"},{U'ğ',"g"},{U'Ì',"I"},{U'Î',"I"},{U'Ï',"I"},{U'İ',"I"},{U'ì',"i"},{U'ı',"i"},
        {U'Ł',"L"},{U'ł',"l"},{U'Ñ',"N"},{U'Ń',"N"},{U'Ň',"N"},{U'ń',"n"},{U'ň',"n"},
        {U'Ö',"O"},{U'Ø',"O"},{U'Ő',"O"},{U'ø',"o"},{U'ő',"o"},{U'Ř',"R"},{U'ř',"r"},
        {U'Ś',"S"},{U'Š',"S"},{U'Ş',"S"},{U'ś',"s"},{U'š',"s"},{U'ş',"s"},{U'Ť',"T"},{U'ť',"t"},
        {U'Ù',"U"},{U'Û',"U"},{U'Ů',"U"},{U'Ű',"U"},{U'ů',"u"},{U'ű',"u"},{U'Ý',"Y"},{U'Ÿ',"Y"},{U'ý',"y"},{U'ÿ',"y"},
        {U'Ź',"Z"},{U'Ż',"Z"},{U'Ž',"Z"},{U'ź',"z"},{U'ż',"z"},{U'ž',"z"},{U'Þ',"Th"},{U'þ',"th"},
        {U'\u2013',"-"},{U'\u2122',"TM"},{U'\u00ae',"(R)"},{U'\u00a9',"(C)"}};
    std::string out;
    for(std::size_t at=0;at<name.size();) {
        const auto lead=static_cast<unsigned char>(name[at]);
        const std::size_t bytes=lead<0x80 ? 1 : lead>=0xF0 ? 4 : lead>=0xE0 ? 3 : lead>=0xC0 ? 2 : 1;
        char32_t code=bytes==1 ? lead : lead&(0x3F>>(bytes-1));
        for(std::size_t k=1;k<bytes && at+k<name.size();++k) code=(code<<6)|(static_cast<unsigned char>(name[at+k])&0x3F);
        const auto letter=name.substr(at,bytes);
        at+=bytes;
        if(app::retro::has_glyph(code)) { out+=letter; continue; }
        const auto p=plain.find(code);
        out+=p!=plain.end() ? std::string(p->second) : letter;
    }
    return out;
}

namespace {
std::string fold(const std::string& name) { return font_name(name); }
// The Enhanced dialogue's width (battle 224, field 230) less "Alis found "
// and the period: the name keeps "Alis found <name>." on one line.
constexpr int message_name_width=168;
}

ArchipelagoLayer::ArchipelagoLayer(SlotStart start, Game game, SlotState state, std::vector<Image> images)
    : file_(start.folder/"state.txt"), state_(std::move(state)), game_(std::move(game)),
      link_(std::move(start),state_,[this] { save(); }) {
    names_.item=stand_in_item;
    for(const auto& image:images) {
        if(!image.patched || !image.original || !rando::is_patched(*image.patched)) continue;
        // The session's own copy (patched_session_image): never the player's file.
        auto& bytes=const_cast<Memory::Rom&>(*image.patched);
        const rando::Catalog catalog(*image.original);
        Entry e{image.patched,catalog.item_name_entry(stand_in_item),catalog.name_end()};
        if(!e.end || e.name+8>bytes.size()) continue;
        // A stand-in shop row keeps the row's original price, or costs 1
        // meseta with Cheap Key Items when the server says its item is
        // progression (for any player: the logic then expects shops to be
        // affordable before the party is together).
        const bool cheap=game_.placement().settings.cheap_key_items;
        for(const auto& l:catalog.locations())
            if(l.kind==rando::LocationKind::shop_slot && l.price+1<bytes.size() && game_.stand_in_at(l.id)) {
                const auto flags=state_.flags.find(l.id);
                if(cheap && flags!=state_.flags.end() && (flags->second&1)) { bytes[l.price]=1; bytes[l.price+1]=0; }
                else { bytes[l.price]=(*image.original)[l.price]; bytes[l.price+1]=(*image.original)[l.price+1]; }
            }
        entries_.push_back(e);
    }
    // A state from before the taken list: rebuilt from what was found.
    game_.list_taken(state_);
    rename(stand_in_name);
    save();
}

// The first eight letters the cartridge's font has (uppercase), then its name end.
void ArchipelagoLayer::rename(const std::string& full) {
    std::string letters;
    for(const char c:full) {
        const char u=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if((u>='A' && u<='Z') || (u>='0' && u<='9') || u==' ' || u=='.' || u=='-') letters+=u;
        if(letters.size()==8) break;
    }
    while(!letters.empty() && letters.back()==' ') letters.pop_back();
    if(letters.empty()) letters=stand_in_name;
    if(letters==written_) return;
    written_=letters;
    for(const auto& e:entries_) {
        auto& bytes=const_cast<Memory::Rom&>(*e.image);
        for(unsigned k=0;k<8;++k)
            bytes[e.name+k]=k<letters.size() ? static_cast<std::uint8_t>(letters[k]) : k==letters.size() ? e.end : std::uint8_t{' '};
    }
}

const app::retro::StandInNames* ArchipelagoLayer::stand_in(const rando::Ram& ram, bool portuguese) {
    try {
        // What the name follows: a new chest or fight, a shop's scene, a chosen row.
        game_.walking(ram);
        const auto pending=static_cast<std::uint16_t>(ram.peek(0xC2E1)|(ram.peek(0xC2E2)<<8));
        if(!last_pending_ || pending!=*last_pending_) {
            last_pending_=pending;
            const auto at=game_.pending_object(ram);
            named_=at && game_.stand_in_at(*at) ? at : std::nullopt;
        }
        const unsigned scene=ram.peek(0xC2DB);
        if(scene!=last_scene_) {
            last_scene_=scene;
            if(const auto rows=game_.shop_rows(ram);!rows.empty()) named_=rows.front().second;
        }
        if(const auto row=game_.chosen_row();row && game_.stand_in_at(*row)) named_=row;
        // Tones: the location being opened (a chest or fight, else the chosen
        // shop row), every shop row holding a check, and the slot's own items.
        auto opened=game_.pending_object(ram);
        if(const auto row=game_.chosen_row()) opened=row;
        names_.current_item=opened ? game_.shown_item(*opened) : 0u;
        names_.current_tone=opened ? static_cast<unsigned>(game_.location_tone(*opened,state_)) : 0u;
        if(frames_++%30==0 || portuguese!=names_portuguese_) {
            names_portuguese_=portuguese;
            names_.rows.clear();
            for(const auto& [offset,location]:game_.stand_in_rows())
                names_.rows[offset]=fold(game_.stand_in_label(location,state_,portuguese));
            names_.row_tones.clear();
            for(const auto& [offset,location]:game_.shop_slots())
                if(const auto tone=game_.location_tone(location,state_);tone!=ap::Tone::none) names_.row_tones[offset]=static_cast<unsigned>(tone);
            names_.item_tones.fill(0);
            for(const auto& [location,item]:state_.own)
                if(const auto shown=game_.shown_item(location);shown && shown!=ap::stand_in_item && shown<names_.item_tones.size())
                    if(const auto tone=game_.item_tone(item,state_);tone!=ap::Tone::none)
                        names_.item_tones[shown]=static_cast<std::uint8_t>(tone);
            // Items of this game the server sent (found anywhere).
            for(const auto& r:state_.received)
                if(const auto c=content_of(r.item);c && c->item && c->item<names_.item_tones.size() && !names_.item_tones[c->item])
                    if(const auto tone=game_.item_tone(r.item,state_);tone!=ap::Tone::none)
                        names_.item_tones[c->item]=static_cast<std::uint8_t>(tone);
        }
        // Without a stand-in to follow, the item is the slot's EXP placeholder (XP as Item).
        const auto full=fold(named_ ? game_.stand_in_label(*named_,state_,portuguese)
                                    : game_.placement().settings.xp_items ? std::string("EXP") : std::string(stand_in_name));
        names_.current=app::retro::fit(full,message_name_width);
        rename(full);
    } catch(const std::exception& e) { failed("names",e); }
    return &names_;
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
    link_.place(Game::place_of(ram));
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
            const auto name=toned(p.name,game_.location_tone(id,state_));
            if(portuguese) note=(p.name.empty() ? std::string("Enviou um item") : "Enviou "+name)+" para "+who;
            else note=(p.name.empty() ? std::string("Sent an item") : "Sent "+name)+" to "+who;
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

bool ArchipelagoLayer::adding(rando::Ram& ram, std::uint16_t back, std::uint8_t item) {
    try {
        const auto add=game_.adding(back,item,state_,ram);
        if(add.taken) { state_.taken.push_back(*add.taken); save(); }
        return add.skip;
    }
    catch(const std::exception& e) { failed("item add",e); return item==0; }
}

bool ArchipelagoLayer::give_anyway(rando::Ram& ram, std::uint16_t back, std::uint8_t item) {
    try { return game_.carry_check(back,item,state_,ram); }
    catch(const std::exception& e) { failed("carry check",e); return false; }
}

bool ArchipelagoLayer::give_worn(rando::Ram& ram, std::uint8_t item) {
    try { return game_.worn_check(item,state_,ram); }
    catch(const std::exception& e) { failed("worn check",e); return false; }
}

std::optional<std::string> ArchipelagoLayer::shop_choice(std::optional<std::uint32_t> row, std::uint8_t item) {
    try {
        game_.shop_choice(row,item);
        return game_.refused_sale(state_,names_portuguese_);
    } catch(const std::exception& e) { failed("shop",e); return std::nullopt; }
}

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

std::shared_ptr<ArchipelagoLayer> make_layer(const SlotStart& start, const app::SessionRoms& session,
                                             const app::SessionRoms& patched) {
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
    std::vector<ArchipelagoLayer::Image> images;
    for(unsigned i=0;i<2;++i) images.push_back({patched.images[i],session.images[i]});
    return std::make_shared<ArchipelagoLayer>(start,std::move(game),std::move(*state),std::move(images));
}
}
