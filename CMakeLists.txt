
cmake_minimum_required(VERSION 3.20)

project(MagicBullet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RAYLIB REQUIRED IMPORTED_TARGET raylib)

add_executable(magic_bullet
    src/main.cpp
    src/Player.cpp
    src/spell_manager.cpp
    src/enemy.cpp
    src/boss_enemy.cpp
    src/enemy_manager.cpp
    src/wave_manager.cpp
    src/upgrade_menu.cpp
    src/menu.cpp
)

target_link_libraries(magic_bullet
    PRIVATE PkgConfig::RAYLIB
)

add_subdirectory(src/moonveil)

include(CTest)
if(BUILD_TESTING)
    add_executable(moonveil_test tests/moonveil_test.cpp)
    target_link_libraries(moonveil_test PRIVATE moonveil_core)
    add_test(NAME moonveil_run COMMAND moonveil_test)
endif()
