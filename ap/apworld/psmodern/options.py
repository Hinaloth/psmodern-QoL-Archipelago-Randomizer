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
    """Suelo, the villagers of Uzo and Casba, Sopia's leader and Eppi's elder each give an item the first time.
    The four who tell of something also hint where one of your progression items is, in any world, and the
    hint is added to the room's hints."""
    display_name = "NPC Checks"


class CheapKeyItems(Toggle):
    """A progression item in a shop costs 1 meseta, whoever it is for (this game's key items and
    other players' progression items alike). Off, the logic never expects a purchase before the
    whole party is together."""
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


class XPItems(Choice):
    """Experience bundles take the place of everyday items and small sums. Each gives its experience
    to every member alive, and to companions still to come.
    Off: none.
    Standard: one of 10,000, two of 5,000, three of 1,000, five of 500 and eight of 50 (25,900 in all).
    Max: four more of 10,000 (65,900 in all), enough for every member to reach level 30 and the
    experience ceiling (65,535) from the bundles alone."""
    display_name = "XP as Item"
    option_off = 0
    option_standard = 1
    option_max = 2
    alias_false = 0
    alias_true = 1
    default = 0


class ItemDelivery(Choice):
    """Where this slot's own items come from.
    Local Items: they sit in their chests, gifts and shops as in the randomizer; only other players'
    items are stand-ins, and those arrive from the server.
    Remote Items: every location of this slot holds a stand-in, and every item, your own included,
    comes from the server (so items found in your world also arrive when another client collects them)."""
    display_name = "Item Delivery"
    option_local_items = 0
    option_remote_items = 1
    default = 0


@dataclass
class PSModernOptions(PerGameCommonOptions):
    item_delivery: ItemDelivery
    shop_stock: ShopStock
    money_chests: MoneyChests
    progressive_companions: ProgressiveCompanions
    npc_checks: NPCChecks
    cheap_key_items: CheapKeyItems
    empty_chests: EmptyChests
    xp_items: XPItems
