# SPDX-License-Identifier: GPL-3.0-or-later
# Items: the game's items under readable names (written here, not read from
# a cartridge), plus Progressive Companion, meseta and experience bundles and
# an empty chest's nothing.
from __future__ import annotations

from BaseClasses import Item, ItemClassification

from . import data

GAME = "Phantasy Star (PSModern)"
BASE_ID = 0x50530000            # "PS" in the high half; every ID stays below 2^31

# The game's item numbers (01h-40h). M SYSTEM (3Dh), ZILLION (3Fh) and
# SECRETS (40h) never enter the pool.
ITEM_NAMES = {
    0x01: "Wood Cane", 0x02: "Short Sword", 0x03: "Iron Sword", 0x04: "Wand",
    0x05: "Iron Fang", 0x06: "Iron Axe", 0x07: "Titanium Sword", 0x08: "Ceramic Sword",
    0x09: "Needle Gun", 0x0A: "Silver Fang", 0x0B: "Heat Gun", 0x0C: "Light Saber",
    0x0D: "Laser Gun", 0x0E: "Laconian Sword", 0x0F: "Laconian Axe",
    0x10: "Leather Armor", 0x11: "White Mantle", 0x12: "Light Suit", 0x13: "Iron Armor",
    0x14: "Thick Fur", 0x15: "Zirconian Armor", 0x16: "Diamond Armor", 0x17: "Laconian Armor",
    0x18: "Frad Mantle", 0x19: "Leather Shield", 0x1A: "Bronze Shield", 0x1B: "Iron Shield",
    0x1C: "Ceramic Shield", 0x1D: "Glove", 0x1E: "Laser Shield", 0x1F: "Mirror Shield",
    0x20: "Laconian Shield", 0x21: "Land Rover", 0x22: "Hovercraft", 0x23: "Ice Digger",
    0x24: "Cola", 0x25: "Burger", 0x26: "Flute", 0x27: "Flash", 0x28: "Escaper", 0x29: "Transer",
    0x2A: "Magic Hat", 0x2B: "Alsulin", 0x2C: "Polymaterial", 0x2D: "Dungeon Key", 0x2E: "Sphere",
    0x2F: "Eclipse Torch", 0x30: "Aeroprism", 0x31: "Laerma Nuts", 0x32: "Hapsby", 0x33: "Road Pass",
    0x34: "Passport", 0x35: "Compass", 0x36: "Shortcake", 0x37: "Governor's Letter",
    0x38: "Laconian Pot", 0x39: "Magic Lamp", 0x3A: "Amber Eye", 0x3B: "Gas Shield",
    0x3C: "Crystal", 0x3E: "Miracle Key",
}
PROGRESSIVE_COMPANION = "Progressive Companion"
NOTHING = "Nothing"
EVERYDAY = (0x24, 0x25, 0x27, 0x28, 0x29)            # Cola, Burger, Flash, Escaper, Transer
XP_BUNDLES = ((10000, 1), (5000, 2), (1000, 3), (500, 5), (50, 8))
# XP as Item set to Max: these besides, past the experience ceiling (65,535).
XP_MAX_EXTRA = ((10000, 4),)

MONEY_AMOUNTS = sorted({entry[5] for entry in data.LOCATIONS if entry[5]})


def money_name(amount: int) -> str:
    return f"{amount} Meseta"


def xp_name(amount: int) -> str:
    return f"{amount} XP"


ITEM_NAME_TO_ID: dict[str, int] = {name: BASE_ID + number for number, name in ITEM_NAMES.items()}
ITEM_NAME_TO_ID[PROGRESSIVE_COMPANION] = BASE_ID + 0x100
ITEM_NAME_TO_ID[NOTHING] = BASE_ID + 0x101
ITEM_NAME_TO_ID.update({money_name(a): BASE_ID + 0x10000 + a for a in MONEY_AMOUNTS})
ITEM_NAME_TO_ID.update({xp_name(a): BASE_ID + 0x20000 + a for a, _ in XP_BUNDLES})

PROGRESSION = {ITEM_NAMES[n] for n in data.PROGRESSION if n in ITEM_NAMES} | {PROGRESSIVE_COMPANION}
EQUIPMENT = {ITEM_NAMES[n] for n in range(0x01, 0x24)}


class PSModernItem(Item):
    game = GAME


def classification(name: str) -> ItemClassification:
    if name in PROGRESSION:
        return ItemClassification.progression
    if name in EQUIPMENT or name in (xp_name(10000), xp_name(5000)):
        return ItemClassification.useful
    return ItemClassification.filler


def name_of(item: int, money: int, companion: bool, xp: int) -> str:
    if companion:
        return PROGRESSIVE_COMPANION
    if xp:
        return xp_name(xp)
    if item:
        return ITEM_NAMES.get(item, f"item {item:02X}h")   # SECRETS (40h) only stays in its own fixed slot
    if money:
        return money_name(money)
    return NOTHING
