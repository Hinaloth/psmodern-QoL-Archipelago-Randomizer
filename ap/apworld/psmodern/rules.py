# SPDX-License-Identifier: GPL-3.0-or-later
# Rules: the randomizer's requirements as they are (a list of item sets, any
# one of which is enough), and its shop rule: without cheap key items a
# purchase counts only once the whole party is together.
from __future__ import annotations

from collections.abc import Callable, Iterable

from BaseClasses import CollectionState

from .items import ITEM_NAMES, PROGRESSIVE_COMPANION

SECOND_POT, COMPANION_1, COMPANION_3 = 0x41, 0x42, 0x44
POT = 0x38


def option_counts(option: Iterable[int], party: int = 0) -> tuple[tuple[str, int], ...]:
    """One item set as (item name, count) pairs: the marks become counts."""
    counts: dict[str, int] = {}
    for number in option:
        if number == SECOND_POT:
            counts[ITEM_NAMES[POT]] = 2
        elif COMPANION_1 <= number <= COMPANION_3:
            counts[PROGRESSIVE_COMPANION] = max(counts.get(PROGRESSIVE_COMPANION, 0), number - COMPANION_1 + 1)
        else:
            counts[ITEM_NAMES[number]] = max(counts.get(ITEM_NAMES[number], 0), 1)
    if party:
        counts[PROGRESSIVE_COMPANION] = max(counts.get(PROGRESSIVE_COMPANION, 0), party)
    return tuple(counts.items())


def make_rule(requirement: list, player: int, party: int = 0) -> Callable[[CollectionState], bool]:
    options = [option_counts(option, party) for option in requirement]
    if not options:
        return lambda state: False
    if any(not option for option in options):
        return lambda state: True

    def rule(state: CollectionState) -> bool:
        return any(all(state.has(name, player, count) for name, count in option) for option in options)
    return rule
