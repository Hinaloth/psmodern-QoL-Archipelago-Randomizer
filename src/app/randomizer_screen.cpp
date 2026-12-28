// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/randomizer_screen.h"
#include "app/options_menu.h"
#include "app/retro_font.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <random>

namespace psmodern::app {
namespace {
constexpr std::size_t max_digits=19;              // every 19-digit number fits in 64 bits
}

void RandomizerScreen::open(const rando::Settings& initial, bool show_folder) {
    visible_=true; armed_=false; show_folder_=show_folder; missing_seed_=false;
    selected_=start;
    digits_=std::to_string(initial.seed);
    shops_=initial.shops; money_=initial.money_chests;
    companions_=initial.companions; npc_=initial.npc_checks; cheap_=initial.cheap_key_items;
    empty_=initial.empty_chests;
    xp_=!initial.xp_items ? 0 : initial.xp_max ? 2 : 1;
}

rando::Settings RandomizerScreen::settings() const {
    rando::Settings s;
    s.seed=digits_.empty() ? 0 : std::stoull(digits_);
    s.shops=shops_; s.money_chests=money_;
    s.companions=companions_; s.npc_checks=npc_; s.cheap_key_items=cheap_;
    s.empty_chests=empty_;
    s.xp_items=xp_!=0; s.xp_max=xp_==2;
    return s;
}

// Vanilla, shuffled, filled, and round again.
void RandomizerScreen::step_empty(bool forward) {
    const unsigned n=3, at=static_cast<unsigned>(empty_);
    empty_=static_cast<rando::EmptyChests>((at+(forward ? 1 : n-1))%n);
}

void RandomizerScreen::set_seed(std::uint64_t seed) { digits_=std::to_string(seed); missing_seed_=false; }

void RandomizerScreen::digit(char d) {
    if (!visible_ || selected_!=seed || d<'0' || d>'9') return;
    if (digits_=="0") digits_.clear();
    if (digits_.size()<max_digits) digits_+=d;
    missing_seed_=false;
}
void RandomizerScreen::erase() {
    if (visible_ && selected_==seed && !digits_.empty()) digits_.pop_back();
}

RandomizerScreen::Result RandomizerScreen::update(const MenuInput& input) {
    if (!visible_) return Result::none;
    if (!input.focused) { armed_=false; return Result::none; }
    if (!input.any()) { armed_=true; return Result::none; }
    if (!armed_) return Result::none;
    armed_=false;
    if (input.cancel || input.toggle) { visible_=false; return Result::back; }
    if (input.up!=input.down) {
        do selected_=(selected_+(input.down ? 1 : row_count-1))%row_count; while (!selectable(selected_));
        return Result::none;
    }
    if (input.left!=input.right) {
        switch (selected_) {
        case seed: {
            const auto value=settings().seed;
            if (input.right && value<std::stoull(std::string(max_digits,'9'))) set_seed(value+1);
            else if (input.left && value>0) set_seed(value-1);
            break;
        }
        case shops: shops_=shops_==rando::ShopMode::stock ? rando::ShopMode::off : rando::ShopMode::stock; break;
        case money: money_=!money_; break;
        case companions: companions_=!companions_; break;
        case npc: npc_=!npc_; break;
        case cheap: cheap_=!cheap_; break;
        case empty: step_empty(input.right); break;
        case xp: xp_=(xp_+(input.right ? 1 : 2))%3; break;
        default: break;
        }
        return Result::none;
    }
    if (!input.accept) return Result::none;
    switch (selected_) {
    case reroll: return Result::reroll;
    case shops: shops_=shops_==rando::ShopMode::stock ? rando::ShopMode::off : rando::ShopMode::stock; return Result::none;
    case money: money_=!money_; return Result::none;
    case companions: companions_=!companions_; return Result::none;
    case npc: npc_=!npc_; return Result::none;
    case cheap: cheap_=!cheap_; return Result::none;
    case empty: step_empty(true); return Result::none;
    case xp: xp_=(xp_+1)%3; return Result::none;
    case start:
        if (digits_.empty()) { missing_seed_=true; return Result::none; }
        visible_=false; return Result::start;
    case folder: return Result::open_folder;
    case back: visible_=false; return Result::back;
    default: return Result::none;
    }
}

std::uint64_t RandomizerScreen::random_seed() {
    std::random_device device;
    const auto now=static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    const std::uint64_t mixed=(static_cast<std::uint64_t>(device())<<32 ^ device()) ^ (now*0x9E3779B97F4A7C15ull);
    return mixed%10'000'000'000ull;
}

void RandomizerScreen::render(std::span<std::uint32_t> pixels, Language language, bool save_exists) const {
    using namespace settings_style;
    const bool br=language==Language::portuguese;
    std::fill(pixels.begin(),pixels.end(),retro::black);
    // The settings windows' look (options_menu.h): nine rows above the help,
    // the actions in the footer, as on the Language screen.
    frame(pixels);
    heading(pixels,br ? "Aleatorizador" : "Randomizer");
    const auto s=settings();
    const std::array<std::string,row_count> labels{
        br ? "Semente" : "Seed",
        br ? "Nova semente aleatória" : "New random seed",
        br ? "Lojas" : "Shops",
        br ? "Baús de dinheiro" : "Money chests",
        br ? "Companheiros progressivos" : "Progressive companions",
        br ? "Conversas como checks" : "NPC checks",
        br ? "Itens-chave baratos" : "Cheap key items",
        br ? "Baús vazios" : "Empty chests",
        br ? "EXP como item" : "XP as Item",
        br ? "Começar" : "Start",
        br ? "Pasta das sementes" : "Seeds folder",
        br ? "Voltar" : "Back"};
    std::array<std::string,row_count> values{};
    values[seed]=digits_.empty() ? "_" : digits_+(selected_==seed ? "_" : "");
    values[shops]=s.shops==rando::ShopMode::stock ? (br ? "Misturadas" : "Shuffled") : (br ? "Originais" : "Original");
    values[money]=s.money_chests ? (br ? "Misturados" : "Shuffled") : (br ? "Originais" : "Original");
    values[companions]=s.companions ? (br ? "Sim" : "On") : (br ? "Não" : "Off");
    values[npc]=s.npc_checks ? (br ? "Sim" : "On") : (br ? "Não" : "Off");
    values[cheap]=s.cheap_key_items ? (br ? "Sim" : "On") : (br ? "Não" : "Off");
    values[empty]=s.empty_chests==rando::EmptyChests::vanilla ? (br ? "Originais" : "Vanilla") :
                  s.empty_chests==rando::EmptyChests::shuffled ? (br ? "Misturados" : "Shuffled") :
                                                                 (br ? "Preenchidos" : "Filled");
    values[xp]=!s.xp_items ? (br ? "Não" : "Off") : s.xp_max ? (br ? "Máximo" : "Max") : (br ? "Sim" : "On");
    constexpr int top=33, spacing=11, list_end=131;
    for (unsigned row=seed;row<start;++row) {
        const int y=top+spacing*int(row);
        const bool on=row==selected_;
        if (on) highlight(pixels,y);
        retro::text(pixels,25,y,labels[row],on ? gold : retro::white);
        retro::text(pixels,231,y,values[row],on ? gold : muted,retro::Align::right);
        if (row+1<start) retro::divider(pixels,19,y+spacing-2,218,rule);
    }
    retro::divider(pixels,18,list_end,220,edge);
    const char* status;
    if (missing_seed_) status=br ? "Digite um número de semente." : "Type a seed number.";
    else if (selected_==companions) status=br ? "Myau, Odin e Noah viram itens." : "Myau, Odin and Noah become items.";
    else if (selected_==npc) status=br ? "Suelo e as dicas dão itens." : "Suelo and hint people give items.";
    else if (selected_==cheap) status=br ? "Itens-chave nas lojas: 1 meseta." : "Key items in shops cost 1 meseta.";
    else if (selected_==empty)
        status=empty_==rando::EmptyChests::filled ? (br ? "Baús vazios ganham itens extras." : "Empty chests get extra items.") :
               empty_==rando::EmptyChests::shuffled ? (br ? "Baús vazios entram na mistura." : "Empty chests join the shuffle.") :
                                                      (br ? "Baús vazios continuam vazios." : "Empty chests stay empty.");
    else if (selected_==xp) status=xp_==2 ? (br ? "EXP nos baús até o nível 30." : "XP in chests, up to level 30.") :
                                           (br ? "Pacotes de EXP nos baús." : "Bundles of XP in chests.");
    else if (selected_==seed) status=br ? "Digite números, ou Esquerda/Direita." : "Type digits, or Left/Right to step.";
    else if (save_exists) status=br ? "Esta semente já tem um save: Começar continua." : "This seed has a save: Start continues it.";
    else status=br ? "Toda semente pode ser terminada." : "Every seed can be finished.";
    paragraph(pixels,list_end+8,status,2,missing_seed_ ? gold : muted);
    std::string folder_line=(br ? "Pasta: randomizer/" : "Folder: randomizer/")+s.text();
    if (retro::text_width(folder_line)>216) folder_line="randomizer/"+s.text();      // the longest settings
    if (retro::text_width(folder_line)>216) {                                        // and the longest seeds: the end shown
        folder_line="..."+folder_line;
        while (retro::text_width(folder_line)>216) folder_line.erase(3,1);
    }
    retro::text(pixels,20,158,folder_line,edge);
    retro::divider(pixels,18,169,220,edge);
    // Start and the folder from the left, Back on the right.
    int x=16;
    for (unsigned row=start;row<back;++row) {
        if (!selectable(row)) continue;
        const int w=retro::text_width(labels[row])+16;
        if (row==selected_) highlight(pixels,176,x,w);
        retro::text(pixels,x+9,176,labels[row],row==selected_ ? gold : retro::white);
        x+=w+4;
    }
    const int w=retro::text_width(labels[back])+16;
    if (selected_==back) highlight(pixels,176,240-w,w);
    retro::text(pixels,232,176,labels[back],selected_==back ? gold : muted,retro::Align::right);
}
}
