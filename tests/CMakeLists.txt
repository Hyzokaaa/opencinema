# SPDX-FileCopyrightText: 2026 The OpenCinema Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# In-memory fakes implementing the real core interfaces.
qt_add_library(oc_test_fakes STATIC
    fakes/fake_player_backend.h fakes/fake_player_backend.cpp
    fakes/fake_subtitle_engine.h fakes/fake_subtitle_engine.cpp
    fakes/fake_power_inhibitor.h
    fakes/fake_release_feed.h
)
target_include_directories(oc_test_fakes PUBLIC fakes)
target_link_libraries(oc_test_fakes PUBLIC oc_core)

function(oc_add_test name source)
    qt_add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

# Unit: core and view-models with fakes.
oc_add_test(tst_player_state unit/tst_player_state.cpp oc_core)
oc_add_test(tst_player_vm unit/tst_player_vm.cpp oc_ui_vm oc_test_fakes)
oc_add_test(tst_action_registry unit/tst_action_registry.cpp oc_core)
oc_add_test(tst_keymap unit/tst_keymap.cpp oc_core)
oc_add_test(tst_playback_actions unit/tst_playback_actions.cpp oc_core oc_test_fakes)
oc_add_test(tst_ui_vm unit/tst_ui_vm.cpp oc_ui_vm)
# Searches the compiled translations the app embeds.
oc_add_test(tst_settings_vm unit/tst_settings_vm.cpp oc_ui_vm)
target_compile_definitions(tst_settings_vm PRIVATE QM_DIR="${CMAKE_BINARY_DIR}/src/app")
add_dependencies(tst_settings_vm opencinema)
oc_add_test(tst_media_identifier unit/tst_media_identifier.cpp oc_core)
oc_add_test(tst_history_store unit/tst_history_store.cpp oc_core)
oc_add_test(tst_last_session unit/tst_last_session.cpp oc_core)
oc_add_test(tst_resume_service unit/tst_resume_service.cpp oc_core oc_test_fakes)
oc_add_test(tst_folder_playlist unit/tst_folder_playlist.cpp oc_core oc_test_fakes)
oc_add_test(tst_sleep_guard unit/tst_sleep_guard.cpp oc_core oc_test_fakes)
oc_add_test(tst_app_version unit/tst_app_version.cpp oc_core)
oc_add_test(tst_update_checker unit/tst_update_checker.cpp oc_core oc_test_fakes)
oc_add_test(tst_subtitle_service unit/tst_subtitle_service.cpp oc_core oc_test_fakes)
oc_add_test(tst_settings unit/tst_settings.cpp oc_core oc_test_fakes)

oc_add_test(tst_json_rpc_peer unit/tst_json_rpc_peer.cpp oc_rpc)

# Stand-in for the SubHunter engine (same protocol), for EngineClient tests.
qt_add_executable(fake_engine fake_engine/fake_engine.cpp)
target_link_libraries(fake_engine PRIVATE Qt6::Core)
oc_add_test(tst_engine_client integration/tst_engine_client.cpp oc_rpc)
add_dependencies(tst_engine_client fake_engine)
target_compile_definitions(tst_engine_client PRIVATE FAKE_ENGINE_PATH="$<TARGET_FILE:fake_engine>")

# Integration: real libmpv, headless.
oc_add_test(tst_mpv_backend integration/tst_mpv_backend.cpp oc_backend_mpv)
set_tests_properties(tst_mpv_backend PROPERTIES TIMEOUT 120)
oc_add_test(tst_media_suite integration/tst_media_suite.cpp oc_backend_mpv)
set_tests_properties(tst_media_suite PROPERTIES TIMEOUT 600)

# QML components over the real view-models and the fake backend. Offscreen,
# no display needed.
qt_add_executable(tst_qml qml/tst_qml.cpp)
target_link_libraries(tst_qml PRIVATE
    Qt6::QuickTest Qt6::Qml Qt6::Quick
    oc_test_fakes
    oc_backend_mpv oc_backend_mpvplugin
    oc_ui_vm oc_ui_vmplugin
    oc_ui_qml oc_ui_qmlplugin
)
target_compile_definitions(tst_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
                                           QM_DIR="${CMAKE_BINARY_DIR}/src/app")
add_dependencies(tst_qml opencinema)
add_test(NAME tst_qml COMMAND tst_qml)
set_tests_properties(tst_qml PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
