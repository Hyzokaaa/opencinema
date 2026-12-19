#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes the Flatpak manifest of OpenLumière Experimental from the regular one.

The experimental Linux build is an app of its own (io.github.hyzokaaa.OpenLumiere.Devel)
installed next to the regular one: Flatpak cannot switch an app's channel. It
may read the regular app's settings, to start from them.

    scripts/flatpak-devel-manifest.py <output.yml>
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
STABLE = "io.github.hyzokaaa.OpenLumiere"
DEVEL = STABLE + ".Devel"

text = (ROOT / "packaging/linux/flatpak" / f"{STABLE}.yml").read_text()


def replace(old, new):
    global text
    if text.count(old) != 1:
        sys.exit(f"manifest changed: {old!r} found {text.count(old)} times")
    text = text.replace(old, new)


replace(f"id: {STABLE}\n", f"id: {DEVEL}\n")
replace("finish-args:\n", "finish-args:\n"
        f"  # The regular app's settings, read once to start from them.\n"
        f"  - --filesystem=~/.var/app/{STABLE}/data/OpenLumiere/OpenLumiere:ro\n")
replace("      - -DCMAKE_BUILD_TYPE=RelWithDebInfo\n",
        "      - -DCMAKE_BUILD_TYPE=RelWithDebInfo\n"
        f"      - -DOL_APP_ID={DEVEL}\n")

out = pathlib.Path(sys.argv[1])
# Relative paths in the manifest (the sources) stay right from the same folder.
if out.resolve().parent != (ROOT / "packaging/linux/flatpak").resolve():
    sys.exit("write it next to the regular manifest (packaging/linux/flatpak/)")
out.write_text(text)
