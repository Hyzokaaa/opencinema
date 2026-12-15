#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Refresh i18n/openlumiere_<lang>.ts from the sources, keeping translations.

C++ texts come from lupdate (run inside the Flatpak SDK); QML texts from
qsTr("...") calls, extracted here because the SDK's lupdate has no QML
support. The QML context is the file's base name, as qsTr() uses at run
time.

    scripts/update-translations.py            # all i18n/*.ts
"""
import glob
import os
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QSTR = re.compile(r'qsTr\(\s*"((?:[^"\\]|\\.)*)"')


def cpp_messages():
    with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
        ts = os.path.join(tmp, "cpp.ts")
        subprocess.run(["flatpak", "run", f"--filesystem={ROOT}", "--command=lupdate", "org.kde.Sdk//6.10",
                        "-silent", "-locations", "none", "-extensions", "cpp,h", os.path.join(ROOT, "src"),
                        "-ts", ts], check=True)
        out = []
        for ctx in ET.parse(ts).getroot().iter("context"):
            name = ctx.findtext("name")
            for msg in ctx.iter("message"):
                out.append((name, msg.findtext("source"), msg.get("numerus") == "yes"))
        return out


def qml_messages():
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.qml"), recursive=True)):
        context = os.path.splitext(os.path.basename(path))[0]
        with open(path, encoding="utf-8") as f:
            text = f.read()
        for m in QSTR.finditer(text):
            source = bytes(m.group(1), "utf-8").decode("unicode_escape").encode("latin-1").decode("utf-8")
            out.append((context, source, False))
    return out


def update(ts_path, messages):
    old = {}
    if os.path.exists(ts_path):
        for ctx in ET.parse(ts_path).getroot().iter("context"):
            for msg in ctx.iter("message"):
                old[(ctx.findtext("name"), msg.findtext("source"))] = msg.find("translation")
    lang = re.search(r"_([a-zA-Z_]+)\.ts$", ts_path).group(1)
    root = ET.Element("TS", version="2.1", language=lang)
    contexts = {}
    seen = set()
    for context, source, numerus in messages:
        if (context, source) in seen:
            continue
        seen.add((context, source))
        ctx = contexts.get(context)
        if ctx is None:
            ctx = contexts[context] = ET.SubElement(root, "context")
            ET.SubElement(ctx, "name").text = context
        msg = ET.SubElement(ctx, "message")
        if numerus:
            msg.set("numerus", "yes")
        ET.SubElement(msg, "source").text = source
        previous = old.get((context, source))
        if previous is not None and (previous.text or len(previous)) and previous.get("type") != "unfinished":
            msg.append(previous)
        else:
            ET.SubElement(msg, "translation", type="unfinished")
    ET.indent(root)
    with open(ts_path, "wb") as f:
        f.write(b'<?xml version="1.0" encoding="utf-8"?>\n<!DOCTYPE TS>\n')
        f.write(ET.tostring(root, encoding="utf-8"))
        f.write(b"\n")
    missing = sum(1 for m in root.iter("translation") if m.get("type") == "unfinished")
    print(f"{os.path.relpath(ts_path, ROOT)}: {len(seen)} texts, {missing} untranslated")
    return missing


def main():
    messages = cpp_messages() + qml_messages()
    for ts in sorted(glob.glob(os.path.join(ROOT, "i18n", "*.ts"))):
        update(ts, messages)


if __name__ == "__main__":
    sys.exit(main())
