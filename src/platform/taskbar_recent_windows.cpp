// SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "taskbar_recent.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QSet>

#include <windows.h>
#include <objbase.h>
#include <propkey.h>
#include <propvarutil.h>
#include <shobjidl.h>
#include <wrl/client.h>

Q_LOGGING_CATEGORY(lcTaskbar, "ol.taskbar")

namespace ol {

namespace {

using Microsoft::WRL::ComPtr;

std::wstring wide(const QString &s)
{
    return s.toStdWString();
}

QString quoted(const QString &path)
{
    return QLatin1Char('"') + QDir::toNativeSeparators(path) + QLatin1Char('"');
}

// A custom category of shortcuts that start the player with the file.
// (The system's own "Recent" category needs the file types registered to
// the app, which the portable zip does not do.)
class WindowsTaskbarRecent final : public ITaskbarRecent
{
public:
    void setRecent(const QList<RecentMedia> &items, const QString &heading) override
    {
        if (FAILED(update(items, heading)))
            qCWarning(lcTaskbar) << "could not update the jump list";
    }

private:
    HRESULT update(const QList<RecentMedia> &items, const QString &heading)
    {
        ComPtr<ICustomDestinationList> list;
        HRESULT hr = CoCreateInstance(CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&list));
        if (FAILED(hr))
            return hr;
        UINT maxSlots = 0;
        ComPtr<IObjectArray> removed;
        if (FAILED(hr = list->BeginList(&maxSlots, IID_PPV_ARGS(&removed))))
            return hr;
        // Entries the user took out of the list must not come back.
        const QSet<QString> refused = arguments(removed.Get());

        ComPtr<IObjectCollection> links;
        if (FAILED(hr = CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER,
                                         IID_PPV_ARGS(&links)))) {
            list->AbortList();
            return hr;
        }
        const QString exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        UINT added = 0;
        for (const RecentMedia &item : items) {
            const QString args = quoted(item.location);
            if (refused.contains(args) || added >= maxSlots)
                continue;
            ComPtr<IShellLinkW> link;
            if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link))))
                continue;
            link->SetPath(wide(exe).c_str());
            link->SetArguments(wide(args).c_str());
            link->SetIconLocation(wide(exe).c_str(), 0);
            link->SetDescription(wide(QDir::toNativeSeparators(item.location)).c_str());
            ComPtr<IPropertyStore> props;
            if (FAILED(link.As(&props)))
                continue;
            const QString title = item.title.isEmpty() ? QFileInfo(item.location).fileName() : item.title;
            PROPVARIANT value;
            if (FAILED(InitPropVariantFromString(wide(title).c_str(), &value)))
                continue;
            props->SetValue(PKEY_Title, value);
            props->Commit();
            PropVariantClear(&value);
            links->AddObject(link.Get());
            ++added;
        }
        if (added > 0) {
            ComPtr<IObjectArray> array;
            if (SUCCEEDED(links.As(&array)))
                list->AppendCategory(wide(heading).c_str(), array.Get());
        }
        return list->CommitList();
    }

    static QSet<QString> arguments(IObjectArray *removed)
    {
        QSet<QString> out;
        UINT count = 0;
        if (!removed || FAILED(removed->GetCount(&count)))
            return out;
        for (UINT i = 0; i < count; ++i) {
            ComPtr<IShellLinkW> link;
            if (FAILED(removed->GetAt(i, IID_PPV_ARGS(&link))))
                continue;
            wchar_t args[MAX_PATH * 2] = {};
            if (SUCCEEDED(link->GetArguments(args, MAX_PATH * 2)))
                out.insert(QString::fromWCharArray(args));
        }
        return out;
    }
};

} // namespace

std::unique_ptr<ITaskbarRecent> createTaskbarRecent()
{
    return std::make_unique<WindowsTaskbarRecent>();
}

} // namespace ol
