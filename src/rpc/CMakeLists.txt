# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later

# Talking to helper processes (the SubHunter engine) over JSON-RPC.
# QtCore only; implements interfaces from core.
qt_add_library(ol_rpc STATIC
    json_rpc_peer.h json_rpc_peer.cpp
    engine_client.h engine_client.cpp
)

target_include_directories(ol_rpc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ol_rpc PUBLIC ol_core Qt6::Core)
