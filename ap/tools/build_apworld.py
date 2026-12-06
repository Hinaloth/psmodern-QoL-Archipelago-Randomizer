#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Packs ap/apworld/psmodern into psmodern.apworld (a zip of the package
folder, which Archipelago installs into custom_worlds).

    python3 ap/tools/build_apworld.py [output-folder]
"""
import os
import sys
import zipfile

here = os.path.dirname(os.path.abspath(__file__))
package = os.path.join(here, "..", "apworld", "psmodern")
output = sys.argv[1] if len(sys.argv) > 1 else os.getcwd()
target = os.path.join(output, "psmodern.apworld")
with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as archive:
    for folder, dirs, files in os.walk(package):
        dirs[:] = [d for d in dirs if d != "__pycache__"]
        for name in sorted(files):
            path = os.path.join(folder, name)
            archive.write(path, os.path.join("psmodern", os.path.relpath(path, package)))
print(target)
