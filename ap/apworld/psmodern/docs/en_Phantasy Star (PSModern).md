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

- **Gifts and buried items you already carry.** Most story gifts, the
  dungeon sellers and both buried spots first check whether you already carry
  the item they hold, and in the original game give nothing if you do. The
  first time you find such a spot, the game gives you the item anyway (a
  filler you already have, a second Laconian Pot), so the location is
  checked. After that the spot behaves as in the original: it gives the item
  again only if you no longer carry one, and Naula's cake seller, the gas
  shield seller and the Passport office still take the money first.
- **Gothic and the rest of Palma open with Lutz's recruitment, or the
  Hovercraft.** The way on foot is the manhole, which works only once Lutz has
  been recruited in Maharu Cave, which takes the Governor's Letter (and needs
  the Road Pass and the Passport). Having Lutz in the party is not enough:
  with Progressive Companions he can join from anywhere, but the manhole stays
  shut until that event. The Hovercraft alone reaches the same lands by
  water, and is the only way to the lost island's tower and Drasgow's
  dungeon.
- **Uzo, Casba and Dezoris open with Luveno's ship, by sea or by land.**
  Besides the ship, the Road Pass and the Passport with the Hovercraft or the
  Land Rover reach Uzo, Casba, Casba Cave and Tajim's Cave: take the
  spaceport to Paseo, then go round Motavia's sea or across its land.
  Dezoris is then reached from Uzo. Sopia needs the ship or the Hovercraft,
  not the Land Rover, and the Gas Shield. The Mirror Shield buried on the
  lake's island needs the Hovercraft, and can only be dug up after Sopia's
  leader has spoken.
- **Bortevo's Hovercraft** is given only after Casba's villager has told of
  it, and with Hapsby in your bag.
- **Luveno's ship before the Land Rover** cuts Paseo, its shops and palace
  passageway, and Maharu Cave off until you have the Land Rover, or the
  Hovercraft, which gets there by water. The Land Rover is never placed
  there, but what its own location needs may be, so visit Paseo and Maharu
  Cave before taking the ship if you can.
- **Palma's spaceport without the Road Pass is a trap.** From Gothic's side
  you can walk into it, but its gates back out, to Gothic and to Camineet,
  need the Road Pass, and the Passport only flies you to Paseo's spaceport,
  whose way into Paseo needs the Road Pass too. Without it, only FLY, a
  Transer or Return home (Options, Quality of life) gets you out. The logic
  never sends you there without the Road Pass, so its shop and Passport office
  count only with it.
- **Palma's Passport office** sells nothing once Luveno's ship is yours, so
  it only ever holds filler: you lose nothing you need by skipping it.
- **Key items cannot be sold or dropped** (the Cake, the Passport, the Gas
  Shield, the Laconian gear, among others), since a seed has one copy of each
  and it may sit anywhere. A shop selling one sells it once.
- **A way out of a dungeon** is the Flute (never used up). Myau's and Noah's
  EXIT spell does the same, but the logic counts no levels, so it never
  counts on them. The Escaper only flees battles, and the Transer and FLY
  work only outside a dungeon. Medusa's Tower needs the Dungeon Key or the
  Flute: a pit on its floor 1 drops you to B1, whose way up is behind locked
  doors. The Flute is a key item, so it cannot be sold or dropped.
- **The Laconian Shield dungeon's pit is a trap**, as in the original: the man
  at the entrance sends you down a column of pits into a sealed room. Its
  chest only counts once you have the Flute.
- **Myau's TRAP**, which removes a pit, is her second field spell, learned at
  level 15. Four chests lie behind pits: Baya Malay floor 7 (17h), Fort
  Guaron floor 1 (99h) and Corona Tower floor 2 (45h and 4Bh). The logic only
  asks for Myau.
- **Fake walls** hide a few passages, Maharu Cave's floor B2 among them. The
  Fake walls switch (Options, Quality of life) hatches them on the automap.
- **The hint people** (with NPC checks): Uzo's and Casba's villagers, Sopia's
  leader and Eppi's elder each tell where one of your progression items is,
  in any world, and the hint is added to the room.
- **Bring a way home to the floating castle.** As in the original game, after
  the fight with Lassic you need a way back down: the Flute takes you out of
  the castle, but you still need the FLY spell or a Transer to get home and
  finish the game. Without one you are stuck there, unless you use **Return
  home** (Options, Quality of life): confirmed twice, it takes the party out of
  any dungeon to Alis's home in Camineet.

- **Item colours.** Item names show their importance in colour
  (progression gold, useful blue, filler grey, trap red), your own items and
  other players' alike, in the notes and, with
  the Enhanced windows, in the game's messages and shop rows. The Classic
  windows do not support coloring item names.
- **Uncoloured shop rows are not checks.** Only a shop row that is a location
  is coloured. Flash is never shuffled: every shop that sells it keeps it, so
  light is always on sale for the dungeons. The secret at Scion's
  Second-Hand Shop is a gift, not a shop row. Both stay in the normal text
  colour because there is nothing to check there. A row that is a check can
  also show plain until the server has sent its importance; the client asks
  for it at every connection, so this clears once you are connected.

## Playing offline and reconnecting

Locations found while the server is unreachable are kept with your slot and
sent when it connects again, across restarts. Items received while your bag
is full wait until there is room. If the room comes back on another port
(archipelago.gg rooms that slept often do), connect again from the
ARCHIPELAGO screen with the new address and the same slot: your saves and
everything still to send carry over.
