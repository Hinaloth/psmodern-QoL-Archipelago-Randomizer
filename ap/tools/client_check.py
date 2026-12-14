# SPDX-License-Identifier: GPL-3.0-or-later
"""End-to-end check of the client's start: generates rooms with Archipelago,
hosts each with Archipelago's own server, connects every PSModern slot with
psmodern_ap_connect, and checks the slot folder it writes against what the
generator placed (and, for a solo slot with Local Items, that the randomizer's
logic can finish it).

    python client_check.py <archipelago> <psmodern_ap_connect> <psmodern_ap_check> <cartridge.sms>

<archipelago> is an Archipelago source checkout with the apworld installed
(worlds/psmodern). Run it with that checkout's Python environment.
"""
from __future__ import annotations

import json
import os
import pickle
import socket
import subprocess
import sys
import tempfile
import time
import zipfile
import zlib
from types import SimpleNamespace

ROOMS = {
    "solo-local": [{"item_delivery": "local_items", "progressive_companions": True, "npc_checks": True,
                    "money_chests": True, "empty_chests": "filled", "xp_items": True}],
    "solo-remote": [{"item_delivery": "remote_items", "cheap_key_items": True}],
    "solo-defaults": [{"progression_balancing": 50}],
    "two-players": [{"progressive_companions": True}, {"item_delivery": "remote_items", "npc_checks": True}],
    "item-links": [{"item_links": [{"name": "Link", "item_pool": ["Everything"], "link_replacement": True,
                                    "replacement_item": None}]}] * 2,
    "three-players": [{"progressive_companions": True, "npc_checks": True}, {"money_chests": True},
                      {"item_delivery": "remote_items", "progressive_companions": True, "xp_items": True}],
}

BOOT = ("import sys, runpy; sys.path.insert(0, '.'); import ModuleUpdate; ModuleUpdate.update_ran = True; "
        "sys.argv = [sys.argv[1]] + sys.argv[2:]; runpy.run_path(sys.argv[0], run_name='__main__')")


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def yaml_text(name: str, options: dict) -> str:
    lines = [f"name: {name}", "game: Phantasy Star (PSModern)", "Phantasy Star (PSModern):"]
    for key, value in options.items():
        if isinstance(value, (list, dict)):
            value = json.dumps(value)                    # YAML reads JSON as it is
        elif isinstance(value, bool):
            value = str(value).lower()
        lines.append(f"  {key}: {value}")
    return "\n".join(lines) + "\n"


def main() -> int:
    archipelago, connect, check, rom = sys.argv[1:5]
    sys.path.insert(0, archipelago)
    import ModuleUpdate
    ModuleUpdate.update_ran = True
    from worlds.psmodern import items, locations
    from worlds.psmodern.placement import content_of
    id_to_name = {v: k for k, v in items.ITEM_NAME_TO_ID.items()}
    failures = 0
    for room, players in ROOMS.items():
        with tempfile.TemporaryDirectory() as work:
            yamls, out, slots = (os.path.join(work, d) for d in ("players", "out", "slots"))
            os.makedirs(yamls)
            names = [f"Alis{n + 1}" for n in range(len(players))]
            for name, options in zip(names, players):
                with open(os.path.join(yamls, f"{name}.yaml"), "w") as f:
                    f.write(yaml_text(name, options))
            subprocess.run([sys.executable, "-c", BOOT, "Generate.py", "--player_files_path", yamls,
                            "--outputpath", out, "--seed", "20261206"], cwd=archipelago, check=True,
                           stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            archive = os.path.join(out, next(n for n in os.listdir(out) if n.endswith(".zip")))
            with zipfile.ZipFile(archive) as z:
                raw = z.read(next(n for n in z.namelist() if n.endswith(".archipelago")))
            multidata = pickle.loads(zlib.decompress(raw[1:]))
            port = free_port()
            server = subprocess.Popen([sys.executable, "-c", BOOT, "MultiServer.py", "--port", str(port), archive],
                                      cwd=archipelago, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                      stderr=subprocess.DEVNULL)
            try:
                for _ in range(100):
                    try:
                        socket.create_connection(("127.0.0.1", port), timeout=0.2).close()
                        break
                    except OSError:
                        time.sleep(0.2)
                for player, name in enumerate(names, start=1):
                    result = subprocess.run([connect, rom, f"ws://localhost:{port}", name, slots],
                                            capture_output=True, text=True, timeout=60)
                    if result.returncode != 0:
                        print(f"{room} {name}: connect failed: {result.stderr.strip().splitlines()[-1:]}")
                        failures += 1
                        continue
                    folder = result.stdout.strip().splitlines()[-1]  # the library logs to stdout too
                    placed = multidata["locations"][player]
                    remote = multidata["slot_data"][player]["item_delivery"] == 1
                    mine = {player, *multidata["slot_data"][player].get("link_groups", [])}
                    got = {}
                    with open(os.path.join(folder, "placement.txt")) as f:
                        for line in f:
                            if line.startswith("location "):
                                fields = line.split()
                                got[int(fields[1])] = tuple(map(int, fields[2:]))
                    wrong = 0
                    for entry in locations.ENTRIES:
                        address = items.BASE_ID + entry.id
                        if address in placed:
                            item, owner = placed[address][:2]
                            kept = entry.kind in locations.KEPT_IN_PLACE
                            c = content_of(SimpleNamespace(name=id_to_name[item])) \
                                if owner in mine and (not remote or kept) else None
                            if c is None or not locations.native(c, entry.kind):
                                c = (0, 0, 0, 0) if entry.kind in ("npc", "join") else (locations.STAND_IN, 0, 0, 0)
                            want = (c[0], c[1], c[2], 1) + ((c[3],) if c[3] else ())
                        else:
                            want = (entry.item, entry.money, int(entry.companion), 0)
                        wrong += got.get(entry.id) != want
                    # The game must be able to start the slot: the randomizer's
                    # patch takes its placement, stand-ins and all.
                    patch = subprocess.run([check, "--patch", rom, os.path.join(folder, "placement.txt")],
                                           capture_output=True, text=True).stdout.strip()
                    if patch != "patchable":
                        print(f"{room} {name}: {patch}")
                        wrong += 1
                    verdict = ""
                    if len(players) == 1 and not remote:
                        verdict = subprocess.run([check, rom, os.path.join(folder, "placement.txt")],
                                                 capture_output=True, text=True).stdout.strip()
                        wrong += verdict != "beatable"
                    print(f"{room} {name}: {len(placed)} locations scouted, {wrong} wrong"
                          + (f", {verdict}" if verdict else ""))
                    failures += wrong != 0
            finally:
                server.terminate()
                server.wait()
    print("all slots match" if not failures else f"{failures} slot(s) failed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
