# SPDX-License-Identifier: GPL-3.0-or-later
# The world's rules against the randomizer's own logic: logic_cases.json (from
# psmodern_ap_export) holds random item sets with the locations the
# randomizer lets the party use with each, for both values of cheap key items.
import json
import os

from BaseClasses import CollectionState, ItemClassification
from test.bases import WorldTestBase

from .. import data, items, locations, rules

with open(os.path.join(os.path.dirname(__file__), "logic_cases.json")) as cases:
    CASES = json.load(cases)


class EverythingOn(WorldTestBase):
    game = items.GAME
    options = {"shop_stock": True, "money_chests": True, "progressive_companions": True,
               "npc_checks": True, "cheap_key_items": False, "empty_chests": "shuffled", "xp_items": True}
    cheap = False

    def state_with(self, have: list[int]) -> CollectionState:
        state = CollectionState(self.multiworld)
        companions = 0
        for number in have:
            if number == rules.SECOND_POT:
                continue
            if rules.COMPANION_1 <= number <= rules.COMPANION_3:
                companions = max(companions, number - rules.COMPANION_1 + 1)
                continue
            if number in items.ITEM_NAMES:
                state.collect(self.world.create_item(items.ITEM_NAMES[number]), prevent_sweep=True)
        if rules.SECOND_POT in have:
            state.collect(self.world.create_item(items.ITEM_NAMES[rules.POT]), prevent_sweep=True)
        for _ in range(companions):
            state.collect(self.world.create_item(items.PROGRESSIVE_COMPANION), prevent_sweep=True)
        return state

    def test_rules_match_the_randomizer(self) -> None:
        by_id = {}
        for location in self.multiworld.get_locations(self.player):
            if location.address is not None:
                by_id[location.address - items.BASE_ID] = location
        checked = 0
        for case in CASES:
            if case["cheap"] != self.cheap:
                continue
            state = self.state_with(case["have"])
            usable = set(case["usable"])
            for number, location in by_id.items():
                self.assertEqual(location.access_rule(state), number in usable,
                                 f"{location.name} with {case['have']}")
                checked += 1
            self.assertEqual(self.multiworld.completion_condition[self.player](state), case["goal"])
        self.assertGreater(checked, 0)


class EverythingOnCheapKeys(EverythingOn):
    options = dict(EverythingOn.options, cheap_key_items=True)
    cheap = True


class Defaults(WorldTestBase):
    game = items.GAME


class CompanionsOff(WorldTestBase):
    game = items.GAME
    options = {"progressive_companions": False, "npc_checks": True, "xp_items": True, "empty_chests": "filled"}


class XPMax(WorldTestBase):
    game = items.GAME
    options = {"xp_items": "max", "empty_chests": "filled"}

    def test_bundles_past_the_ceiling(self) -> None:
        bundles = [int(item.name.split()[0]) for item in self.multiworld.itempool
                   if item.player == self.player and item.name.endswith(" XP")]
        self.assertEqual(len(bundles), 23)
        self.assertEqual(sum(bundles), 65900)
        self.assertGreaterEqual(sum(bundles), 65535)


class XPStandard(WorldTestBase):
    game = items.GAME
    options = {"xp_items": True}

    def test_bundles(self) -> None:
        bundles = [int(item.name.split()[0]) for item in self.multiworld.itempool
                   if item.player == self.player and item.name.endswith(" XP")]
        self.assertEqual((len(bundles), sum(bundles)), (19, 25900))


class RemoteItems(WorldTestBase):
    game = items.GAME
    options = {"item_delivery": "remote_items", "progressive_companions": True, "xp_items": True,
               "money_chests": True, "empty_chests": "shuffled"}

    def test_stand_ins_and_kept_locations(self) -> None:
        from ..placement import placement_text
        from Fill import distribute_items_restrictive
        distribute_items_restrictive(self.multiworld)
        kinds = {entry.id: entry.kind for entry in locations.ENTRIES}
        game = [line.split() for line in placement_text(self.world, 3).splitlines() if line.startswith("location ")]
        shuffled = [words for words in game if words[5] == "1"]
        self.assertTrue(shuffled)
        kept = [words for words in shuffled if kinds[int(words[1])] in locations.KEPT_IN_PLACE]
        self.assertTrue(kept)
        self.assertTrue(all(words[2:5] != ["0", "0", "0"] for words in kept))
        stand_in = [str(locations.STAND_IN), "0", "0"]
        self.assertTrue(all(words[2:5] == (["0", "0", "0"] if kinds[int(words[1])] in ("npc", "join") else stand_in)
                            and len(words) == 6
                            for words in shuffled if kinds[int(words[1])] not in locations.KEPT_IN_PLACE))
        check = [line.split() for line in placement_text(self.world, 3, own_items=True).splitlines()
                 if line.startswith("location ")]
        self.assertTrue(any(words[5] == "1" and words[2:5] != ["0", "0", "0"] for words in check))
        self.assertEqual(self.world.fill_slot_data()["item_delivery"], 1)


class KeptInPlaceOwnItems(WorldTestBase):
    """Gifts and buried items only take the slot's own items."""
    game = items.GAME
    options = {"progressive_companions": True}

    def test_rule(self) -> None:
        from BaseClasses import Item

        class OtherItem(Item):
            game = "Other"
        foreign = OtherItem("Foreign", ItemClassification.progression, 1, self.player + 1)
        for location in self.multiworld.get_locations(self.player):
            if location.address is None:
                continue
            entry = next(e for e in locations.ENTRIES if items.BASE_ID + e.id == location.address)
            self.assertEqual(location.item_rule(foreign), entry.kind not in locations.KEPT_IN_PLACE, location.name)


class ShopsOff(WorldTestBase):
    game = items.GAME
    options = {"shop_stock": False, "money_chests": True, "progressive_companions": True}


class TrackerRebuild(WorldTestBase):
    """Universal Tracker rebuilds the world from slot data with default options:
    the rebuilt world must have the same locations and rules."""
    game = items.GAME
    options = {"item_delivery": "remote_items", "progressive_companions": True, "npc_checks": True,
               "money_chests": True, "cheap_key_items": True, "empty_chests": "filled", "xp_items": True,
               "shop_stock": False}

    def test_slot_data_rebuilds_the_same_world(self) -> None:
        from argparse import Namespace
        from BaseClasses import MultiWorld
        from worlds import AutoWorld
        from worlds.AutoWorld import call_all
        from test.general import gen_steps
        slot = dict(self.world.fill_slot_data())
        rebuilt = MultiWorld(1)
        rebuilt.game[1] = self.game
        rebuilt.player_name = {1: "Tracker"}
        rebuilt.set_seed(1)
        rebuilt.re_gen_passthrough = {self.game: self.world.interpret_slot_data(slot)}
        args = Namespace()
        for name, option in AutoWorld.AutoWorldRegister.world_types[self.game].options_dataclass.type_hints.items():
            setattr(args, name, {1: option.from_any(option.default)})
        rebuilt.set_options(args)
        rebuilt.state = CollectionState(rebuilt)
        for step in gen_steps:
            call_all(rebuilt, step)
        original = {l.name: l.address for l in self.multiworld.get_locations(self.player)}
        again = {l.name: l.address for l in rebuilt.get_locations(1)}
        self.assertEqual(original, again)
        for name in self.world.SLOT_OPTIONS:
            self.assertEqual(getattr(rebuilt.worlds[1].options, name).value, getattr(self.world.options, name).value)


class ItemLinks(WorldTestBase):
    """Two slots linking every item (Archipelago's own item link test, for this world): the
    locations that hold only the slot's own items take the group's items too."""
    game = items.GAME

    def test_link_fill(self) -> None:
        from argparse import Namespace
        from BaseClasses import MultiWorld
        from Options import ItemLinks as LinkOption
        from worlds import AutoWorld
        from worlds.AutoWorld import call_all
        from Fill import distribute_items_restrictive
        world = AutoWorld.AutoWorldRegister.world_types[self.game]
        for replace in (True, False):
            for seed in range(3):
                mw = MultiWorld(2)
                mw.game = {1: self.game, 2: self.game}
                mw.player_name = {1: "Linker 1", 2: "Linker 2"}
                mw.set_seed(seed)
                group = [{"name": "Link", "item_pool": ["Everything"], "link_replacement": replace,
                          "replacement_item": None}]
                args = Namespace()
                for name, option in world.options_dataclass.type_hints.items():
                    setattr(args, name, {1: option.from_any(option.default), 2: option.from_any(option.default)})
                setattr(args, "item_links", {1: LinkOption.from_any(group), 2: LinkOption.from_any(group)})
                mw.set_options(args)
                mw.set_item_links()
                mw.state = CollectionState(mw)
                for step in ("generate_early", "create_regions", "create_items", "set_rules", "connect_entrances",
                             "generate_basic"):
                    call_all(mw, step)
                mw.link_items()
                mw._all_state = None
                call_all(mw, "pre_fill")
                distribute_items_restrictive(mw)
                call_all(mw, "post_fill")
                self.assertTrue(mw.can_beat_game(CollectionState(mw)))
                self.assertEqual(mw.worlds[1].fill_slot_data()["link_groups"], [3])


class LandRoverNotOnPaseoSide(WorldTestBase):
    """Taking Luveno's ship before the Land Rover cuts Paseo's side off: the Land Rover never goes there."""
    game = items.GAME
    run_default_tests = False

    def test_never_on_paseo_side(self) -> None:
        from Fill import distribute_items_restrictive
        for seed in range(1, 9):
            for delivery in ("local_items", "remote_items"):
                self.options = {"item_delivery": delivery}
                self.world_setup(seed)
                distribute_items_restrictive(self.multiworld)
                for entry in locations.ENTRIES:
                    if not locations.paseo_side(entry):
                        continue
                    name = locations.full_name(entry)
                    if name not in self.world.location_name_to_id:
                        continue
                    try:
                        location = self.multiworld.get_location(name, self.player)
                    except KeyError:
                        continue
                    self.assertFalse(location.item and location.item.name == "Land Rover"
                                     and location.item.player == self.player, f"seed {seed}: {name}")
