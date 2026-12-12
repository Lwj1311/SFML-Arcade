# ---------------------------------------------------------------------------
# ZombieShooter
# ---------------------------------------------------------------------------
add_executable(ZombieShooter WIN32
    src/main.cpp
    src/Game.cpp
    src/AssetManager.cpp
    src/Effects.cpp
    src/Player.cpp
    src/Zombie.cpp
)

target_include_directories(ZombieShooter PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(ZombieShooter PRIVATE
    SFML::Graphics
    SFML::Audio
)

# WIN32 executable has no console subsystem, so the entry point is WinMain.
# SFML::Main provides the WinMain wrapper that forwards to int main().
if(WIN32 AND TARGET SFML::Main)
    target_link_libraries(ZombieShooter PRIVATE SFML::Main)
endif()

if(MSVC)
    target_compile_options(ZombieShooter PRIVATE /W3 /permissive- /utf-8)
    target_compile_definitions(ZombieShooter PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
endif()

foreach(asset_dir graphics sound fonts)
    add_custom_command(TARGET ZombieShooter POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/${asset_dir}"
                "$<TARGET_FILE_DIR:ZombieShooter>/${asset_dir}"
        COMMENT "Copying ZombieShooter ${asset_dir}"
    )
endforeach()