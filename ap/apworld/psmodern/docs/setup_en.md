# Phantasy Star (PSModern) Setup Guide

## Required software

- PSModern with the randomizer and the Archipelago client: the Windows zip from the
  [psmodern-QoL-Archipelago-Randomizer releases](https://github.com/Hinaloth/psmodern-QoL-Archipelago-Randomizer/releases).
  On other systems, build it from source (see the repository's README).
- `psmodern.apworld`, from the same release.
- [Archipelago](https://github.com/ArchipelagoMW/Archipelago/releases) 0.6.7 or later.
- Your own dump of the Sega Master System Phantasy Star cartridge: the US Rev-A release or the
  Brazilian Tec Toy release, uncompressed. No game data comes with PSModern.

## Optional software

- [PopTracker](https://github.com/black-sliver/PopTracker/releases) 0.25.0 or later, with the
  [PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker/releases)
  pack (`psm.zip`).
- [Universal Tracker](https://github.com/FarisTheAncient/Archipelago/releases), which reads the
  apworld's logic.

## Installation

1. Unzip the PSModern release anywhere you like. Keep every file together: the DLLs and
   `cacert.pem` must stay beside `psmodern.exe` (`cacert.pem` is what lets the game reach rooms over
   `wss://`, as on archipelago.gg).
2. Put `psmodern.apworld` in Archipelago's `custom_worlds` folder, or double-click it to have the
   Launcher install it. Keep a single copy: two versions of the same apworld make generation fail.
3. Run `psmodern.exe`. On first launch, **Choose ROM file** selects your cartridge image; PSModern
   remembers it.

## Configuring your YAML file

A YAML file holds your name and options for a multiworld. Start from
`Phantasy Star (PSModern).yaml` in the release, or have the Archipelago Launcher write a template
(**Generate Template Options**), then set your name and options. The options are described in the
template and in the repository's README; the
[game page](en_Phantasy%20Star%20(PSModern).md) explains the logic and the game's own rules.

## Generating and hosting a game

Generate and host as for any other game: see Archipelago's
[setup guide](https://archipelago.gg/tutorial/Archipelago/setup/en). Everyone generating the room,
locally or on the website, needs the same `psmodern.apworld`.

## Connecting to a room

1. Start PSModern and choose **ARCHIPELAGO** on the start screen.
2. Enter the server (for example `archipelago.gg:38281`, or `localhost:38281` for a local room),
   your slot name and the room's password, if it has one. Ctrl+V pastes.
3. Choose **CONNECT**. The game checks that the room was generated with the same version of the
   world, then starts your slot. Each slot gets its own saves.

The connection stays open while you play. If the server drops, the game goes on: what you find is
kept and sent when the server answers again, even after closing the game. **PLAY OFFLINE (LAST
SLOT)** starts your last slot without a server. If the room comes back on another port, connect
again with the new address and the same slot.

## Tracking

In PopTracker, put `psm.zip` in the `packs` folder (one copy only), choose
**Phantasy Star (PSModern)**, and connect with the AP button using the same server, slot and
password. The tracker follows your items and checks, and opens the map of the planet, town or
dungeon floor you are on.

## Troubleshooting

- **"This slot was generated for another version of the randomizer"**: the room was made with
  another version of `psmodern.apworld` than the one that matches your PSModern build. Use the
  game and the apworld from the same release.
- **Generation fails with the world listed twice**: remove the older copy of `psmodern.apworld`
  from `custom_worlds`.
- **The game cannot connect to an archipelago.gg room**: check that `cacert.pem` is still beside
  `psmodern.exe`, and that the address has the room's current port.
- **The cartridge is refused**: PSModern accepts only the US Rev-A and Brazilian Tec Toy dumps,
  uncompressed.
