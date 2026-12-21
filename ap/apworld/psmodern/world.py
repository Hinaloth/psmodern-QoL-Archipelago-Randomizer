# SPDX-License-Identifier: GPL-3.0-or-later
"""Phantasy Star (Sega Master System, 1987), as played in PSModern.

The world's locations, items and rules come from PSModern's randomizer catalog
(data.py, written by psmodern_ap_export), so the multiworld and the game agree
on every location and requirement."""
from __future__ import annotations

from collections.abc import Mapping
from typing import Any

from BaseClasses import ItemClassification, LocationProgressType, Region, Tutorial
from Fill import fill_restrictive
from worlds.AutoWorld import WebWorld, World

from . import data, items, locations, rules
from .options import PSModernOptions


class PSModernWeb(WebWorld):
    game = items.GAME
    tutorials = [Tutorial(
        "Multiworld Setup Guide",
        "A guide to setting up Phantasy Star (PSModern) for Archipelago: the game, the apworld, "
        "the options file and connecting.",
        "English",
        "setup_en.md",
        "setup/en",
        ["Hinaloth"],
    )]


class PSModernWorld(World):
    """Phantasy Star for the Master System, played through PSModern with the player's own cartridge."""

    game = items.GAME
    web = PSModernWeb()
    options_dataclass = PSModernOptions
    options: PSModernOptions
    item_name_to_id = items.ITEM_NAME_TO_ID
    location_name_to_id = locations.LOCATION_NAME_TO_ID
    origin_region_name = "Menu"
    # Universal Tracker can rebuild this world from slot data alone.
    ut_can_gen_without_yaml = True

    def generate_early(self) -> None:
        # Universal Tracker passes the slot data back: the options come from it.
        passthrough = getattr(self.multiworld, "re_gen_passthrough", {})
        if self.game in passthrough:
            slot = passthrough[self.game]
            for name in self.SLOT_OPTIONS:
                if name in slot:
                    getattr(self.options, name).value = slot[name]

    @staticmethod
    def interpret_slot_data(slot_data: dict[str, Any]) -> dict[str, Any]:
        return slot_data

    def create_item(self, name: str) -> items.PSModernItem:
        return items.PSModernItem(name, items.classification(name), self.item_name_to_id[name], self.player)

    def get_filler_item_name(self) -> str:
        return items.ITEM_NAMES[self.random.choice(items.EVERYDAY)]

    def _active(self) -> list[locations.Entry]:
        return [e for e in locations.ENTRIES if locations.active(e, self.options)]

    def create_regions(self) -> None:
        menu = Region("Menu", self.player, self.multiworld)
        self.multiworld.regions.append(menu)
        party = 0 if self.options.cheap_key_items else 3
        for entry in locations.ENTRIES:
            shop_party = party if entry.kind == "shop_slot" else 0
            if locations.active(entry, self.options):
                location = locations.PSModernLocation(self.player, locations.full_name(entry),
                                                      self.location_name_to_id[locations.full_name(entry)], menu)
                if entry.missable:
                    location.progress_type = LocationProgressType.EXCLUDED
                if entry.kind in locations.KEPT_IN_PLACE:
                    # Story gifts and buried items hold only this slot's own
                    # items (locations.KEPT_IN_PLACE).
                    accepts, own = self._accepts(entry), self.own
                    location.item_rule = lambda item, accepts=accepts: own(item) and accepts(item)
                elif not self.options.item_delivery == self.options.item_delivery.option_remote_items:
                    location.item_rule = self._accepts(entry)
                if locations.paseo_side(entry):
                    # Never this slot's Land Rover (locations.paseo_side).
                    previous, own = location.item_rule, self.own
                    location.item_rule = lambda item, previous=previous: \
                        previous(item) and not (own(item) and item.name == "Land Rover")
            else:
                # Left as in the original game: it matters only when its content
                # is something the logic counts.
                content = items.name_of(entry.item, entry.money, entry.companion, 0)
                if content not in items.PROGRESSION:
                    continue
                location = locations.PSModernLocation(self.player, "Original: " + locations.full_name(entry), None, menu)
                location.place_locked_item(items.PSModernItem(content, ItemClassification.progression, None, self.player))
            location.access_rule = rules.make_rule(entry.requirement, self.player, shop_party)
            menu.locations.append(location)

    def _accepts(self, entry: locations.Entry):
        """What of this slot's own items a location can hold (rando/generator.cpp, accepts()).
        With Local Items: the randomizer gives a companion, meseta or experience only where it can.
        With Remote Items the client hands over everything, so anything goes anywhere, except at the
        locations that keep their own item in place (locations.KEPT_IN_PLACE). Another player's item
        goes anywhere else: the game shows the stand-in there, named after it."""
        chest = entry.kind in ("item_chest", "money_chest")
        delivered = entry.kind in ("npc", "join")

        def accepts(item) -> bool:
            if not self.own(item):
                return True
            name = item.name
            if name == items.PROGRESSIVE_COMPANION:
                return chest or entry.kind == "fight_reward" or delivered
            if name.endswith(" XP"):
                return chest and entry.has_record
            if name.endswith(" Meseta"):
                return chest or delivered
            if name == items.NOTHING:
                return entry.kind == "item_chest"
            return True
        return accepts

    def create_items(self) -> None:
        contents: list[tuple[int, int, bool, int]] = []
        for entry in self._active():
            content = (entry.item, entry.money, entry.companion, 0)
            if entry.empty_chest and self.options.empty_chests == self.options.empty_chests.option_filled:
                content = (self.random.choice((0x24, 0x24, 0x24, 0x25, 0x25, 0x25, 0x27, 0x27, 0x28, 0x29)), 0, False, 0)
            contents.append(content)
        # What the logic counts can be neither sold nor dropped in a seed, so a
        # spare copy (the Passport of Paseo's Second-Hand Shop) becomes a Burger;
        # the Laconian Pot keeps its two (rando/generator.cpp).
        once: set[int] = set()
        for k, (item, money, companion, xp) in enumerate(contents):
            if companion or not item or item not in data.PROGRESSION or item == 0x38:
                continue
            if item in once:
                contents[k] = (0x25, 0, False, 0)
            once.add(item)
        if self.options.xp_items:
            everyday = [k for k, (item, money, companion, _) in enumerate(contents)
                        if item in items.EVERYDAY or (not item and not companion and 0 < money <= 100)]
            self.random.shuffle(everyday)
            spare = iter(everyday)
            bundles = items.XP_BUNDLES
            if self.options.xp_items == self.options.xp_items.option_max:
                bundles += items.XP_MAX_EXTRA
            for amount, count in bundles:
                for _ in range(count):
                    k = next(spare, None)
                    if k is None:
                        contents.append((0, 0, False, amount))
                    else:
                        contents[k] = (0, 0, False, amount)
        # Every copy of a key item stays progression (the randomizer counts only
        # one), so that an item's classification never depends on which copy it
        # is: a tracker rebuilding the world by name agrees with the server.
        self.multiworld.itempool += [self.create_item(items.name_of(*content)) for content in contents]

    def pre_fill(self) -> None:
        # The companions open the shops (without cheap key items) and much of the
        # game, and with Local Items they fit only some locations: place them
        # first, in this slot, with every other item assumed found. Left to the
        # main fill they can run out of room (fuzzing found 1% of seeds).
        companions = [item for item in self.multiworld.itempool
                      if item.player == self.player and item.name == items.PROGRESSIVE_COMPANION]
        # A tracker rebuilding the world must not lock them anywhere: it would
        # then count them as found.
        if not companions or self.game in getattr(self.multiworld, "re_gen_passthrough", {}):
            return
        for item in companions:
            self.multiworld.itempool.remove(item)
        state = self.multiworld.get_all_state(False)
        spots = [location for location in self.multiworld.get_unfilled_locations(self.player)
                 if location.progress_type != LocationProgressType.EXCLUDED]
        self.random.shuffle(spots)
        fill_restrictive(self.multiworld, state, spots, companions, single_player_placement=True, lock=True,
                         allow_excluded=False, name="Phantasy Star companions")

    def set_rules(self) -> None:
        self.multiworld.completion_condition[self.player] = rules.make_rule(data.GOAL, self.player)

    SLOT_OPTIONS = ("item_delivery", "shop_stock", "money_chests", "progressive_companions", "npc_checks",
                    "cheap_key_items", "empty_chests", "xp_items")

    def link_groups(self) -> list[int]:
        """The item link groups this slot is in (their slot numbers)."""
        return sorted(group for group, data in self.multiworld.groups.items() if self.player in data["players"])

    def own(self, item) -> bool:
        """Whether an item is this slot's to place in its own game: its own, or one of an item link
        group it is in (the game gives it in place, and the client counts the server's copy as given)."""
        if item.game != items.GAME:
            return False
        return item.player == self.player or item.player in self.link_groups()

    def fill_slot_data(self) -> Mapping[str, Any]:
        slot = self.options.as_dict(*self.SLOT_OPTIONS)
        slot["link_groups"] = self.link_groups()
        slot["format"] = data.FORMAT
        slot["catalog"] = data.FINGERPRINT
        if self.options.npc_checks:
            slot["hints"] = self.hints()
        return slot

    def hints(self) -> list[list[int]]:
        """What each hint person tells, as the randomizer's hints: where one of this slot's progression
        items went (in any world), never the person's own location, each item named once.
        Entries: [person location ID, player, location ID, item ID]."""
        targets = sorted(
            (loc for loc in self.multiworld.get_locations()
             if loc.address is not None and loc.item is not None and loc.item.player == self.player
             and loc.item.code is not None and loc.item.advancement),
            key=lambda loc: (loc.player, loc.address))
        self.random.shuffle(targets)
        hints = []
        for person in data.HINT_PEOPLE:
            person_id = items.BASE_ID + person
            for target in targets:
                if target.player == self.player and target.address == person_id:
                    continue
                hints.append([person_id, target.player, target.address, target.item.code])
                targets.remove(target)
                break
        return hints
