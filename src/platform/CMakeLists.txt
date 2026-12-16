# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Operating system services behind core interfaces: one source per system.
find_package(Qt6 REQUIRED COMPONENTS Network)

qt_add_library(ol_platform STATIC
    power_inhibitor.h
    taskbar_recent.h
    release_feed.h release_feed_github.cpp
    single_window.h single_window.cpp
    update_installer.h
)
target_include_directories(ol_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ol_platform PUBLIC ol_core Qt6::Network)

if(WIN32)
    target_sources(ol_platform PRIVATE power_inhibitor_windows.cpp taskbar_recent_windows.cpp
        update_installer_windows.cpp)
    target_link_libraries(ol_platform PRIVATE ole32 shell32 propsys)
    # Swaps a portable copy's folder for the new one after the app quits.
    qt_add_resources(ol_platform "platform_scripts" PREFIX "/platform" FILES portable_update.ps1)
elseif(APPLE)
    target_sources(ol_platform PRIVATE power_inhibitor_macos.cpp taskbar_recent_macos.mm
        update_installer_none.cpp)
    target_link_libraries(ol_platform PRIVATE "-framework IOKit" "-framework CoreFoundation" "-framework AppKit")
else()
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_sources(ol_platform PRIVATE power_inhibitor_linux.cpp taskbar_recent_linux.cpp
        update_installer_linux.cpp)
    target_link_libraries(ol_platform PRIVATE Qt6::DBus)
endif()
