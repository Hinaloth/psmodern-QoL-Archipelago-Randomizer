# PSModern Randomizer and QoL

English | [Português (Brasil)](README.pt-BR.md)

> [!IMPORTANT]
> This is an unofficial fan project and includes **no game data**. You need
> your own dump of the Sega Master System **Phantasy Star** cartridge (US Rev-A
> or the Brazilian Tec Toy release).

**Phantasy Star with an item randomizer, [Archipelago](https://archipelago.gg)
multiworld support and extra quality-of-life options.** It is built on
[PSModern](https://github.com/carbiecarbie/psmodern), a C++ reimplementation of
the Master System original that runs from your own cartridge image. Everything
about the game itself, its platforms, controls, widescreen, translations and
other options is in [PSModern's README](https://github.com/carbiecarbie/psmodern#readme);
this page covers what this version adds.

Every addition starts off. With the randomizer unused and every option off,
the game plays as PSModern does, the same as the cartridge.

<p align="center">
  <img src="docs/images/randomizer.png" alt="The start screen with Randomizer under Play, and the randomizer screen with a seed and its settings">
</p>

## What you need

- Your Phantasy Star cartridge image, uncompressed: the US Rev-A release
  (SHA-1 `07fcf297be4f4c9d92cd3f119a7ac48467e06838`) or the Brazilian Tec Toy
  release (`fd8dad6acb6fa75dc8e9bbaea2a7e9fd486fc2dd`).
- This version of PSModern, from this repository's Releases (Windows), or built
  from source (below).
- For Archipelago: `psmodern.apworld`, from the same Releases, and Archipelago
  0.6.7 or later.

## The randomizer

**Randomizer**, under **Play** on the start screen, starts a single-player game
where the items have moved between the places that give them: dungeon chests,
boss and fight rewards, story gifts, the two buried items and the shops. Type
or draw a seed and choose what moves:

| Setting | What it does |
| --- | --- |
| Shops | Shuffled (default): what the shops sell is shuffled too. Original leaves them as they are. |
| Money chests | Shuffled: the meseta in dungeon chests is shuffled with the items. |
| Progressive companions | Myau, Odin and Noah (Lutz) become items; they still join in their usual order. |
| NPC checks | Suelo, the villagers of Uzo and Casba, Sopia's leader and Eppi's elder give an item; the last four also tell where one of your key items is. |
| Cheap key items | A key item in a shop costs 1 meseta. |
| Empty chests | Vanilla (default), Shuffled, or Filled with everyday items. |
| XP as Item | Off (default), On or Max: bundles of experience replace everyday items and small sums (Max goes past level 30's experience). |

Every seed can be finished: the logic places each key item where you can
reach it with what came before. What people give you is named in a note at
the bottom of the screen, since their own words still name the original item.
Each seed keeps its own saves, apart from your ordinary ones, with a spoiler
list of where everything went; a newer version never moves items under a seed
you have started. The same seeds start from the command line with
`--randomizer <seed>` ([details](docs/player-controls.md)).

The randomizer and the Archipelago world share one logic: the apworld's rules
are exported from the randomizer's own code and checked against it, so a rule
that changes for one changes for both.

## Archipelago

The Archipelago client is built into the game: no emulator, no Lua script, no
patch to apply. Your chests, rewards, gifts, buried items and shop rows hold
items from every game in the room, and yours are spread across theirs. The
goal is to defeat Dark Falz.

The [setup guide](ap/apworld/psmodern/docs/setup_en.md) covers the steps in
more detail, with tracking and troubleshooting.

1. Put `psmodern.apworld` in Archipelago's `custom_worlds` folder. Keep a
   single copy there: two copies of the same world make generation fail.
2. Make your options file (YAML); the Archipelago Launcher can write a
   template for **Phantasy Star (PSModern)**. Generate and host the room as
   for any other game.
3. Start PSModern (on first launch, **Choose ROM file** selects your cartridge
   image) and choose **Archipelago** on the start screen. Enter the server (for
   example `archipelago.gg:38281`), your slot name and the password if there is
   one, then **CONNECT**. Ctrl+V pastes.

The YAML options are the randomizer's settings above (XP as Item's On is
called Standard there), plus **Item Delivery**:
Local Items (default) keeps your own items in your world, as in the
randomizer; Remote Items puts a stand-in at every location, and all your items
come from the server. Another player's item shows as a stand-in named after
it. Item names show their importance in colour (progression gold, useful
blue, filler grey, trap red) in the notes and, with the Enhanced windows, in
the game's messages and shop rows.

The game keeps playing if the server drops: what you find is kept and sent
when it answers again, even after restarting, and **PLAY OFFLINE (LAST SLOT)**
starts your last slot without a server. If the room comes back on another port,
connect again with the new address and the same slot.

A [PopTracker](https://github.com/black-sliver/PopTracker) pack, with the
world's logic, a map per dungeon floor and automatic tracking of items, checks
and where you are, lives in
[PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker).

## Quality of life

These are in **Options**, **Quality of life**, on top of PSModern's own
options. They work in any game, randomized or not, and all start off (Dark Falz
at 100%).

| Option | What it does |
| --- | --- |
| Door keys | In a dungeon, a button opens a locked door when the Dungeon Key or the Miracle Key is in the bag, and a magic door when the Miracle Key is. |
| Menu cursor | Menus open where you left their cursor, for the rest of the session. |
| Hover button | On a world map, a button boards the Hovercraft when you face the sea with it in the bag, and gets off when you face land. |
| Revealed map | The automap shows each dungeon floor whole. |
| Fake walls | The automap hatches the game's hidden passages until you walk through them. |
| Pitfalls | The automap shows pitfalls before you fall in. |
| Dark Falz | His HP and attack at 100%, 75%, 50% or 25% of the cartridge's. |
| Return home | An action, confirmed twice: the party leaves any dungeon and lands by Alis's home in Camineet, as FLY would set it down. A way out of any softlock. |

<p align="center">
  <img src="docs/images/options-pages.png" alt="The Quality of life page on Return home, the Gameplay page and the Picture and sound page in Portuguese">
</p>

The [player controls](docs/player-controls.md#in-game-options) describe each
one in full.

## What plays differently from the original

A randomized game follows the original's rules, but items can now come in
any order the logic allows, and a few rules had to be settled for that. Expect
these:

- **The Hovercraft can come first.** It alone opens Gothic, Loar, Abion and
  Bortevo by water, and it is the only way to the lost island's tower and
  Drasgow's dungeon. On foot, the way is the manhole, which opens with Noah's
  (Lutz's) recruitment in Maharu Cave (the Road Pass, the Passport and the
  Governor's Letter), not with Noah in the party.
- **Motavia and Dezoris without Luveno's ship.** The Road Pass, the Passport
  and the Hovercraft reach Uzo, Casba and their caves by going round Motavia's
  sea from Paseo, and Dezoris from Uzo. Sopia always needs the Gas Shield, and
  the Mirror Shield on the lake's island can only be dug up after Sopia's
  leader has spoken.
- **Luveno's ship before the Land Rover** cuts Paseo, its shops and Maharu
  Cave off until you have the Land Rover, or the Hovercraft. Visit them before
  taking the ship if you can.
- **Palma's spaceport without the Road Pass is a trap.** From Gothic's side
  you can walk into it, but its gates back out, to Gothic and to Camineet,
  need the Road Pass, and the Passport only flies you to Paseo's spaceport,
  whose way into Paseo needs the Road Pass too. Without it, only FLY, a
  Transer or Return home gets you out. The logic never sends you there
  without the Road Pass, so its shop and Passport office count only with it.
- **A way out of a dungeon** is the Flute (never used up), or Myau's or
  Noah's EXIT spell. The Escaper only flees battles, and the Transer and FLY
  work only outside a dungeon. Medusa's Tower needs the Dungeon Key or a way
  out, since a pit on its first floor drops you behind locked doors. The
  Laconian Shield dungeon's pit is the original's trap: its sealed room counts
  only once you have a way out.
- **The logic asks for Myau or Noah, not their level.** TRAP, which clears a
  pit, is Myau's second field spell (level 15); EXIT is her third and Noah's
  second. A young companion may not know them yet.
- **Gifts you already carry.** A gift, seller or buried spot that would give
  nothing because you carry its item gives it anyway the first time, so its
  check is never lost.
- **Key items cannot be sold or dropped**, and a shop sells each one once,
  since a seed has one copy of each.
- **Settled events.** Bortevo's old man gives the Hovercraft only after
  Casba's villager has told of it, with Hapsby in the bag. The Laerma nuts need
  a second Laconian Pot besides the one Myau's trade takes. The Governor gives
  nothing once Noah has joined, and Palma's Passport office sells nothing once
  the ship is yours, so both only ever hold everyday items. Flash is never
  shuffled: shops that sell it keep it.
- **The floating castle**, as in the original: after Lassic you need FLY or a
  Transer to get home and finish the game, or Return home.

The [player guide](ap/apworld/psmodern/docs/en_Phantasy%20Star%20(PSModern).md)
has the full list, and the [randomizer chapter](docs/how-it-works/randomizer.md)
explains how each rule was settled.

## Building from source

Build as for PSModern; see its [README](https://github.com/carbiecarbie/psmodern#readme)
and [docs/development.md](docs/development.md). The Archipelago client is on by
default (`-DPSMODERN_ARCHIPELAGO=OFF` leaves it out); its dependencies, the
apworld's data export and the end-to-end checks are described in
[ap/README.md](ap/README.md).

## Related projects

- [PSModern](https://github.com/carbiecarbie/psmodern): the reimplementation
  this is built on.
- [PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker):
  the PopTracker pack.

## License

GPL-3.0-or-later, as PSModern: see [LICENSE](LICENSE).
