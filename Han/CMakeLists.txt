# ---------------------------------------------------------------------------
# 悬泉渡 (XuanquanDu) — narrative prototype on SFML 3.1.0
# ---------------------------------------------------------------------------
# Builds standalone as its own project, and also works as a subdirectory of
# the SFML-Arcade repo (where the parent supplies project() and find_package).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.21)
    project(XuanquanDu VERSION 0.1.0 LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SFML and nlohmann_json both come from the vcpkg classic install tree:
# CMakePresets.json injects the toolchain and points CMAKE_PREFIX_PATH at
# %VCPKG_ROOT%/installed/x64-windows.
find_package(nlohmann_json CONFIG REQUIRED)

option(HAN_BUILD_TESTS "Build headless narrative tests" ON)
option(HAN_ENABLE_SFML "Build the SFML client layer" ON)
set(HAN_DATA_DIR "assets/data/narrative"
    CACHE PATH "Chapter data directory compiled into han_client")
set(HAN_ASSET_DIR "game-assets"
    CACHE PATH "Art asset root compiled into han_client")

# ---------------------------------------------------------------------------
# Narrative core (headless, no SFML)
# ---------------------------------------------------------------------------
add_library(han_narrative STATIC
    src/narrative/narrative_state.cpp
    src/narrative/condition.cpp
    src/narrative/effects.cpp
    src/narrative/quest_system.cpp
    src/narrative/dialogue.cpp
    src/narrative/session.cpp
    src/narrative/validator.cpp
)

target_include_directories(han_narrative PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(han_narrative PUBLIC nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(han_narrative PRIVATE /W4 /utf-8 /permissive-)
else()
    target_compile_options(han_narrative PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(HAN_BUILD_TESTS)
    enable_testing()

    add_executable(han_narrative_tests
        tests/test_main.cpp
        tests/narrative_tests.cpp
    )
    target_link_libraries(han_narrative_tests PRIVATE han_narrative)

    if(MSVC)
        target_compile_options(han_narrative_tests PRIVATE /utf-8)
    endif()

    target_compile_definitions(han_narrative_tests PRIVATE
        HAN_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/data/narrative"
    )

    add_test(NAME narrative COMMAND han_narrative_tests)
endif()

# ---------------------------------------------------------------------------
# SFML client
# ---------------------------------------------------------------------------
if(HAN_ENABLE_SFML)
    find_package(SFML 3.1.0 CONFIG REQUIRED COMPONENTS System Window Graphics Audio)

    add_executable(han_client
        src/app/main.cpp
        src/ui/dialogue_screen.cpp
        src/ui/title_screen.cpp
    )
    target_link_libraries(han_client PRIVATE han_narrative SFML::Graphics SFML::Audio)

    if(MSVC)
        target_compile_options(han_client PRIVATE /W4 /utf-8 /permissive-)
        target_compile_definitions(han_client PRIVATE NOMINMAX)
    endif()

    target_compile_definitions(han_client PRIVATE
        HAN_DATA_DIR="${HAN_DATA_DIR}"
        HAN_ASSET_DIR="${HAN_ASSET_DIR}"
    )

    # Ship runtime files next to the executable so build/debug, build/release
    # and the packaged zip all keep the same layout.
    set(HAN_DATA_DIR_SRC "${HAN_DATA_DIR}")
    if(NOT IS_ABSOLUTE "${HAN_DATA_DIR_SRC}")
        set(HAN_DATA_DIR_SRC "${CMAKE_CURRENT_SOURCE_DIR}/${HAN_DATA_DIR_SRC}")
    endif()
    set(HAN_ASSET_DIR_SRC "${HAN_ASSET_DIR}")
    if(NOT IS_ABSOLUTE "${HAN_ASSET_DIR_SRC}")
        set(HAN_ASSET_DIR_SRC "${CMAKE_CURRENT_SOURCE_DIR}/${HAN_ASSET_DIR_SRC}")
    endif()

    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.26")
        set(HAN_COPY_DIR_CMD "${CMAKE_COMMAND}" -E copy_directory_if_different)
    else()
        set(HAN_COPY_DIR_CMD "${CMAKE_COMMAND}" -E copy_directory)
    endif()

    add_custom_command(TARGET han_client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:han_client>/assets/data"
        COMMAND ${HAN_COPY_DIR_CMD} "${HAN_DATA_DIR_SRC}"
            "$<TARGET_FILE_DIR:han_client>/assets/data/narrative"
        COMMAND ${HAN_COPY_DIR_CMD} "${HAN_ASSET_DIR_SRC}"
            "$<TARGET_FILE_DIR:han_client>/game-assets"
        COMMENT "Copying runtime data and assets next to han_client"
        VERBATIM)
endif()