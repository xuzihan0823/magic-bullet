add_library(moonveil_core game.cpp)
target_include_directories(moonveil_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" ${RAYLIB_INCLUDE_DIRS})

# Build a small CJK atlas from just the characters used by the game.
set(font_sources game.cpp view.cpp menus.cpp battle.cpp main.cpp)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${font_sources})
set(glyphs "")
foreach(src IN LISTS font_sources)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/${src}" code)
    string(REGEX REPLACE "[ -~\n\r\t]" "" chars "${code}")
    string(APPEND glyphs "${chars}")
endforeach()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/glyphs.h"
     CONTENT "constexpr char glyphs[] = \"${glyphs}\";\n")

set(sprites "${PROJECT_SOURCE_DIR}/assets/character_and_spell.png"
            "${PROJECT_SOURCE_DIR}/assets/enemies.png")
add_executable(moonveil MACOSX_BUNDLE main.cpp view.cpp scenery.cpp battle.cpp menus.cpp audio.cpp ${sprites})
target_include_directories(moonveil PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(moonveil PRIVATE moonveil_core)
set_target_properties(moonveil PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(APPLE)
    target_sources(moonveil PRIVATE "${PROJECT_SOURCE_DIR}/assets/moonveil.icns")
    set_source_files_properties("${PROJECT_SOURCE_DIR}/assets/moonveil.icns" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    set_source_files_properties(${sprites} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources/assets")
    # A non-ASCII executable name crashes CFBundle lookup during GLFW startup on macOS 27.3.
    set_target_properties(moonveil PROPERTIES OUTPUT_NAME "Moonveil"
        MACOSX_BUNDLE_BUNDLE_NAME "月隐花阵" MACOSX_BUNDLE_GUI_IDENTIFIER "local.moonveil.game"
        MACOSX_BUNDLE_ICON_FILE "moonveil.icns"
        MACOSX_BUNDLE_BUNDLE_VERSION "1" MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0")
    find_file(RAYLIB_ARCHIVE libraylib.a HINTS ${RAYLIB_LIBRARY_DIRS})
endif()

if(APPLE AND RAYLIB_ARCHIVE)
    target_link_libraries(moonveil PRIVATE "${RAYLIB_ARCHIVE}" "-framework Cocoa"
        "-framework OpenGL" "-framework IOKit" "-framework CoreVideo" "-framework QuartzCore")
else()
    target_link_libraries(moonveil PRIVATE PkgConfig::RAYLIB)
endif()

if(NOT APPLE)
    add_custom_command(TARGET moonveil POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:moonveil>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${sprites} "$<TARGET_FILE_DIR:moonveil>/assets")
endif()
