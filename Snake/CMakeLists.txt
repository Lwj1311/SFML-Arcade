# ---------------------------------------------------------------------------
# NeonSnake
# ---------------------------------------------------------------------------
add_executable(NeonSnake
    src/main.cpp
    src/Game.cpp
    src/Snake.cpp
    src/SoundBank.cpp
)

target_include_directories(NeonSnake PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(NeonSnake PRIVATE
    SFML::Graphics
    SFML::Audio
)

if(MSVC)
    target_compile_options(NeonSnake PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(NeonSnake PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
endif()

# Assets stay in their own folder next to the executable; vcpkg deploys the
# runtime DLLs itself (VCPKG_APPLOCAL_DEPS).
add_custom_command(TARGET NeonSnake POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:NeonSnake>/assets"
    COMMENT "Copying NeonSnake assets"
)