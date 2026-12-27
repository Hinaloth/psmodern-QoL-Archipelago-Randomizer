# Session handoff

Last updated: 2026-12-27

## Release 1.12.0 packaged for review, not published

The maintainer authorized commit, push, tag and Windows/Android/macOS
packaging, explicitly reserving publication until review. Release commit
97d5e4566ae3b035e6a35c0e9437f76505480e35 (Prepare release 1.12.0) and
annotated tag v1.12.0 were pushed. All three packages cite that commit.
The latest published release is still 1.11.0; no 1.12.0 release was created.

New since 1.11.0: milestone 27's Radar automap and live dungeon panel,
accepted in 5e0c910. Independent EXP/meseta rates and save timestamps
already shipped in 1.11.0 and remain included. Release-only edits changed
the CMake version and matching literals in two tests; no gameplay changed.

## Review files

All files are outside the repository in ../release-1.12.0/:

- PSModern-1.12.0-windows-x64.zip (5,867,253 bytes), SHA-256
  c04dabe01eda8b717d7543290df73719caa359b0e42d27af86028dc01957db47.
- PSModern-1.12.0-android-arm.apk (22,503,386 bytes), SHA-256
  a000b69cdaa9e9eefc142276c13fe81fbb6d798c69c37246c635c7a60bc38bdf.
- PSModern-1.12.0-macos-universal.zip (5,601,975 bytes), SHA-256
  b5b20d7d56b987574f35b72e9414d17da89f958928a6b8f4d792ba33fe50c70a.
- release-notes.md, SHA256SUMS.txt, LEIA-ME-REVISAO.md and validation logs.

The notes include the format 8 downgrade warning: Side in any retained
profile row requires format 8. Versions through 1.11.0 load the game with
default preferences and can replace those settings on Apply. Back up the
entire shared save folder before downgrading. Cartridge saves, exploration
records and save timestamps keep their formats.

## Verification

- Local final version build passed; strict fast suite passed 208/208,
  zero skips, exit 0, 47.84 s. Evidence: build-rel/release-1.12.0-build-final
  and release-1.12.0-fast-final .log/.exit files. The initial build
  exhausted memory at -j 16; retry used -j 2 and -Wl,--strip-debug, as at
  milestone 27 closure. Initial fast failures were the two old version
  literals; the passing run followed their correction. Original empty
  linker flag restored after testing; a later build may relink.
- Per tools/AGENTS.md, reused milestone 27's 485/485 normal tests (252.25 s)
  and 378/378 playthrough tests (213.15 s), no skips, exit 0. Evidence:
  build-rel/m27-edge-complete.log/.exit and playthrough.log,
  m27-playthrough.exit. No production behavior changed after those runs.
- Windows official clean-export packaging passed. The extracted ZIP in
  verificação-windows reported PSModern 1.12.0 with only System32 on PATH.
  See windows-package.log/.exit and windows-extracted-check.txt.
- Android official signed packaging passed signature, manifest/version,
  16 KiB alignment, licenses, forbidden-file and both ABI Build ID/symbol
  checks. versionCode 11200; same certificate as the local official 1.11.0
  APK. See android-package.log/.exit and android-update-check.txt.
- Package macOS run 50619343718 passed, including extracted app checks,
  arm64/x86_64 version execution, signature and dependencies. Downloaded
  ZIP hash matches the workflow checksum; embedded source commit checked.
  See macos-workflow.log and the ZIP's .sha256 companion.
- CI run 50619342331 on the release commit passed on Windows and macOS.
  See ../release-1.12.0/release-ci.log. CI without ROMs supplements, rather
  than replaces, the local ROM-dependent validation above.

Local packaging commands were awaited through exec session completion,
and exit files, outputs and package hashes were checked. The macOS workflow
was awaited with gh run watch --exit-status and downloaded with gh run download.

## Next

Have the maintainer review the packages and notes. Publication requires
a new authorization. The handoff-only follow-up does not change the packages.
The exact release-package human play-test remains pending. Milestone 27's
Windows play-test was accepted; no physical Android/macOS test or device
update was performed in this preparation. Do not move the release tag for
documentation-only updates.

Issues #20 and #21 await feedback on 1.11.0. No Quick or palette work is
approved. No psmodern-re changes were needed. The private citation checker
still has the previously recorded 13 entries in three unchanged files.

## The randomizer branch

PSModern through release 1.12.0 (`8ac2d10`) was merged on 2026-12-20. Its
Automap now offers Off, Button and Side, so the branch's Revealed value
became the Quality of life switch **Revealed map** (with either mode). The
branch writes its own settings header, `psmodern-randomizer-options 1`, only
when a record has one of its switches on, and still reads its former formats
7 to 11 (see `src/app/settings.h`). Fake walls became a symbol of the new
Radar map. The branch's plan moved to [randomizer-plan.md](randomizer-plan.md),
since PSModern's own milestone 26 took that number.

The optional item randomizer (Tier B) is on branch `randomizer`;
see [its plan](randomizer-plan.md) and
[how it works](how-it-works/randomizer.md). It is off by default and changes
nothing when off: without a seed nothing is patched or hooked.

Done: the core in `src/rando/` (catalog read and checked from each cartridge,
computed dungeon logic plus the maintainer's logic sheet, assumed fill,
spoiler, data-only image patch), the session at the exploration wait (story
events, companions in order, notes naming event items and story gifts,
repeating hints), RANDOMIZER under PLAY on the start screen with the settings
(shuffled shops, money chests, Progressive companions, NPC checks, Cheap key
items, Empty chests, XP as Item), a save folder per seed keeping its placement, `--randomizer` on
`psmodern` and `psmodern_replay`, tests and the how-it-works chapter. The
branch's own fix for the slot window after the save naming screen gave way to
`main`'s (`8c72d50`) when `main` was merged after release 1.7.0. Later commits add the Revealed map, the
Door keys, Menu cursor and Hover button switches, notes that stay until
dismissed (or 30 seconds), Eppi's elder deciding his chest in a seed, and the
Options pages QUALITY OF LIFE and GRAPHICS
([player controls](player-controls.md#in-game-options)).

Checked on Linux with the US Rev-A and the Brazilian cartridges: the
randomizer tests (20,800 seeds per cartridge, both catalogs agreeing, the
session in Original and Enhanced) and seeded lockstep runs of each
`first-dungeon`. The other failures in that environment need Windows
`%APPDATA%`, the reference start images, or another SDL version, as before
the branch.

The maintainer played a seed to the ending and accepted each switch in play
(2026-12-06). Kept declined chest items are deferred. One-time shop slots
are not needed (maintainer, 2026-12-21): the Archipelago layer already sells
a location's row once, and a local seed's own items need no such rule.
Parked: a generation setting to keep or remove the Baya Malay pit that makes
TRAP necessary, and a replacement for a duplicate Passport.

2026-12-21, pushed to the fork (`9770296`, `5e39cad`, `b81975f`):
00:282E is now an observed entry, so the carry-check hook runs again (the
Flute, Laerma's nuts and any gift whose item is carried were refused
before); the Hovercraft alone opens Palma's east, the lost island and
Drasgow; and the Road Pass, Passport and Hovercraft reach Uzo, Casba, their
caves and Dezoris without Luveno's ship (maintainer decisions). Then, local:
Sopia (its leader and the buried Mirror Shield) by either way with the Gas
Shield. The complete suite ran on the Archipelago branch,
which holds both commits; this branch's own build was cleaned for disk.

## The fused randomizer and Archipelago edition

Upstream refused PR #14 (2026-12-27), so the Archipelago edition was folded
into psmodern-randomizer-and-qol: the fork's `randomizer` and `main` were
fast-forwarded to `ap`, which held every randomizer commit (no merge). Local
`randomizer` and `ap` stay equal; work happens in the `ap` worktree (it has
the build) and is fast-forwarded to both. PhantasyStarModern-AP keeps its
1.0.0 release; whether to archive it with a pointer, or mirror, is the
maintainer's open decision, as is whether Dark Falz stays Archipelago-only.

One logic for both (maintainer decision, 2026-12-27): the single-player
randomizer and the apworld share the gates in `src/rando`; the apworld's
`data.py` is exported from them (`psmodern_ap_export`, checked by
`logic_cases.json` and the fingerprint). Archipelago differs only around the
logic: remote items and stand-ins, hints into any world, received items,
offline keeping.

2026-12-27, after the fold:
- Medusa's Tower needs the Dungeon Key or a way out (the Flute, Myau's or
  Noah's EXIT); the Laconian Shield dungeon's sealed room chest (F1 73h) a way
  out. Seed `6741003181` had trapped a player on Medusa's B1. `rando_tests`
  walks every dungeon as a referee: only those two pits can trap a party.
  The Escaper does not leave dungeons (battle only) and the Transer and FLY
  work only outside them.
- Return home (Options, Quality of life, confirmed twice) takes the party out
  of any dungeon to Camineet (`src/app/return_home.*`, session test
  `return_home_session`).
- apworld 1.1.0 and pack 1.1.0 for the new logic (new fingerprint: rooms must
  be generated with 1.1.0).

PSModern 1.12.2 is merged (2026-12-27): the revised Brazilian Portuguese
translation, whole Enhanced windows, the side map kept behind the full map and
Options, and Options opening on a single press in towns and on the world map.
Their README and handoff changes were left out (ours are rewritten tonight);
the frame driver's `walking_update_` is now upstream's `walking_pass_`.

The README (both languages) now presents the fused version: the randomizer,
Archipelago, the quality-of-life options unique to it and what plays
differently from the original, pointing to PSModern's README for the rest.

## The Archipelago edition (branch `ap`)

PhantasyStarModern-AP 1.0.0 (2026-12-21): `ap` is pushed as `main` of
https://github.com/Hinaloth/PhantasyStarModern-AP (apworld 1.0.0, GPLv3,
README about the Archipelago edition, the apworld's setup guide registered as
its tutorial, which Archipelago's docs test requires). The PopTracker pack
1.0.0 is `main` of https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker
(`ace925a`). This session could neither create GitHub releases nor push
tags; the maintainer publishes both `v1.0.0` releases by hand from
`D:\PSMODERN-AP\release-1.0.0` (Windows zip with licences and CA bundle,
`psmodern.apworld`, the YAML template, `psm.zip`, the notes).

Checked: the complete suite (the 16 environment-only failures as before),
the client tests on both cartridges, the client and link checks, the
apworld's tests on Archipelago 0.6.7, 0.6.8 and 0.6.9-dev, the end-to-end
check on 0.6.7, and the maintainer's Waimea report (unit tests and fuzzing
on 0.6.7 and 0.6.8, no failures). Minimum Archipelago version: 0.6.7.
Deliver the apworld only as `psmodern.apworld` and the pack only as
`psm.zip` (maintainer decision, 2026-12-21).
