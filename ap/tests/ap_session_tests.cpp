// SPDX-License-Identifier: GPL-3.0-or-later
// The Archipelago layer inside the running game, offline (the server address
// answers nothing), on the first-dungeon recording:
//
//   psmodern_ap_session_tests <cartridge.sms> <recordings folder> <work folder>
//
// - the link says it is offline and retries, by notes;
// - a chest's done flag set in play is found, kept in state.txt, unsent;
// - a story gift's add (00:279F, staged) finds the gift holding that item;
//   an add of item 0 is skipped and the game goes on;
// - a gift whose item the party carries already (Bortevo's old man, staged)
//   is given anyway while its location is unfound;
// - received items waiting in state.txt arrive one per exploration wait:
//   the item into the bag, meseta into the purse, each with its note, and
//   the save's count advances.
#include "ap/app/seed_layer.h"
#include "rando/patch.h"
#include "replay/recording.h"
#include "rom/rom.h"
#include "rom/sha1.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <iostream>
#include <stdexcept>

using namespace psmodern;
namespace {
void check(bool condition, const std::string& message) { if(!condition) throw std::runtime_error(message); }
struct Peek final : rando::Ram {
    Machine& m;
    explicit Peek(Machine& machine) : m(machine) {}
    std::uint8_t peek(std::uint16_t a) const override { return m.peek(a); }
    void poke(std::uint16_t a, std::uint8_t v) override { m.memory().write(a,v); }
};
}

int main(int argc, char** argv) {
    try {
        if(argc<4 || std::string(argv[1]).empty() || !std::filesystem::exists(argv[1])) return 77;
        const auto image=read_rom_image(argv[1]);
        const auto rec=replay::read(std::filesystem::path(argv[2])/"first-dungeon.psrec");
        const std::filesystem::path folder=std::filesystem::path(argv[3])/"ap-session";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);

        // A slot made of a randomizer seed's contents, every item the slot's own.
        const rando::Catalog catalog(image);
        rando::Settings settings; settings.seed=77; settings.npc_checks=true;
        const auto seed=rando::generate(catalog,settings);
        ap::Slot slot;
        slot.settings=settings;
        std::map<std::uint16_t,ap::Scouted> scouted;
        const auto& locations=catalog.locations();
        std::optional<std::size_t> chest, gift, hover;
        for(std::size_t i=0;i<locations.size();++i) {
            if(!seed.shuffled[i]) continue;
            const auto& c=seed.contents[i];
            std::int64_t item=ap::base_id+ap::nothing_offset;
            if(c.item) item=ap::base_id+c.item;
            else if(c.money) item=ap::base_id+ap::money_offset+c.money;
            scouted[locations[i].id]={item,1};
            if(!chest && locations[i].kind==rando::LocationKind::item_chest && locations[i].record) chest=i;
            if(!gift && locations[i].kind==rando::LocationKind::gift && c.item) gift=i;
            if(locations[i].name=="Hovercraft") hover=i;
        }
        check(chest && gift && hover && *hover!=*gift,"a chest and two gifts to stage");
        // The old man in Bortevo gives his item by a jump to 00:279F; this
        // seed's item for him is the slot's own (a stand-in would be found
        // by its call, which a jump does not leave).
        scouted[locations[*hover].id]={ap::base_id+rando::item::hovercraft,1};
        // The chest holds another player's item: the stand-in, named after it.
        scouted[locations[*chest].id]={ap::base_id+0x0F,2};
        const auto placement=ap::build_placement(catalog,slot,scouted,1);
        {
            std::ofstream out(folder/"placement.txt");
            out<<rando::write_placement(catalog,placement);
        }
        ap::SlotState state;
        state.seed_name="test"; state.player=1;
        state.players[2]="Bob";
        state.placed[locations[*chest].id]={ap::base_id+0x0F,2,"Hookshot"};
        state.received={{ap::base_id+0x0F,2,ap::base_id+0x1000},{ap::base_id+ap::money_offset+250,2,ap::base_id+0x1001}};
        state.save(folder/"state.txt");

        app::SessionRoms roms;
        roms.images[0]=std::make_shared<const std::vector<std::uint8_t>>(image);
        ap::SlotStart start;
        start.folder=folder; start.settings=settings;
        start.server="ws://127.0.0.1:9"; start.slot="Alis";
        start.uuid_file=folder/"uuid";
        const auto patched=rando::patched_session_image(image,catalog,placement);
        app::SessionRoms played;
        played.images[0]=patched;
        auto layer=ap::make_layer(start,roms,played);
        const auto entry=catalog.item_name_entry(ap::stand_in_item);
        const auto table_name=[&] { return std::string(patched->begin()+static_cast<std::ptrdiff_t>(entry),patched->begin()+static_cast<std::ptrdiff_t>(entry+8)); };
        check(table_name().rfind("AP ITEM",0)==0,"the stand-in starts as AP ITEM in the cartridge's name table");
        {
            // Cheap Key Items: a stand-in shop row whose item the server marks
            // as progression costs 1 meseta; another keeps the cartridge's price.
            const std::filesystem::path cheap_folder=folder.parent_path()/"ap-cheap";
            std::filesystem::remove_all(cheap_folder);std::filesystem::create_directories(cheap_folder);
            ap::Slot cheap_slot;cheap_slot.settings=settings;cheap_slot.settings.cheap_key_items=true;
            std::vector<const rando::Location*> rows;
            for(const auto& l:locations) if(l.kind==rando::LocationKind::shop_slot && l.original_item!=rando::item::secrets) rows.push_back(&l);
            check(rows.size()>=2,"two shop rows to price");
            std::map<std::uint16_t,ap::Scouted> other{{rows[0]->id,{ap::base_id+0x0F,2,1}},{rows[1]->id,{ap::base_id+0x0F,2,0}}};
            const auto cheap_placement=ap::build_placement(catalog,cheap_slot,other,1);
            {std::ofstream out(cheap_folder/"placement.txt");out<<rando::write_placement(catalog,cheap_placement);}
            ap::SlotState cheap_state;cheap_state.seed_name="cheap";cheap_state.player=1;
            cheap_state.flags[rows[0]->id]=1;cheap_state.flags[rows[1]->id]=0;
            cheap_state.save(cheap_folder/"state.txt");
            ap::SlotStart cheap_start=start;cheap_start.folder=cheap_folder;cheap_start.settings=cheap_slot.settings;
            const auto cheap_image=rando::patched_session_image(image,catalog,cheap_placement);
            app::SessionRoms cheap_played;cheap_played.images[0]=cheap_image;
            const auto cheap_layer=ap::make_layer(cheap_start,roms,cheap_played);
            auto price=[&](const rando::Location& l) { return (*cheap_image)[l.price]|((*cheap_image)[l.price+1]<<8); };
            check(price(*rows[0])==1,"Cheap Key Items: a progression stand-in costs 1 meseta");
            check(price(*rows[1])==(image[rows[1]->price]|(image[rows[1]->price+1]<<8)) && price(*rows[1])!=1,
                  "another stand-in keeps the cartridge's price");
        }

        auto session=std::make_shared<rando::Session>(catalog,placement,image);
        app::FrameDriver d(patched,app::SaveStore(folder,identify_digest(sha1(image))));
        d.set_randomizer(session);
        d.set_seed_layer(layer);
        auto& m=d.machine();
        auto poke=[&](std::uint16_t a,std::uint8_t v) { m.memory().write(a,v); };
        const auto flag=static_cast<std::uint16_t>(image[locations[*chest].record+2]|(image[locations[*chest].record+3]<<8));
        const auto gift_item=placement.contents[*gift].item;

        std::uint64_t walking=0, first_event=0, note_since=0, gift_at=0, zero_at=0, tajim_at=0, tajim_heard=0, hover_at=0;
        unsigned scenes=0; int last_mode=-1;
        std::string note_text;
        bool offline_noted=false, item_noted=false, money_noted=false, gift_found=false, zero_skipped=false;
        for(std::uint64_t n=0;n<rec.frames;++n) {
            auto input=rec.input_at(n);
            if(d.rando_notice() && *d.rando_notice()!=note_text) {
                note_text=*d.rando_notice(); note_since=n;
                std::cout<<"note at "<<n<<": "<<note_text<<"\n";
                offline_noted|=note_text.rfind("Archipelago offline",0)==0;
                item_noted|=note_text=="Received "+catalog.item_name(0x0F)+" from Bob";
                money_noted|=note_text=="Received 250 meseta from Bob";
            }
            if(!d.rando_notice()) note_text.clear();
            if(first_event) {
                input={};
                if(m.peek(0xC2D3)!=0) input.pads[0].two=(n/4)%2==0;
                if(d.rando_notice() && n>=note_since+40 && n<note_since+42) input.pads[0].one=true;
            }
            const auto out=d.run(input);
            check(!d.stopped(),"the game stopped at frame "+std::to_string(n)+": "+d.stopped().value_or(""));
            check(!out.save_error,"save error");
            const bool on_map=m.peek(0xC202)==9;
            walking=on_map ? walking+1 : 0;
            if(m.peek(0xC202)==13 && last_mode!=13) ++scenes;
            last_mode=m.peek(0xC202);
            if(!first_event && scenes>=2 && walking==60) {
                first_event=n;
                // The chest opened: the object check keeps its flag in C2E1
                // (01:6997) and 00:28F3 sets it. This first chest is the Compass
                // chest, which a new game starts done, so the flag alone is not enough.
                check(m.peek(flag)==0xFF && !layer->state().found.count(locations[*chest].id),
                      "the Compass chest starts done and is not found before it is opened");
                poke(0xC2E1,static_cast<std::uint8_t>(flag)); poke(0xC2E2,static_cast<std::uint8_t>(flag>>8));
                poke(flag,0xFF);
            }
            // A gift's add, staged as the randomizer's session test does: the
            // CPU goes to 00:279F with an item and a return address.
            const auto stage=[&](std::uint8_t item) {
                auto& cpu=m.cpu();
                const auto back=cpu.pc.uint16_value;
                const auto sp=static_cast<std::uint16_t>(cpu.sp.uint16_value-2);
                poke(sp,back&0xff); poke(static_cast<std::uint16_t>(sp+1),back>>8);
                cpu.sp.uint16_value=sp;
                poke(rando::party::current_item,item);
                cpu.pc.uint16_value=0x279F;
            };
            const bool calm=first_event && on_map && m.peek(0xC2D3)==0 && !m.depth() && m.cpu().pc.uint16_value==0x0055 &&
                            !d.rando_notice() && m.peek(rando::party::inventory_count)<24;
            if(calm && !zero_at && n>first_event+600) {
                zero_at=n;
                const auto count=m.peek(rando::party::inventory_count);
                stage(0);
                d.run({});
                check(m.peek(rando::party::inventory_count)==count && !d.stopped(),"an add of item 0 is skipped and play goes on");
                zero_skipped=true;
            } else if(calm && zero_at && !gift_at && n>zero_at+120) {
                gift_at=n;
                stage(gift_item);
            }
            if(gift_at && !gift_found && layer->state().found.count(locations[*gift].id)) gift_found=true;
            // Bortevo's old man (01:5566) after the talk in Casba ($C508) with
            // Hapsby in the bag and his item already carried (a Hovercraft
            // received first): he asks 00:282E whether the party carries it
            // and refuses if so, unless the layer answers "not carried" while
            // his location is unfound. The host sees that question only if
            // 00:282E is an observed entry.
            if(calm && gift_found && !hover_at && n>gift_at+300) {
                hover_at=n;
                poke(0xC508,1);
                const auto count=m.peek(rando::party::inventory_count);
                poke(static_cast<std::uint16_t>(rando::party::inventory+count),rando::item::hapsby);
                poke(static_cast<std::uint16_t>(rando::party::inventory+count+1),rando::item::hovercraft);
                poke(rando::party::inventory_count,static_cast<std::uint8_t>(count+2));
                auto& cpu=m.cpu();
                const auto back=cpu.pc.uint16_value;
                const auto sp=static_cast<std::uint16_t>(cpu.sp.uint16_value-2);
                poke(sp,back&0xff); poke(static_cast<std::uint16_t>(sp+1),back>>8);
                cpu.sp.uint16_value=sp; cpu.pc.uint16_value=0x5566;
            }
            // Tajim (01:5438) with Noah wearing the item he gives: refusing
            // would be one message (258); the duel's party check follows
            // instead, so more messages are heard.
            // The old man's gift leaves the party in a scene, where Tajim
            // talks too: any quiet frame of the main loop will do.
            const bool quiet=first_event && m.peek(0xC2D3)==0 && !m.depth() && m.cpu().pc.uint16_value==0x0055 && !d.rando_notice();
            if(quiet && hover_at && !tajim_at && n>hover_at+300) {
                tajim_at=n; tajim_heard=session->messages_heard();
                poke(0xC43B,m.peek(0x543D));
                auto& cpu=m.cpu();
                const auto back=cpu.pc.uint16_value;
                const auto sp=static_cast<std::uint16_t>(cpu.sp.uint16_value-2);
                poke(sp,back&0xff); poke(static_cast<std::uint16_t>(sp+1),back>>8);
                cpu.sp.uint16_value=sp; cpu.pc.uint16_value=0x5438;
            }
            if(tajim_at && n>tajim_at+600 && item_noted && money_noted) break;
        }
        check(offline_noted,"the link notes it is offline and retries");
        check(layer->state().found.count(locations[*chest].id),"the opened chest is found");
        check(table_name()=="HOOKSHOT","the stand-in is named after the chest's item, eight letters, in the name table");
        check(zero_skipped,"an item 0 add was staged");
        check(gift_found,"the staged gift is found by its item");
        std::cout<<"Tajim staged at "<<tajim_at<<": "<<(session->messages_heard()-tajim_heard)<<" messages\n";
        check(tajim_at && session->messages_heard()>=tajim_heard+2,"Tajim does not refuse an item Noah wears while his location is unsent");
        std::cout<<"Hovercraft staged at "<<hover_at<<"\n";
        // The gift leaves the party in a scene to the end of the recording; in
        // play the walk back onto Bortevo's map comes next, and its
        // exploration wait collects what the add found.
        {
            Peek ram(m);
            layer->service(ram,false,rec.frames);
        }
        check(layer->state().found.count(locations[*hover].id),"Bortevo's old man gives his item, carried already, while his location is unfound");
        check(item_noted && money_noted,"the received items are noted with their sender");
        bool in_bag=false;
        for(unsigned k=0;k<m.peek(rando::party::inventory_count);++k) in_bag|=m.peek(static_cast<std::uint16_t>(rando::party::inventory+k))==0x0F;
        check(in_bag && ap::Game::given(Peek(m))==2,"the received item is in the bag and the save counts two");
        const auto saved=ap::SlotState::load(folder/"state.txt");
        check(saved && saved->found.count(locations[*chest].id) && saved->unsent().size()>=2,"the finds are kept on disk, unsent");
        std::cout<<"Archipelago session tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
