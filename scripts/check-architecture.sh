#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Enforces the layer rules of .claude/CLAUDE.md / arquitectura.md §1 by
# grepping includes and imports. Exit 1 on any violation.
set -uo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
status=0

# forbid <dir> <description> <extended regex>
forbid() {
    local dir=$1 what=$2 pattern=$3
    local hits
    hits=$(grep -rnE --include='*.h' --include='*.cpp' --include='*.qml' "$pattern" "$dir" || true)
    if [[ -n "$hits" ]]; then
        echo "✗ $dir: $what"
        echo "$hits" | sed 's/^/    /'
        status=1
    fi
}

# core: QtCore and QtSql only. No GUI, no QML, no mpv.
forbid src/core "must only use QtCore" \
    '#include *[<"](mpv/|Qt(Gui|Quick|Qml|Widgets|OpenGL|Network)/|Q(Quick|Qml|Gui|OpenGL|Window|Image|Color|Painter|Widget)[A-Za-z]*>)'

# view-models: core only. No mpv, no backend, no Quick.
forbid src/ui/vm "must only depend on core" \
    '#include *[<"](mpv/|mpv_|Qt(Quick|Widgets|OpenGL)/|Q(Quick|OpenGL)[A-Za-z]*>)'

# rpc: QtCore only, talks to helper processes; no GUI, no mpv.
forbid src/rpc "must only use QtCore" \
    '#include *[<"](mpv/|Qt(Gui|Quick|Qml|Widgets|OpenGL)/|Q(Quick|Qml|Gui|OpenGL|Window)[A-Za-z]*>)'

# platform: system services behind core interfaces; no GUI toolkit, no mpv.
forbid src/platform "must not use Qt Quick or mpv" \
    '#include *[<"](mpv/|mpv_|Qt(Quick|Qml|Widgets|OpenGL)/|Q(Quick|Qml|OpenGL)[A-Za-z]*>)'

# QML never talks about mpv.
forbid src/ui/qml "must not know about mpv" '[Mm]pv'

# Only backend-mpv includes libmpv.
for dir in src/core src/rpc src/platform src/ui src/app tests/unit tests/fakes; do
    forbid "$dir" "only src/backend-mpv may include libmpv" '#include *[<"]mpv/'
done

if [[ $status -eq 0 ]]; then
    echo "✓ architecture rules hold"
fi
exit $status
