# SPDX-License-Identifier: GPL-3.0-or-later
# A slot written as the randomizer's own placement file (psmodern-placement 1,
# rando/generator.cpp write_placement), so PSModern's randomizer can read it
# as it reads a seed's. Another player's item at one of this slot's locations
# is the stand-in here (locations.STAND_IN; people and joins: nothing, the
# session gives their item). With Remote Items every location of the slot is
# one too except the gifts and buried items, which keep their own item
# (locations.KEPT_IN_PLACE), unless the file is for the logic check
# (own_items=True), which needs the slot's own contents.
from __future__ import annotations

from . import items, locations


def settings_text(seed: int, options) -> str:
    """rando::Settings::text() for these options."""
    stock = bool(options.shop_stock)
    money = bool(options.money_chests)
    companions = bool(options.progressive_companions)
    npc = bool(options.npc_checks)
    cheap = bool(options.cheap_key_items)
    empty = options.empty_chests.current_key
    xp = bool(options.xp_items)
    text = f"{seed}-{'stock' if stock else 'off'}-{int(money)}"
    any_empty = empty != "vanilla"
    if companions or npc or cheap or any_empty:
        text += f"-{int(companions)}-{int(npc)}"
    if cheap or any_empty:
        text += f"-{int(cheap)}"
    if xp:
        if not (companions or npc or cheap or any_empty):
            text += "-0-0"
        if not (cheap or any_empty):
            text += "-0"
        return text + f"-{empty}-" + ("xpmax" if options.xp_items == options.xp_items.option_max else "xp")
    if any_empty:
        text += f"-{empty}"
    return text


def content_of(item) -> tuple[int, int, int, int]:
    """(item, money, companion, xp) for one of this game's items."""
    name = item.name
    if name == items.PROGRESSIVE_COMPANION:
        return 0, 0, 1, 0
    if name.endswith(" XP"):
        return 0, 0, 0, int(name.split()[0])
    if name.endswith(" Meseta"):
        return 0, int(name.split()[0]), 0, 0
    if name == items.NOTHING:
        return 0, 0, 0, 0
    number = items.ITEM_NAME_TO_ID[name] - items.BASE_ID
    return number, 0, 0, 0


def placement_text(world, seed: int, own_items: bool = False) -> str:
    lines = ["psmodern-placement 1", f"settings {settings_text(seed, world.options)}", "seeded 1"]
    placed = {location.address - items.BASE_ID: location.item
              for location in world.multiworld.get_locations(world.player) if location.address is not None}
    for entry in locations.ENTRIES:
        if entry.id in placed:
            item = placed[entry.id]
            own = item is not None and world.own(item)
            if world.options.item_delivery == world.options.item_delivery.option_remote_items and not own_items \
                    and entry.kind not in locations.KEPT_IN_PLACE:
                own = False
            content = content_of(item) if own else None
            if content is None or not locations.native(content, entry.kind):
                content = (0, 0, 0, 0) if entry.kind in ("npc", "join") else (locations.STAND_IN, 0, 0, 0)
            shuffled = 1
        else:
            content = (entry.item, entry.money, int(entry.companion), 0)
            shuffled = 0
        line = f"location {entry.id} {content[0]} {content[1]} {content[2]} {shuffled}"
        if content[3]:
            line += f" {content[3]}"
        lines.append(line)
    return "\n".join(lines) + "\n"
