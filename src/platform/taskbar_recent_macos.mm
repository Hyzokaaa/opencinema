// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "taskbar_recent.h"

#import <AppKit/AppKit.h>

namespace ol {

namespace {

// The Dock lists the app's recent documents by itself (the video types are
// declared in Info.plist); picking one arrives as a QFileOpenEvent.
class MacTaskbarRecent final : public ITaskbarRecent
{
public:
    void setRecent(const QList<RecentMedia> &items, const QString &) override
    {
        @autoreleasepool {
            NSDocumentController *documents = [NSDocumentController sharedDocumentController];
            [documents clearRecentDocuments:nil];
            // Oldest first, so the newest ends on top.
            for (auto it = items.crbegin(); it != items.crend(); ++it) {
                if (it->location.contains(QLatin1String("://")))
                    continue;
                [documents noteNewRecentDocumentURL:[NSURL fileURLWithPath:it->location.toNSString()]];
            }
        }
    }
};

} // namespace

std::unique_ptr<ITaskbarRecent> createTaskbarRecent()
{
    return std::make_unique<MacTaskbarRecent>();
}

} // namespace ol
