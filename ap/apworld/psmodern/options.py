# SPDX-License-Identifier: GPL-3.0-or-later
# The randomizer's seven settings (PSModern's RANDOMIZER screen), with the
# same defaults.
from dataclasses import dataclass

from Options import Choice, DefaultOnToggle, PerGameCommonOptions, Toggle


class ShopStock(DefaultOnToggle):
    """Shuffle what the shops sell. Off leaves every shop as in the original game."""
    display_name = "Shuffle Shop Stock"


class MoneyChests(Toggle):
    """Shuffle the money in dungeon chests along with the items."""
    display_name = "Shuffle Money Chests"


class ProgressiveCompanions(Toggle):
    """Myau, Odin and Noah become Progressive Companion items; their join events hold other items.
    Companions always join in their usual order, whichever item brings them."""
    display_name = "Progressive Companions"


class NPCChecks(Toggle):
    """Suelo, the villagers of Uzo and Casba, Sopia's leader and Eppi's elder each give an item the first time."""
    display_name = "NPC Checks"


class CheapKeyItems(Toggle):
    """An item the ending needs costs 1 meseta in a shop. Off, the logic never expects a purchase
    before the whole party is together."""
    display_name = "Cheap Key Items"


class EmptyChests(Choice):
    """The original game's 35 empty chests.
    Vanilla: they stay empty and are not checks.
    Shuffled: their emptiness is mixed in with the other chests.
    Filled: each holds an everyday item (Cola, Burger, Flash, Escaper or Transer)."""
    display_name = "Empty Chests"
    option_vanilla = 0
    option_shuffled = 1
    option_filled = 2
    default = 0


class XPItems(Toggle):
    """Experience bundles (one of 10,000, two of 5,000, three of 1,000, five of 500, eight of 50)
    take the place of everyday items and small sums."""
    display_name = "XP as Item"


@dataclass
class PSModernOptions(PerGameCommonOptions):
    shop_stock: ShopStock
    money_chests: MoneyChests
    progressive_companions: ProgressiveCompanions
    npc_checks: NPCChecks
    cheap_key_items: CheapKeyItems
    empty_chests: EmptyChests
    xp_items: XPItems
