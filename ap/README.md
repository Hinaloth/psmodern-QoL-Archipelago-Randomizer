# PSModern Archipelago

Archipelago multiworld support for PSModern's Phantasy Star, built on the
randomizer (`src/rando/`) without changing it.

## Layout

| Path | What it is |
| --- | --- |
| `export/ap_export.cpp` | `psmodern_ap_export`: writes the apworld's `data.py` (and the logic test cases) from the randomizer's catalog |
| `export/ap_check.cpp` | `psmodern_ap_check`: says whether the randomizer's logic can finish a placement file |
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

## Item delivery

The **Item Delivery** option decides where the slot's own items come from.
With **Local Items** (the default) they sit in their chests, gifts and shops
as in the randomizer, and only other players' items are stand-ins. With
**Remote Items** every location of the slot is a stand-in and every item,
the slot's own included, comes from the server. The client reads the choice
from slot data (`item_delivery`: 0 local, 1 remote) and connects with the
matching `items_handling` (`0b101` local, `0b111` remote). With Remote Items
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

## Status

1. Export tool and apworld: done.
2. Client connects and builds the slot's `placement.txt`: next.
3. Sending checks. 4. Receiving items. 5. Other players' items. 6. Shops.
7. Hints, DeathLink, messages. 8. Android.
