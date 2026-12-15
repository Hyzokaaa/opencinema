// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "engine_client.h"

#include <optional>

namespace ol {

// The SubHunter engine: OL_SUBTITLE_ENGINE (a command line, for development,
// e.g. "python -m subhunter.engine"), else a "subhunter-engine" folder next
// to the executable (Windows, Flatpak) or in the bundle's Resources (macOS),
// else one on PATH. None: no online search.
std::optional<EngineCommand> findSubtitleEngine();

} // namespace ol
