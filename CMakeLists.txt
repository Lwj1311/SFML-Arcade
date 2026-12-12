cmake_minimum_required(VERSION 3.21)

project(SFMLArcade VERSION 1.0.0 LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language settings (shared by every game in this repo)
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# SFML 3.1.0 from the vcpkg classic install tree
# ---------------------------------------------------------------------------
# CMakePresets.json injects the vcpkg toolchain and points CMAKE_PREFIX_PATH at
# %VCPKG_ROOT%/installed/x64-windows, so config mode resolves SFMLConfig.cmake
# there. Dynamic vs. static linkage is decided by the vcpkg triplet
# (x64-windows -> DLLs), so SFML_STATIC_LIBRARIES must not be set here.
find_package(SFML 3.1.0 CONFIG REQUIRED COMPONENTS System Window Graphics Audio Main)

# ---------------------------------------------------------------------------
# Games
# ---------------------------------------------------------------------------
# Each game is its own executable, built into the same output directory.
# They never share translation units, so class/story names may collide freely;
# they only share the SFML targets and the build configuration.
enable_testing()
add_subdirectory(Snake)
add_subdirectory(ZombieShooter)
add_subdirectory(Han)
add_subdirectory(MagicTower)