#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# CI: the GitHub release tagged "experimental", replaced by every build of
# main. The app reads its version from the title.
#   publish-experimental.sh release <assets-dir>   Linux and Windows: a new release
#   publish-experimental.sh macos <assets-dir>     adds the macOS package to it
# Mac runners are scarce: until that build ends (or if it never gets a
# runner) the release keeps the previous macOS package, named after its build.
# Needs: gh (GH_TOKEN), GITHUB_REPOSITORY, GITHUB_SHA, the full git history.
set -euo pipefail

mode="${1:?release or macos}"
assets="$(cd "${2:?assets directory}" && pwd)"
repo="${GITHUB_REPOSITORY:?}"
tag=experimental

# As CMakeLists.txt builds it (project version, suffix, build number).
base=$(sed -n '/^project(OpenLumiere/,/)/p' CMakeLists.txt | grep -oP 'VERSION\s+\K[0-9.]+' | head -1)
suffix=$(grep -oP 'OL_VERSION_SUFFIX "\K[^"]*' CMakeLists.txt)
build=$(git rev-list --count HEAD)
test -n "$base"
title="OpenLumière $base$suffix+dev.$build"

notes() { # [build of the macOS package, when older]
    echo "Experimental build of main ($GITHUB_SHA). It may have bugs. Turn on \"Experimental versions\" in Options to update to these builds; on Linux install it from the website."
    if [ -n "${1:-}" ]; then
        echo
        echo "The macOS package is still the one of build $1."
    fi
}

published=$(gh release view "$tag" --repo "$repo" --json name --jq .name 2>/dev/null || true)

case "$mode" in
release)
    rm -f "$assets"/*macos*.dmg
    mac=""
    if gh release download "$tag" --repo "$repo" --pattern '*macos*.dmg' --dir "$assets" 2>/dev/null; then
        plain="$assets/OpenLumiere-macos-arm64.dmg"
        if [ -f "$plain" ]; then
            mv "$plain" "$assets/OpenLumiere-dev.${published##*+dev.}-macos-arm64.dmg"
        fi
        mac=$(basename "$(ls "$assets"/*macos*.dmg | head -1)" | grep -oP 'dev\.\K[0-9]+')
    fi
    (cd "$assets" && sha256sum OpenLumiere-* > SHA256SUMS)
    gh release delete "$tag" --repo "$repo" --cleanup-tag --yes || true
    gh release create "$tag" "$assets"/* --repo "$repo" --target "$GITHUB_SHA" \
        --prerelease --latest=false --title "$title" --notes "$(notes "$mac")"
    ;;
macos)
    if [ "$published" != "$title" ]; then
        echo "the release is now \"$published\", not \"$title\": leaving it alone"
        exit 0
    fi
    dmg="$assets/OpenLumiere-macos-arm64.dmg"
    test -f "$dmg"
    work=$(mktemp -d)
    gh release download "$tag" --repo "$repo" --pattern SHA256SUMS --dir "$work"
    { grep -v 'macos' "$work/SHA256SUMS"; (cd "$assets" && sha256sum OpenLumiere-macos-arm64.dmg); } > "$work/new"
    mv "$work/new" "$work/SHA256SUMS"
    gh release upload "$tag" "$dmg" "$work/SHA256SUMS" --repo "$repo" --clobber
    gh release view "$tag" --repo "$repo" --json assets --jq '.assets[].name' \
        | { grep -P 'dev\.[0-9]+-macos' || true; } \
        | while read -r old; do gh release delete-asset "$tag" "$old" --repo "$repo" --yes; done
    gh release edit "$tag" --repo "$repo" --notes "$(notes)"
    ;;
*)
    echo "unknown mode: $mode" >&2
    exit 2
    ;;
esac
