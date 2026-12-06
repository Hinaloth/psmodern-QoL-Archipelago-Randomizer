# SPDX-License-Identifier: GPL-3.0-or-later
# Locations: the randomizer catalog's, with its IDs. A location the options
# leave out keeps its original content; when that content matters to the logic
# (a key item, a companion's join) it becomes an event with that content
# locked in, as the randomizer's logic counts it.
from __future__ import annotations

from typing import NamedTuple

from BaseClasses import Location

from . import data
from .items import BASE_ID, GAME


class Entry(NamedTuple):
    id: int
    region: str
    name: str
    kind: str
    item: int
    money: int
    companion: bool
    empty_chest: bool
    has_record: bool
    missable: bool
    fixed: bool
    requirement: list


ENTRIES = [Entry(*row) for row in data.LOCATIONS]


def full_name(entry: Entry) -> str:
    return f"{entry.region}, {entry.name}"


LOCATION_NAME_TO_ID: dict[str, int] = {full_name(e): BASE_ID + e.id for e in ENTRIES}
assert len(LOCATION_NAME_TO_ID) == len(ENTRIES), "location names must be unique"


class PSModernLocation(Location):
    game = GAME


def active(entry: Entry, options) -> bool:
    """Whether the options make this location a check (rando/generator.cpp, active())."""
    if entry.empty_chest:
        return options.empty_chests != options.empty_chests.option_vanilla
    if entry.kind in ("item_chest", "fight_reward", "gift", "search"):
        return True
    if entry.kind == "money_chest":
        return bool(options.money_chests)
    if entry.kind == "shop_slot":
        return bool(options.shop_stock) and not entry.fixed
    if entry.kind == "npc":
        return bool(options.npc_checks)
    if entry.kind == "join":
        return bool(options.progressive_companions)
    return False


# Kinds of location that hold only the slot's own items, kept in place even
# with Remote Items: the randomizer's patch writes an item number there (no
# stand-in of nothing), and the game recognises gifts, buried items and sales
# by the item they add (ap/core/slot.h, kept_in_place()).
KEPT_IN_PLACE = ("fight_reward", "gift", "search", "shop_slot")
