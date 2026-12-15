# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.28)

project(OpenCinema
    VERSION 0.1.0
    DESCRIPTION "Desktop video player built on libmpv"
    LANGUAGES CXX)

# Pre-release label shown with the version ("-beta.1"); empty for a final
# release. The release command keeps it and the tag in step.
set(OC_VERSION_SUFFIX "-beta.2")
set(OC_VERSION "${PROJECT_VERSION}${OC_VERSION_SUFFIX}")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)

# Executables (app and tests) in one place. Also avoids a clash between the
# "opencinema" binary and QML module "OpenCinema/" directories on
# case-insensitive file systems (macOS).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(OC_BUILD_TESTS "Build the test suite" ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick OpenGL Sql Test QuickTest LinguistTools)
qt_standard_project_setup(REQUIRES 6.8)

# libmpv: pkg-config on Linux/macOS; on Windows point MPV_DIR at an
# unpacked dev package (include/mpv/*.h plus an import library).
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(MPV IMPORTED_TARGET mpv>=2.3)
endif()
if(TARGET PkgConfig::MPV)
    add_library(oc_mpv ALIAS PkgConfig::MPV)
else()
    find_path(MPV_INCLUDE_DIR mpv/client.h HINTS "${MPV_DIR}/include" REQUIRED)
    find_library(MPV_LIBRARY NAMES mpv libmpv HINTS "${MPV_DIR}/lib" "${MPV_DIR}" REQUIRED)
    add_library(oc_mpv UNKNOWN IMPORTED)
    set_target_properties(oc_mpv PROPERTIES
        IMPORTED_LOCATION "${MPV_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${MPV_INCLUDE_DIR}")
endif()

add_subdirectory(src/core)
add_subdirectory(src/rpc)
add_subdirectory(src/backend-mpv)
add_subdirectory(src/platform)
add_subdirectory(src/ui/vm)
add_subdirectory(src/ui/qml)
add_subdirectory(src/app)

if(OC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
