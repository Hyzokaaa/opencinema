#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Build and run OpenLumiere inside the Flatpak SDK without installing it.
#   scripts/flatpak-dev.sh build              build (deps are cached after the first run)
#   scripts/flatpak-dev.sh run [args...]      run the last build
#   scripts/flatpak-dev.sh self-test          run the headless self-test
#   scripts/flatpak-dev.sh install            build and install it for this user
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_ID="io.github.hyzokaaa.OpenLumiere"
MANIFEST="$ROOT/packaging/linux/flatpak/$APP_ID.yml"
BUILD_DIR="$ROOT/build-flatpak"
STATE_DIR="$ROOT/.flatpak-builder"
REPO_DIR="$ROOT/.flatpak-repo"
# The Builder sandbox remaps XDG_DATA_HOME and forwards it to the host
# flatpak, which then cannot see the user installation (where the SDK is).
# (flatpak run --env cannot override it, so set it from inside.)
BUILDER=(flatpak run --command=env org.flatpak.Builder XDG_DATA_HOME="$HOME/.local/share" flatpak-builder)

cmd="${1:-build}"
shift || true

case "$cmd" in
build)
    "${BUILDER[@]}" --user --force-clean --ccache --state-dir="$STATE_DIR" \
        "$BUILD_DIR" "$MANIFEST"
    ;;
# flatpak-builder --run (1.4.12, from the Builder sandbox) inverts the exit
# status, so run through the host's `flatpak build` with the app's sockets.
run)
    # Forward OL_* variables (OL_MPV_LOG_LEVEL, OL_DRM_RENDER_NODE) into the sandbox.
    # OL_SUBTITLE_ENGINE runs the SubHunter engine from a host checkout, e.g.
    #   OL_SUBTITLE_ENGINE="flatpak-spawn --host ~/SubHunter/.venv/bin/python -m subhunter.engine"
    # (development only: talking to org.freedesktop.Flatpak lets the app run
    # host commands; packaged builds bundle the engine instead).
    env_args=()
    while IFS= read -r var; do env_args+=("--env=$var"); done < <(env | grep -E '^(OL_|LANG=|LANGUAGE=|LC_)' || true)
    # flatpak build forces LC_ALL=en_US (a build environment); a real
    # "flatpak run" uses the session's language, so do the same here.
    env_args+=("--env=LC_ALL=${LC_ALL:-${LANG:-C.UTF-8}}")
    flatpak build "${env_args[@]}" --share=ipc --socket=x11 --socket=wayland --socket=pulseaudio \
        --share=network --talk-name=org.freedesktop.Flatpak \
        --socket=session-bus --device=dri --filesystem=home:ro --filesystem=/media:ro \
        "$BUILD_DIR" openlumiere "$@"
    ;;
# Build and install the result for this user (as a real "flatpak run" app:
# menu entry, "Open with", own data folder). No download from CI needed.
install)
    # Export to a local repo, then install with the HOST's flatpak: installed
    # from inside the Builder sandbox, the menu entry would point at the
    # sandbox's flatpak (Exec=/app/bin/flatpak …) and never launch.
    "${BUILDER[@]}" --user --force-clean --ccache --state-dir="$STATE_DIR" \
        --repo="$REPO_DIR" "$BUILD_DIR" "$MANIFEST"
    flatpak --user remote-add --if-not-exists --no-gpg-verify openlumiere-dev "$REPO_DIR"
    flatpak --user install -y --noninteractive --reinstall openlumiere-dev "$APP_ID"
    ;;
self-test)
    flatpak build "$BUILD_DIR" openlumiere --self-test
    ;;
*)
    echo "usage: $0 build|run [args...]|self-test|install" >&2
    exit 2
    ;;
esac
