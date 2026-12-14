# SPDX-License-Identifier: GPL-3.0-or-later
# The hints a slot's people tell (NPC checks): chosen at generation and sent
# in the slot data, where one of the slot's progression items went.
from test.bases import WorldTestBase

from .. import data, items


class Hints(WorldTestBase):
    game = items.GAME
    run_default_tests = False

    def hints_of(self, options: dict, seed: int) -> list[list[int]]:
        self.options = options
        self.world_setup(seed)
        from Fill import distribute_items_restrictive
        distribute_items_restrictive(self.multiworld)
        return self.world.fill_slot_data().get("hints", [])

    def test_each_person_names_one_progression_item(self) -> None:
        for seed in range(1, 6):
            hints = self.hints_of({"npc_checks": True}, seed)
            self.assertEqual([h[0] for h in hints], [items.BASE_ID + p for p in data.HINT_PEOPLE])
            self.assertEqual(len({(h[1], h[2]) for h in hints}), len(hints), "each target is named once")
            for person, player, address, code in hints:
                location = self.multiworld.get_location(
                    self.multiworld.worlds[player].location_id_to_name[address], player)
                self.assertEqual(location.item.player, self.player)
                self.assertEqual(location.item.code, code)
                self.assertTrue(location.item.advancement)
                self.assertNotEqual((player, address), (self.player, person))

    def test_no_hints_without_people(self) -> None:
        self.assertEqual(self.hints_of({"npc_checks": False}, 1), [])
