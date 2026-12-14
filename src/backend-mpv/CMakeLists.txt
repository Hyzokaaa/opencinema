# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Only library allowed to include <mpv/*.h>.
qt_add_library(oc_backend_mpv STATIC)

qt_add_qml_module(oc_backend_mpv
    URI OpenCinema.Video
    VERSION 1.0
    SOURCES
        mpv_handle.h mpv_handle.cpp
        mpv_backend.h mpv_backend.cpp
        mpv_video_item.h mpv_video_item.cpp
)

target_include_directories(oc_backend_mpv PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(oc_backend_mpv
    PUBLIC oc_core
    PRIVATE Qt6::Gui Qt6::Quick Qt6::OpenGL oc_mpv
)
