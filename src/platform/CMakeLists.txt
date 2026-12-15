# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Operating system services behind core interfaces: one source per system.
find_package(Qt6 REQUIRED COMPONENTS Network)

qt_add_library(oc_platform STATIC
    power_inhibitor.h
    release_feed.h release_feed_github.cpp
)
target_include_directories(oc_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(oc_platform PUBLIC oc_core PRIVATE Qt6::Network)

if(WIN32)
    target_sources(oc_platform PRIVATE power_inhibitor_windows.cpp)
elseif(APPLE)
    target_sources(oc_platform PRIVATE power_inhibitor_macos.cpp)
    target_link_libraries(oc_platform PRIVATE "-framework IOKit" "-framework CoreFoundation")
else()
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_sources(oc_platform PRIVATE power_inhibitor_linux.cpp)
    target_link_libraries(oc_platform PRIVATE Qt6::DBus)
endif()
