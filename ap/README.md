# PSModern Archipelago

Archipelago multiworld support for PSModern's Phantasy Star, built on the
randomizer (`src/rando/`) without changing it.

## Layout

| Path | What it is |
| --- | --- |
| `export/ap_export.cpp` | `psmodern_ap_export`: writes the apworld's `data.py` (and the logic test cases) from the randomizer's catalog |
| `export/ap_check.cpp` | `psmodern_ap_check`: says whether the randomizer's logic can finish a placement file |
| `core/` | What a slot is to PSModern without networking: IDs, slot data, the placement a slot turns into, the catalog fingerprint |
| `client/` | The connection to a server (`connection.h`), the client library behind plain types (`network.h`), and `psmodern_ap_connect`, which connects and writes a slot's folder without playing |
| `app/` | The start screen's ARCHIPELAGO entry |
| `tests/` | `psmodern_ap_client_tests` (CTest `ap_client`) |
| `tools/client_check.py` | End-to-end check: generates rooms, hosts them with Archipelago's server, connects every slot |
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

The client does not play the room yet: checks are not sent and received
items do not arrive (steps 3 and 4), and another player's item is an empty
location for now (step 5).

## Item delivery

The **Item Delivery** option decides where the slot's own items come from.
With **Local Items** (the default) they sit in their chests, gifts and shops
as in the randomizer, and only other players' items are stand-ins. With
**Remote Items** every location of the slot is a stand-in and every item,
the slot's own included, comes from the server. The client reads the choice
from slot data (`item_delivery`: 0 local, 1 remote): it connects with
`items_handling` `0b101` and widens it to `0b111` for Remote Items. With Remote Items
the randomizer's item restrictions (experience only in chests, and so on) are
lifted, since the client hands over everything itself.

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

It generates four rooms (solo with Local Items, solo with Remote Items, solo
defaults, two players), connects every slot and compares each `placement.txt`
with what the generator placed; solo Local Items slots must also be beatable
by the randomizer's logic.

## Status

1. Export tool and apworld: done.
2. Client connects and builds the slot's `placement.txt`: done.
3. Sending checks. 4. Receiving items. 5. Other players' items. 6. Shops.
7. Hints, DeathLink, messages. 8. Android.
