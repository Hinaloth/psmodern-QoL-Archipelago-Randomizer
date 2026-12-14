# SPDX-License-Identifier: GPL-3.0-or-later
"""Hosts a two-player room for psmodern_ap_link_check and stops and restarts
Archipelago's server when the tool asks (see ap/client/link_check.cpp).

    python link_check.py <archipelago> <psmodern_ap_link_check> <cartridge.sms>

Run it with the Archipelago checkout's Python environment.
"""
from __future__ import annotations

import os
import socket
import subprocess
import sys
import tempfile
import time

from client_check import BOOT, free_port, yaml_text


def main() -> int:
    archipelago, tool, rom = sys.argv[1:4]
    with tempfile.TemporaryDirectory() as work:
        yamls, out, slots = (os.path.join(work, d) for d in ("players", "out", "slots"))
        os.makedirs(yamls)
        for name, options in (("Alis1", {"progressive_companions": True}), ("Alis2", {"npc_checks": True})):
            with open(os.path.join(yamls, f"{name}.yaml"), "w") as f:
                f.write(yaml_text(name, options))
        subprocess.run([sys.executable, "-c", BOOT, "Generate.py", "--player_files_path", yamls, "--outputpath", out,
                        "--seed", "7"], cwd=archipelago, check=True, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        archive = os.path.join(out, next(n for n in os.listdir(out) if n.endswith(".zip")))
        port = free_port()

        log_path = os.environ.get("LINK_CHECK_SERVER_LOG") or os.path.join(work, "server.log")

        def serve():
            log = open(log_path, "a")
            server = subprocess.Popen([sys.executable, "-c", BOOT, "MultiServer.py", "--port", str(port), archive],
                                      cwd=archipelago, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
            for _ in range(150):
                try:
                    socket.create_connection(("127.0.0.1", port), timeout=0.2).close()
                    return server
                except OSError:
                    time.sleep(0.2)
            raise RuntimeError("the server did not start")

        server = serve()
        check = subprocess.Popen([tool, rom, f"ws://localhost:{port}", "Alis1", "Alis2", slots], stdin=subprocess.PIPE,
                                 stdout=subprocess.PIPE, text=True, bufsize=1)
        try:
            for line in check.stdout:
                line = line.rstrip("\n")
                if os.environ.get("LINK_CHECK_VERBOSE") or line.startswith(("ok:", "FAILED", "  [", "  B ", "link check")) \
                        or line in ("STOP SERVER", "START SERVER"):
                    print(line, flush=True)
                if line == "STOP SERVER":
                    server.terminate()
                    server.wait()
                    check.stdin.write("stopped\n")
                    check.stdin.flush()
                elif line.startswith("CHECK HINTS "):
                    wanted = int(line.split()[2])
                    seen = 0
                    for _ in range(50):
                        with open(log_path, encoding="utf-8", errors="replace") as f:
                            seen = sum("[Hint]" in entry for entry in f)
                        if seen >= wanted:
                            break
                        time.sleep(0.1)
                    print(f"  server log: {seen} hint(s)", flush=True)
                    check.stdin.write("hints ok\n" if seen >= wanted else "hints missing\n")
                    check.stdin.flush()
                elif line == "START SERVER":
                    server = serve()
                    check.stdin.write("started\n")
                    check.stdin.flush()
            return check.wait()
        finally:
            server.terminate()
            server.wait()
            if check.poll() is None:
                check.kill()


if __name__ == "__main__":
    sys.exit(main())
