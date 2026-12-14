# Phantasy Star (PSModern)

## What is this game?

Phantasy Star (Sega Master System, 1987), played through PSModern, a C++
reimplementation that runs from your own cartridge image (US Rev-A or the
Brazilian Tec Toy release). The Archipelago client is built into PSModern:
choose ARCHIPELAGO on the start screen.

## What is randomized?

Chests and money chests, fixed fights' rewards, story gifts, the two buried
items and the shop slots, and optionally the people who give items (NPC
checks) and the companions (Progressive Companion). Another player's item
shows in the game as a stand-in named after it: "Alis found Hookshot" (the
first eight letters, uppercase, in the Classic windows; the whole name in the
Enhanced ones). Story gifts and buried items only hold your own items.

## Tips

- **Naula Cave's cake seller** takes your money before it checks whether you
  already carry the item it sells. If you do, the money is gone and you get
  nothing, so the location is not checked. Use, sell or drop that item first.
  This is the original game's behaviour.
- **Luveno's ship before the Land Rover** cuts Paseo, its shops and palace
  passageway, and Maharu Cave off until you have the Land Rover, or the
  Hovercraft, which gets there by water. The Land Rover is never placed
  there, but what its own location needs may be, so visit Paseo and Maharu
  Cave before taking the ship if you can.
- **Palma's Passport office** sells nothing once Luveno's ship is yours, so
  it only ever holds filler: you lose nothing you need by skipping it.
- **Key items cannot be sold or dropped** (the Cake, the Passport, the Gas
  Shield, the Laconian gear, among others), since a seed has one copy of each
  and it may sit anywhere. A shop selling one sells it once.
- **Myau's TRAP**, which removes a pit, is her second field spell, learned at
  level 15. Four chests lie behind pits: Baya Malay floor 7 (17h), Fort
  Guaron floor 1 (99h) and Corona Tower floor 2 (45h and 4Bh). The logic only
  asks for Myau.
- **Fake walls** hide a few passages, Maharu Cave's floor B2 among them. The
  Fake walls switch (Options, Quality of life) hatches them on the automap.
- **The hint people** (with NPC checks): Uzo's and Casba's villagers, Sopia's
  leader and Eppi's elder each tell where one of your progression items is,
  in any world, and the hint is added to the room.

## Playing offline and reconnecting

Locations found while the server is unreachable are kept with your slot and
sent when it connects again, across restarts. Items received while your bag
is full wait until there is room. If the room comes back on another port
(archipelago.gg rooms that slept often do), connect again from the
ARCHIPELAGO screen with the new address and the same slot: your saves and
everything still to send carry over.
