# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Composition root: the only target that links every layer.
qt_add_executable(openlumiere
    main.cpp
    logging.h logging.cpp
    data_paths.h data_paths.cpp
    engine_locator.h engine_locator.cpp
    file_open_filter.h file_open_filter.cpp
    stay_on_top.h stay_on_top.cpp
    open_popups.h open_popups.cpp
    self_test.h self_test.cpp
    thumbnail_image_provider.h
)

target_link_libraries(openlumiere PRIVATE
    Qt6::Gui Qt6::Qml Qt6::Quick
    ol_core
    ol_rpc
    ol_platform
    ol_backend_mpv ol_backend_mpvplugin
    ol_ui_vm ol_ui_vmplugin
    ol_ui_qml ol_ui_qmlplugin
)

target_compile_definitions(openlumiere PRIVATE OL_VERSION="${OL_VERSION}" OL_APP_ID="${OL_APP_ID}"
                                                OL_APP_NAME="${OL_APP_NAME}")

# X11: "stay on top" asks the window manager directly (stay_on_top.cpp).
if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XCB IMPORTED_TARGET xcb)
    if(XCB_FOUND)
        target_link_libraries(openlumiere PRIVATE PkgConfig::XCB)
        target_compile_definitions(openlumiere PRIVATE OL_HAVE_XCB)
    endif()
endif()

# Translations (i18n/*.ts, kept up to date by scripts/update-translations.py),
# compiled and embedded under :/i18n.
file(GLOB OL_TS_FILES "${PROJECT_SOURCE_DIR}/i18n/*.ts")
qt_add_lrelease(TS_FILES ${OL_TS_FILES} QM_FILES_OUTPUT_VARIABLE OL_QM_FILES)
qt_add_resources(openlumiere translations PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${OL_QM_FILES})

# Windows: no console window behind the player (main.cpp reattaches to the
# parent terminal when there is one); the icon of the .exe.
set_target_properties(openlumiere PROPERTIES WIN32_EXECUTABLE TRUE)
if(WIN32)
    target_sources(openlumiere PRIVATE ${PROJECT_SOURCE_DIR}/packaging/windows/openlumiere.rc)
endif()

# Window icon.
qt_add_resources(openlumiere icons PREFIX /icons BASE ${PROJECT_SOURCE_DIR}/packaging/icons
    FILES ${PROJECT_SOURCE_DIR}/packaging/icons/openlumiere-256.png)

# macOS: an .app bundle (macdeployqt turns it into the dmg in CI).
set(OL_ICNS ${PROJECT_SOURCE_DIR}/packaging/icons/OpenLumiere.icns)
set_source_files_properties(${OL_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
if(APPLE)
    target_sources(openlumiere PRIVATE ${OL_ICNS})
endif()
set_target_properties(openlumiere PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in
    MACOSX_BUNDLE_ICON_FILE OpenLumiere.icns
    MACOSX_BUNDLE_BUNDLE_NAME OpenLumiere
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.hyzokaaa.OpenLumiere
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
if(APPLE)
    set_target_properties(openlumiere PROPERTIES OUTPUT_NAME OpenLumiere)
endif()

install(TARGETS openlumiere RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)

# Linux desktop integration: launcher, "Open with" for videos, icon, store data.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    # Named after the application id (the experimental build has its own).
    configure_file(${PROJECT_SOURCE_DIR}/packaging/linux/openlumiere.desktop.in
                   ${CMAKE_CURRENT_BINARY_DIR}/${OL_APP_ID}.desktop @ONLY)
    configure_file(${PROJECT_SOURCE_DIR}/packaging/linux/openlumiere.metainfo.xml.in
                   ${CMAKE_CURRENT_BINARY_DIR}/${OL_APP_ID}.metainfo.xml @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${OL_APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${OL_APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/icons/${OL_APP_ID}.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    # Small sizes use the simplified drawing (fewer, thicker lines).
    foreach(size 16 24 32)
        install(FILES ${PROJECT_SOURCE_DIR}/packaging/icons/openlumiere-${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME ${OL_APP_ID}.png)
    endforeach()
endif()
