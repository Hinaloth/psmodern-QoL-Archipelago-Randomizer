# PhantasyStarModern-AP

English | [Português (Brasil)](README.pt-BR.md)

> [!IMPORTANT]
> This is an unofficial fan project and includes **no game data**. You need
> your own dump of the Sega Master System **Phantasy Star** cartridge (US Rev-A
> or the Brazilian Tec Toy release).

**Phantasy Star for [Archipelago](https://archipelago.gg)**, the multiworld
randomizer. The game is played in
[PSModern](https://github.com/carbiecarbie/psmodern), a C++ reimplementation
of the Master System original, with the Archipelago client built in: no
emulator, no Lua script, no patch to apply. Your chests, fight rewards, story
gifts, buried items and shop rows hold items from every game in the room, and
yours are spread across theirs. The goal is to defeat Dark Falz.

## What you need

- Your Phantasy Star cartridge image (US Rev-A or Brazilian Tec Toy).
- PSModern with the Archipelago client, from this repository's Releases (or
  built from source, below).
- `psmodern.apworld`, from the same Releases, and Archipelago 0.6.7 or later.

## Setting up

The [setup guide](ap/apworld/psmodern/docs/setup_en.md) covers this in more
detail, with tracking and troubleshooting.

1. Put `psmodern.apworld` in Archipelago's `custom_worlds` folder. Keep a
   single copy there: two copies of the same world make generation fail.
2. Make your options file (YAML); the Archipelago Launcher can write a
   template for **Phantasy Star (PSModern)**. Generate and host the room as
   for any other game.
3. Start PSModern (on first launch, **Choose ROM file** selects your
   cartridge image) and choose **ARCHIPELAGO** on the start screen. Enter the
   server (for example `archipelago.gg:38281`), your slot name and the
   password if there is one, then **CONNECT**. Server addresses and passwords can be pasted with Ctrl+V.

The game keeps playing if the server drops: what you find is kept and sent
when it answers again, even after restarting, and **PLAY OFFLINE (LAST SLOT)**
starts your last slot without a server. If the room comes back on another
port, connect again with the new address and the same slot.

## Options

| Option | What it does |
| --- | --- |
| Item Delivery | Local Items (default): your own items sit in your world as in the randomizer. Remote Items: every location holds a stand-in, and all your items come from the server. |
| Shuffle Shop Stock | On by default: shop rows are locations. Off leaves the shops as in the original. |
| Shuffle Money Chests | The meseta in dungeon chests is shuffled with the items. |
| Progressive Companions | Myau, Odin and Noah become items; they still join in their usual order. |
| NPC Checks | Suelo, the villagers of Uzo and Casba, Sopia's leader and Eppi's elder give an item; the last four also hint at one of your progression items. |
| Cheap Key Items | A progression item in a shop costs 1 meseta. |
| Empty Chests | Vanilla (default), Shuffled or Filled with everyday items. |
| XP as Item | Off (default), Standard or Max: experience bundles replace everyday items and small sums. |

The [player guide](ap/apworld/psmodern/docs/en_Phantasy%20Star%20(PSModern).md)
explains the logic and the game's particular rules: gifts you already carry,
the ways into Gothic, Motavia and Dezoris, Myau's TRAP, and the way home from
the floating castle.

## In the game

- Items found and received are announced in a note, with the sender or the
  receiver. With the Enhanced windows, item names take the Archipelago colours
  (progression purple, useful blue, filler cyan, trap salmon) in messages and
  shop rows.
- Another player's item shows as a stand-in named after it.
- PSModern's optional quality-of-life settings are all here (Options, Quality
  of life): door keys, menu cursor memory, the Hover button, the revealed map,
  fake walls and pitfalls on the automap, and a **Dark Falz** setting (100%,
  75%, 50% or 25% of his HP and attack). All start off, or at 100%. See the
  [player controls](docs/player-controls.md#in-game-options).

## Tracker

A [PopTracker](https://github.com/black-sliver/PopTracker) pack with the
world's logic, a map per dungeon floor and automatic tracking of items,
checks and where you are:
[PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker).

## Building from source

Build as for PSModern; see its [README](https://github.com/carbiecarbie/psmodern#readme)
and [docs/development.md](docs/development.md). The Archipelago client is on by
default (`-DPSMODERN_ARCHIPELAGO=OFF` leaves it out); its dependencies, the
apworld's data export and the end-to-end checks are described in
[ap/README.md](ap/README.md).

## Related projects

- [PSModern](https://github.com/carbiecarbie/psmodern): the reimplementation
  this is built on. Its README covers the game itself, the platforms and the
  controls.
- [psmodern-randomizer-and-qol](https://github.com/Hinaloth/psmodern-randomizer-and-qol):
  the single-player item randomizer and quality-of-life options this edition
  builds on.

## License

GPL-3.0-or-later, as PSModern: see [LICENSE](LICENSE).
