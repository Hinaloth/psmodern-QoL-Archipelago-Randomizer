# SPDX-License-Identifier: GPL-3.0-or-later
# Solo slots filled by Archipelago, written as the randomizer's placement file
# and handed to psmodern_ap_check: the randomizer's own logic must be able to
# finish every one. Skipped unless PSMODERN_AP_CHECK (the checker) and
# PSMODERN_ROM_US (a US Rev-A cartridge) are set.
import os
import subprocess
import tempfile
import unittest

from test.bases import WorldTestBase

from .. import items
from ..placement import placement_text

CHECKER = os.environ.get("PSMODERN_AP_CHECK")
ROM = os.environ.get("PSMODERN_ROM_US")


@unittest.skipUnless(CHECKER and ROM, "needs PSMODERN_AP_CHECK and PSMODERN_ROM_US")
class BeatableByTheRandomizer(WorldTestBase):
    game = items.GAME
    run_default_tests = False

    def check(self, options: dict, seeds: range) -> None:
        for seed in seeds:
            self.options = options
            self.world_setup(seed)
            from Fill import distribute_items_restrictive
            distribute_items_restrictive(self.multiworld)
            with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as out:
                out.write(placement_text(self.world, seed, own_items=True))
                path = out.name
            try:
                result = subprocess.run([CHECKER, ROM, path], capture_output=True, text=True)
            finally:
                os.unlink(path)
            self.assertEqual(result.returncode, 0, f"seed {seed}, {options}: {result.stdout}{result.stderr}")

    def test_the_check_can_fail(self) -> None:
        # Every shuffled location emptied: the randomizer must refuse it, so a
        # passing check above means something.
        self.options = {}
        self.world_setup(1)
        from Fill import distribute_items_restrictive
        distribute_items_restrictive(self.multiworld)
        text = "\n".join(line if not line.startswith("location ") or line.split()[5] == "0"
                          else " ".join(line.split()[:2] + ["0", "0", "0", "1"])
                          for line in placement_text(self.world, 1).splitlines()) + "\n"
        with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as out:
            out.write(text)
            path = out.name
        try:
            result = subprocess.run([CHECKER, ROM, path], capture_output=True, text=True)
        finally:
            os.unlink(path)
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)

    def test_defaults(self) -> None:
        self.check({}, range(1, 6))

    def test_everything(self) -> None:
        self.check({"shop_stock": True, "money_chests": True, "progressive_companions": True, "npc_checks": True,
                    "cheap_key_items": False, "empty_chests": "shuffled", "xp_items": True}, range(10, 15))

    def test_everything_cheap(self) -> None:
        self.check({"shop_stock": True, "money_chests": True, "progressive_companions": True, "npc_checks": True,
                    "cheap_key_items": True, "empty_chests": "filled", "xp_items": True}, range(20, 25))

    def test_remote_items(self) -> None:
        self.check({"item_delivery": "remote_items", "money_chests": True, "progressive_companions": True,
                    "npc_checks": True, "empty_chests": "shuffled", "xp_items": "max"}, range(40, 45))

    def test_shops_off(self) -> None:
        self.check({"shop_stock": False, "progressive_companions": True}, range(30, 35))
