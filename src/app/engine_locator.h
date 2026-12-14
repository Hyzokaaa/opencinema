// SPDX-FileCopyrightText: 2026 The OpenCinema Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "engine_client.h"

#include <optional>

namespace oc {

// The SubHunter engine: OC_SUBTITLE_ENGINE (a command line, for development,
// e.g. "python -m subhunter.engine"), else a "subhunter-engine" folder next
// to the executable (Windows, Flatpak) or in the bundle's Resources (macOS),
// else one on PATH. None: no online search.
std::optional<EngineCommand> findSubtitleEngine();

} // namespace oc
