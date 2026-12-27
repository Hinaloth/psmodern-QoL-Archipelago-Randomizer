# PSModern Archipelago

Archipelago multiworld support for PSModern's Phantasy Star, built on the
randomizer (`src/rando/`) without changing it.

## Layout

| Path | What it is |
| --- | --- |
| `export/ap_export.cpp` | `psmodern_ap_export`: writes the apworld's `data.py` (and the logic test cases) from the randomizer's catalog |
| `export/ap_check.cpp` | `psmodern_ap_check`: says whether the randomizer's logic can finish a placement file |
| `core/` | What a slot is to PSModern without networking: IDs, slot data, the placement a slot turns into, the catalog fingerprint |
| `core/state.h`, `core/game.h` | The slot's state on disk (checks still to send, received items, names) and the game side: locations found, items delivered |
| `client/` | The first connection (`connection.h`), the link kept during play with its retries (`link.h`), the client library behind plain types (`network.h`); `psmodern_ap_connect` and `psmodern_ap_link_check` |
| `app/` | The start screen's ARCHIPELAGO entry, and the frame driver's seed layer (`seed_layer.h`) |
| `tests/` | `psmodern_ap_client_tests` (CTest `ap_client`), `psmodern_ap_session_tests` (CTest `rom_us_ap_session`) |
| `tools/client_check.py` | End-to-end check: generates rooms, hosts them with Archipelago's server, connects every slot |
| `tools/link_check.py` | End-to-end check of play: two slots exchange an item, the server stops and comes back |
| `third_party/` | apclientpp and its header-only dependencies, pinned (see its README) |
| `apworld/psmodern/` | The Archipelago world (Python) |
| `tools/build_apworld.py` | Packs the world into `psmodern.apworld` |
| `examples/PSModern.yaml` | A player file for the generator |

## The world's data

`apworld/psmodern/data.py` and `apworld/psmodern/test/logic_cases.json` are
generated; regenerate both whenever the randomizer's catalog changes:

```sh
cmake --build build --target psmodern_ap_export psmodern_ap_check
build/ap/psmodern_ap_export <US Rev-A cartridge> ap/apworld/psmodern/data.py ap/apworld/psmodern/test/logic_cases.json
```

`data.py` holds numbers and the randomizer's own place names only; item names
are written by hand in `items.py`. Both cartridges give the same data.

IDs: locations are `0x50530000` plus the catalog's own ID; items are
`0x50530000` plus the game's item number, `+0x100` Progressive Companion,
`+0x101` Nothing, `+0x10000 + amount` meseta, `+0x20000 + amount` XP.

## The client

The game's start screen has an **ARCHIPELAGO** entry under RANDOMIZER: the
server (`archipelago.gg:38281`, `localhost:38281`, or with `ws://`/`wss://`),
the slot name and the password, typed or pasted with Ctrl+V. CONNECT
connects, checks the slot data against this build's catalog (the
fingerprint the apworld was exported with) and asks the server what sits at
each of the slot's locations. It then writes the slot's folder in the saves
folder, `archipelago/<seed name>-<slot>/`, and starts the game from it as a
randomizer seed starts from its folder:

- `placement.txt`: the randomizer's placement file, the slot's own items in
  place (Local Items) and nothing where another player's item is;
- `archipelago.txt`: the server and the slot;
- the slot's saves and `spoiler.txt`, as for a seed.

The last server and slot are remembered in `archipelago/last-connection.txt`.
Secure rooms (`wss://`, which archipelago.gg uses) need OpenSSL; the Windows
build copies MSYS2's OpenSSL and zlib DLLs and its CA bundle (`cacert.pem`)
beside `psmodern.exe`. MSYS2 packages: `mingw-w64-ucrt-x86_64-openssl` and
`mingw-w64-ucrt-x86_64-zlib`. `-DPSMODERN_ARCHIPELAGO=OFF` builds without the
client.

### During play

The connection stays open while the slot is played, and the game goes on the
same whether the server answers or not:

- **Checks.** Opening a chest, winning a fight reward, talking to a person
  (NPC checks), a companion's join, a story gift, a buried item and a shop
  purchase are found at the next exploration wait and sent at once. Another
  player's item gets a note, "Sent <item> to <player>".
- **Received items** arrive one per exploration wait, each with a note,
  "Received <item> from <player>": items into the bag, meseta into the purse,
  experience to the party (levels at once), a Progressive Companion as the
  ALLY item, which brings the next companion. A full bag keeps the item
  waiting, with the randomizer's "Bag full" note, until there is room.
- **Offline.** Everything is kept in the slot's `state.txt`, rewritten on
  every change: the checks not yet confirmed by the server, the whole
  received list, the names notes need. Checks found offline are sent when the
  server answers again, however many times the game was closed in between.
  The save counts how many received items it has been given (two bytes in its
  free tail, `C6D9`), so an older save, or a new game, is given the rest again.
  With Local Items, the slot's own contents behind stand-ins (a companion in
  a shop, meseta or experience at a fight or shop) are kept the same way: a
  list in `state.txt`, counted by the save at `C6DB`, so closing the game
  before one arrives, or loading an older save, never loses it. A state from
  builds before this list rebuilds it from the found locations, and the save
  (which counts none yet) is given each once more.
- **Reconnecting.** When the connection drops, or the server cannot be
  reached, the game tries again every 5 seconds, and every 30 seconds after
  three failures in a row, with a note each time this changes. Another room
  on the server, or a refused slot (wrong password), stops the link for the
  session, with a note; the game plays on offline.
- **Play offline.** The ARCHIPELAGO screen offers PLAY OFFLINE (LAST SLOT)
  once a slot has been played: it starts the last slot from its folder
  without a server, and keeps trying to connect.
- **Goal.** The ending tells the server the slot is done.

**The stand-in.** Another player's item sits in the game as a stand-in item
(the unused 3Dh, M SYSTEM, which is also the randomizer's EXP placeholder),
named after what it stands for: "Alis found Hookshot". The game never adds it
to the bag; the location is found as any other and the item goes to its
owner. Its name follows the chest or fixed fight the game last took up
(`C2E1`), the shop the scene picks (`C2DB`) and the shop row chosen. The
Enhanced windows show the full name, every shop row its own; the Classic
windows (the cartridge's own name table) its first eight letters, uppercase,
and a shop with two stand-ins shows one name for both. A stand-in in a shop
keeps the row's original price and sells once; with Cheap Key Items it costs 1
meseta when the server marks its item as progression (the flags of the first
scout are saved in `state.txt` before the game starts). People and joins give nothing
for another player's item (the note names it).

Story gifts and buried items hold only the slot's own items (or those of an
item link group it is in, which count as its own: given in place, the
server's copy counted as given): the client finds them by the item they add,
after the gift's own check whether the party carries it (00:282E) has named
the spot, so a shared stand-in could not tell them apart. With Remote Items
they keep that item in place, and the server's copy is counted without being
given twice. Until a spot is sent, that check hears "not carried", so an item
the party already carries is given there once (and its location sent); after
that the spot asks as in the cartridge. Dr. Mad's reward is the fight's (01:4A30 puts its done flag, `$C518`, in
`$C2E1`): the client finds it by that flag, like a chest, and keeps a stand-in
out of the bag. Tajim also refuses when Noah wears
the item he gives (01:5438, before the bag is checked, since an equipped item
is not in it); until his spot is sent, the client lets that check go on to
the bag's, so the duel and the gift come all the same.

**Item colours.** An item's name is shown in the colour of its importance, as
the server flags it: progression gold, useful blue, filler grey, trap red
(maintainer decision, 2026-12-27; `src/app/retro_font.h`). This holds for the slot's own items and other
players' alike: in the notes ("Sent …", "Received …", "Bag full …", hints)
in both window styles, and in the Enhanced windows in the message that names
an item (what a chest, a fight, a person or a shop gives) and in every shop
row that is a check. The Classic windows do **not** colour item names: their
text is the cartridge's own tiles, left untouched. The flags are kept in
`state.txt` with the scouted locations and the received items; a name whose
flags the server has not sent (yet) keeps the window's own colour. A shop row
that is not a location stays plain too: Flash is never shuffled (light stays
on sale wherever it was) and the secret at Scion's Second-Hand Shop is a gift,
so neither has flags. Every connection scouts all of the slot's locations,
checked ones included, so a check's colour returns at the next connection.

**Where the player is.** For trackers, the client keeps the server's data
storage key `psmodern_place_<team>_<slot>` set to where the party is:
`dungeon:<floor>:<cell>` (the floor number at `$C30D` and the cell the party
arrived at on it, from `$C30C`; the cell tells apart dungeons that share a
floor) while in a dungeon, or
`map:<area>:<location>` (`$C308`, `$C309`) on a world map, in a town or on a
road. Areas 0, 1 and 2 are Palma, Motavia and Dezoris; 4 to 10 are the towns'
areas. A battle, a scene or a menu leaves the last place. It is written when
it changes and again after each connection; a tracker subscribes with
SetNotify.

## Item delivery

The **Item Delivery** option decides where the slot's own items come from.
With **Local Items** (the default) they sit in their chests, gifts and shops
as in the randomizer, and only other players' items are stand-ins. With
**Remote Items** every location of the slot is a stand-in and its item, the
slot's own included, comes from the server; gifts and buried items keep the
slot's own items in place. The
client reads the choice from slot data (`item_delivery`: 0 local, 1 remote):
the first connection connects with `items_handling` `0b101` and widens it to
`0b111` for Remote Items; during play the link connects with the right one.
With Remote Items the randomizer's item restrictions (experience only in
chests, and so on) are lifted where the server hands the item over.

## Testing the world

With an Archipelago source checkout and its requirements installed, link or
copy `apworld/psmodern` into its `worlds/` folder, then from that checkout:

```sh
PSMODERN_AP_CHECK=<build>/ap/psmodern_ap_check PSMODERN_ROM_US=<US cartridge> \
  python -m pytest worlds/psmodern/test
```

- `test_logic.py` checks every rule against the randomizer's own logic on 400
  random item sets (both values of cheap key items), and runs Archipelago's
  generic world tests for several option sets.
- `test_beatable.py` fills solo slots with Archipelago's fill, writes each as
  the randomizer's placement file and has `psmodern_ap_check` confirm the
  randomizer's logic can finish it (skipped without the two variables).

The client's own tests run in CTest (`ap_client`; it also fails when
`data.py` was not exported from this build's catalog). The end-to-end check
needs an Archipelago checkout with the apworld installed, run with its Python:

```sh
python ap/tools/client_check.py <archipelago> <build>/ap/psmodern_ap_connect \
  <build>/ap/psmodern_ap_check <US cartridge>
```

It generates six rooms (solo with Local Items, solo with Remote Items, solo
defaults, two and three players, two players linking every item), connects every slot, compares each
`placement.txt` with what the generator placed and checks that the
randomizer's patch takes it (the game can start it); solo Local Items slots
must also be beatable by the randomizer's logic.

The play check works the same way:

```sh
python ap/tools/link_check.py <archipelago> <build>/ap/psmodern_ap_link_check <US cartridge>
```

Two slots connect; one finds a location holding the other's item, which
arrives; the server stops, and the first slot notes the loss, finds a
location offline, retries every 5 then every 30 seconds, is closed and opened
again, and sends that location once the server is back.

## Status

1. Export tool and apworld: done.
2. Client connects and builds the slot's `placement.txt`: done.
3. Sending checks, and 4. receiving items: done (offline queue, reconnects, notes).
5. Other players' items: the stand-in, named after the item, at chests,
   money chests, fight rewards and shop slots; people and joins give nothing.
   Hints: done.
6. Gifts and buried items holding other players' items (they need a way to
   tell the events apart). 7. DeathLink, messages. 8. Android.
