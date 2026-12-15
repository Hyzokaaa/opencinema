# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Composition root: the only target that links every layer.
qt_add_executable(opencinema
    main.cpp
    logging.h logging.cpp
    data_paths.h data_paths.cpp
    engine_locator.h engine_locator.cpp
    file_open_filter.h file_open_filter.cpp
    stay_on_top.h stay_on_top.cpp
    self_test.h self_test.cpp
)

target_link_libraries(opencinema PRIVATE
    Qt6::Gui Qt6::Qml Qt6::Quick
    oc_core
    oc_rpc
    oc_platform
    oc_backend_mpv oc_backend_mpvplugin
    oc_ui_vm oc_ui_vmplugin
    oc_ui_qml oc_ui_qmlplugin
)

target_compile_definitions(opencinema PRIVATE OC_VERSION="${OC_VERSION}")

# X11: "stay on top" asks the window manager directly (stay_on_top.cpp).
if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XCB IMPORTED_TARGET xcb)
    if(XCB_FOUND)
        target_link_libraries(opencinema PRIVATE PkgConfig::XCB)
        target_compile_definitions(opencinema PRIVATE OC_HAVE_XCB)
    endif()
endif()

# Translations (i18n/*.ts, kept up to date by scripts/update-translations.py),
# compiled and embedded under :/i18n.
file(GLOB OC_TS_FILES "${PROJECT_SOURCE_DIR}/i18n/*.ts")
qt_add_lrelease(TS_FILES ${OC_TS_FILES} QM_FILES_OUTPUT_VARIABLE OC_QM_FILES)
qt_add_resources(opencinema translations PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${OC_QM_FILES})

# Windows: no console window behind the player (main.cpp reattaches to the
# parent terminal when there is one); the icon of the .exe.
set_target_properties(opencinema PROPERTIES WIN32_EXECUTABLE TRUE)
if(WIN32)
    target_sources(opencinema PRIVATE ${PROJECT_SOURCE_DIR}/packaging/windows/opencinema.rc)
endif()

# Window icon.
qt_add_resources(opencinema icons PREFIX /icons BASE ${PROJECT_SOURCE_DIR}/packaging/icons
    FILES ${PROJECT_SOURCE_DIR}/packaging/icons/opencinema-256.png)

# macOS: an .app bundle (macdeployqt turns it into the dmg in CI).
set(OC_ICNS ${PROJECT_SOURCE_DIR}/packaging/icons/OpenCinema.icns)
set_source_files_properties(${OC_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
if(APPLE)
    target_sources(opencinema PRIVATE ${OC_ICNS})
endif()
set_target_properties(opencinema PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in
    MACOSX_BUNDLE_ICON_FILE OpenCinema.icns
    MACOSX_BUNDLE_BUNDLE_NAME OpenCinema
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.hyzokaaa.OpenCinema
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
if(APPLE)
    set_target_properties(opencinema PROPERTIES OUTPUT_NAME OpenCinema)
endif()

install(TARGETS opencinema RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)

# Linux desktop integration: launcher, "Open with" for videos, icon, store data.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/linux/io.github.hyzokaaa.OpenCinema.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/linux/io.github.hyzokaaa.OpenCinema.metainfo.xml
            DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/icons/io.github.hyzokaaa.OpenCinema.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    # Small sizes use the simplified drawing (fewer, thicker lines).
    foreach(size 16 24 32)
        install(FILES ${PROJECT_SOURCE_DIR}/packaging/icons/opencinema-${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME io.github.hyzokaaa.OpenCinema.png)
    endforeach()
endif()
