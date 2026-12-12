# ---------------------------------------------------------------------------
# MagicTower -- 50-floor magic tower
# ---------------------------------------------------------------------------
# Core is compiled as its own static library and must never include SFML.
# The CLI balance checker and the unit tests link this target only.
find_package(nlohmann_json CONFIG REQUIRED)

add_library(MagicTowerCore STATIC
    src/Core/Battle.cpp
    src/Core/Content.cpp
    src/Core/GameState.cpp
    src/Core/Level.cpp
    src/Core/LevelLoader.cpp
    src/Core/Player.cpp
)

target_include_directories(MagicTowerCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(MagicTowerCore PUBLIC nlohmann_json::nlohmann_json)

add_executable(MagicTower
    src/main.cpp
    src/View/TileRenderer.cpp
    src/View/HudRenderer.cpp
)

target_link_libraries(MagicTower PRIVATE
    MagicTowerCore
    SFML::Graphics
    SFML::Audio
)

# Headless tests: no window, no graphics target.
add_executable(magictower_core_tests tests/CoreTests.cpp)
target_link_libraries(magictower_core_tests PRIVATE MagicTowerCore)
target_compile_definitions(magictower_core_tests PRIVATE
    MAGICTOWER_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)
add_test(NAME magictower_core COMMAND magictower_core_tests)

if(MSVC)
    foreach(game_target MagicTowerCore MagicTower magictower_core_tests)
        target_compile_options(${game_target} PRIVATE /W4 /permissive- /utf-8)
        target_compile_definitions(${game_target} PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
    endforeach()
endif()

# Assets stay next to the executable; vcpkg deploys the runtime DLLs itself
# (VCPKG_APPLOCAL_DEPS).
add_custom_command(TARGET MagicTower POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:MagicTower>/assets"
    COMMENT "Copying MagicTower assets"
)