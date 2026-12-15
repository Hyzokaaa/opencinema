// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i_release_feed.h"

#include <memory>

namespace ol {

// OpenLumière's releases on GitHub, read over HTTPS. Sends nothing but the
// request itself (the user agent names the app and its version).
std::unique_ptr<IReleaseFeed> createReleaseFeed();

} // namespace ol
