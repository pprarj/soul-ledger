# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 Awrawra
cmake_minimum_required(VERSION 3.21)

project(
    SoulLedger
    VERSION 1.3.7
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h"
    @ONLY
)

add_library(SoulLedgerCore STATIC
    src/core/SoulGem.cpp
    src/core/EnchantTarget.cpp
    src/core/EnchantSelection.cpp
    src/core/InventoryUnits.cpp
    src/core/AllocationPolicy.cpp
    src/core/Grouping.cpp
    src/core/Preview.cpp
    src/core/Queue.cpp
    src/core/NameTemplate.cpp
    src/core/NameSeed.cpp
    src/core/Hotkey.cpp
    src/core/Toml.cpp
    src/core/Config.cpp
    src/core/ConfigLoader.cpp
)
target_compile_features(SoulLedgerCore PUBLIC cxx_std_23)
target_include_directories(SoulLedgerCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

add_executable(SoulLedgerTests
    tests/main.cpp
    tests/test_allocation_policy.cpp
    tests/test_enchant_target.cpp
    tests/test_enchant_selection.cpp
    tests/test_inventory_units.cpp
    tests/test_best_enchantment_log.cpp
    tests/test_grouping.cpp
    tests/test_preview.cpp
    tests/test_queue.cpp
    tests/test_name_template.cpp
    tests/test_name_seed.cpp
    tests/test_hotkey.cpp
    tests/test_toml.cpp
    tests/test_config_loader.cpp
)
target_link_libraries(SoulLedgerTests PRIVATE SoulLedgerCore)
target_compile_features(SoulLedgerTests PRIVATE cxx_std_23)

enable_testing()
add_test(NAME SoulLedgerTests COMMAND SoulLedgerTests)

add_executable(SoulLedgerUiStateLogTests tests/test_ui_state_log.cpp)
target_link_libraries(SoulLedgerUiStateLogTests PRIVATE SoulLedgerCore)
target_compile_features(SoulLedgerUiStateLogTests PRIVATE cxx_std_23)
add_test(NAME SoulLedgerUiStateLogTests COMMAND SoulLedgerUiStateLogTests)

add_executable(SoulLedgerViewportTests tests/test_list_viewport.cpp)
target_include_directories(SoulLedgerViewportTests PRIVATE include)
target_compile_features(SoulLedgerViewportTests PRIVATE cxx_std_23)
add_test(NAME SoulLedgerViewportTests COMMAND SoulLedgerViewportTests)

add_executable(SoulLedgerCompactLayoutTests tests/test_compact_layout.cpp)
target_include_directories(SoulLedgerCompactLayoutTests PRIVATE include)
target_compile_features(SoulLedgerCompactLayoutTests PRIVATE cxx_std_23)
add_test(NAME SoulLedgerCompactLayoutTests COMMAND SoulLedgerCompactLayoutTests)

set(BUILD_TESTS OFF CACHE BOOL "Disable CommonLibSSE-NG tests in consumer" FORCE)

set(ENABLE_SKYRIM_VR OFF CACHE BOOL "Soul Ledger does not target VR" FORCE)

set(SOULLEDGER_COMMONLIB_PACKAGE "" CACHE PATH "Verified local CommonLibSSE package (optional)")
if(SOULLEDGER_COMMONLIB_PACKAGE)
    find_package(spdlog CONFIG REQUIRED)
    find_package(directxtk CONFIG REQUIRED)
    find_package(CommonLibSSE CONFIG REQUIRED PATHS "${SOULLEDGER_COMMONLIB_PACKAGE}" NO_DEFAULT_PATH)
else()
    add_subdirectory(extern/commonlibsse-ng EXCLUDE_FROM_ALL)
endif()

include(extern/commonlibsse-ng/cmake/CommonLibSSE.cmake)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    AUTHOR "Awrawra"
    SOURCES
        src/plugin.cpp
        src/PluginDeclaration.cpp
        src/engine/Log.cpp
        src/engine/AppConfig.cpp
        src/engine/ConfigLoader.cpp
        src/engine/HotkeyModule.cpp
        src/engine/PlayerInventory.cpp
        src/engine/InventoryModule.cpp
        src/engine/UnitInventory.cpp
        src/engine/EnchantmentModule.cpp
        src/engine/SoulGemModule.cpp
        src/engine/EnchantExecutor.cpp
        src/engine/EnchantValue.cpp
        src/engine/PanelState.cpp
        src/engine/PanelModule.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/SKSEMenuFramework"
)

get_target_property(soulledger_sources ${PROJECT_NAME} SOURCES)
list(REMOVE_ITEM soulledger_sources "${CMAKE_CURRENT_BINARY_DIR}/__${PROJECT_NAME}Plugin.cpp")
set_target_properties(${PROJECT_NAME} PROPERTIES SOURCES "${soulledger_sources}")

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)

target_link_libraries(${PROJECT_NAME} PRIVATE
    SoulLedgerCore
)

if(MSVC)
    target_link_options(${PROJECT_NAME} PRIVATE "/Brepro")
endif()

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)

option(SOULLEDGER_ENABLE_DEPLOY "Copy the DLL and default TOML to a chosen mod folder" OFF)
set(SOULLEDGER_OUTPUT_FOLDER "" CACHE PATH "Explicit SKSE/Plugins destination when deploy is enabled")
if(SOULLEDGER_ENABLE_DEPLOY AND NOT SOULLEDGER_OUTPUT_FOLDER)
    message(FATAL_ERROR "Deploy requires an explicit SOULLEDGER_OUTPUT_FOLDER")
endif()

if(SOULLEDGER_ENABLE_DEPLOY)
    message(STATUS "DLL deploy folder: ${SOULLEDGER_OUTPUT_FOLDER}")
    add_custom_command(
        TARGET ${PROJECT_NAME}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SOULLEDGER_OUTPUT_FOLDER}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:${PROJECT_NAME}>" "${SOULLEDGER_OUTPUT_FOLDER}"
        VERBATIM
    )

    add_custom_command(
        TARGET ${PROJECT_NAME}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/../SKSE/Plugins/SoulLedger.toml" "${SOULLEDGER_OUTPUT_FOLDER}"
        VERBATIM
    )
endif()
