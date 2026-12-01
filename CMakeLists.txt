cmake_minimum_required(VERSION 3.24)

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS ON)

project(taller_tp
    VERSION 1.0
    HOMEPAGE_URL "https://github.com/FacundoCot/stardew_valley_tp.git"
    LANGUAGES CXX
    )

set(APP_NAME "stardew_valley_tp" CACHE STRING "Nombre del juego para las carpetas de instalacion")
set(CMAKE_INSTALL_RPATH "$ORIGIN/../lib/${APP_NAME};$ORIGIN")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TALLER_TESTS "Enable / disable tests." ON)
option(GAME_CLIENT "Enable / disable client program." ON)
option(GAME_SERVER "Enable / disable server program." ON)
option(MAP_EDITOR "Enable / disable editor program." ON)
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." ON)

message(CMAKE_CXX_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}")

# Define target: lib common between client, server and editor programs
# HEY TODO XXX: change the name to something that you like
add_library(game_common STATIC)

# add the source files that make the lib
# HEY!! TODO XXX: add more subfolders here
add_subdirectory(common_src/)


# set compiler warnings to the targets
include(cmake/CompilerWarnings.cmake)
set_project_warnings(game_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

# Say where the headers will be found required by library target
# Make this PUBLIC so any dependant linking lib will inherit this
# location (so our dependants will not have to explicitly request this)
target_include_directories(game_common PUBLIC .)

# HEY!! TODO XXX: you need to install some runtime and dev libraries *before*
# compiling the client/editor code.
#
# In xubuntu 24.04 these are:
#
# sudo apt-get install libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth libwavpack1 libwavpack-dev libfreetype-dev wavpack
#

# Install libSDL2 and libSDL2pp (for client or editor)
# HEY!! TODO XXX: add more dependendies (either for client, server or editor)
if(GAME_CLIENT OR MAP_EDITOR)
    include(FetchContent)
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.30.8
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-2.8.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-2.8.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.22.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        libSDL2pp
        OVERRIDE_FIND_PACKAGE
        URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    set(SDL2PP_WITH_IMAGE ON CACHE BOOL "" FORCE)
    set(SDL2PP_WITH_MIXER ON CACHE BOOL "" FORCE)
    set(SDL2PP_WITH_TTF ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
endif()

if(GAME_CLIENT OR GAME_SERVER OR MAP_EDITOR)
    find_package(SDL2 REQUIRED)
    target_link_libraries(game_common PUBLIC SDL2::SDL2)

    include(FetchContent)
    FetchContent_Declare(
        tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.5.1
        OVERRIDE_FIND_PACKAGE
    )
    FetchContent_MakeAvailable(tomlplusplus)
endif()

# Program section
# ---------------
if(GAME_CLIENT)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Multimedia)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia)

    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(game_client)
    set_target_properties(game_client PROPERTIES OUTPUT_NAME stardew_client)

    # Make them depend on game_common lib
    add_dependencies(game_client game_common SDL2pp::SDL2pp)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(client_src)

    set_project_warnings(game_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # add libSDL2pp's headers
    target_include_directories(game_client PRIVATE ${libSDL2pp_SOURCE_DIR} ${Qt${QT_VERSION_MAJOR}_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/client_src)

    # Link the game_common lib target
    target_link_libraries(game_client game_common SDL2pp::SDL2pp Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Multimedia)
endif()

if(GAME_SERVER)
    find_package(nlohmann_json 3.10 CONFIG REQUIRED)

    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(game_server)
    set_target_properties(game_server PROPERTIES OUTPUT_NAME stardew_server)

    # Make them depend on game_common lib
    add_dependencies(game_server game_common)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(server_src)

    set_project_warnings(game_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # Link the game_common lib target
    target_link_libraries(game_server game_common nlohmann_json::nlohmann_json tomlplusplus::tomlplusplus)

    find_package(tomlplusplus CONFIG REQUIRED)
endif()

if(MAP_EDITOR)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    find_package(tomlplusplus CONFIG REQUIRED)

    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(map_editor)
    set_target_properties(map_editor PROPERTIES OUTPUT_NAME stardew_editor)
    
    # Make them depend on game_common lib
    add_dependencies(map_editor game_common SDL2pp::SDL2pp)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(editor)

    set_project_warnings(map_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # add libSDL2pp's headers
    target_include_directories(map_editor PRIVATE ${libSDL2pp_SOURCE_DIR} ${Qt${QT_VERSION_MAJOR}_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/editor) 

    # Link the game_common lib target
    target_link_libraries(map_editor game_common SDL2pp::SDL2pp Qt${QT_VERSION_MAJOR}::Widgets tomlplusplus::tomlplusplus)
endif()


# Testing section
# ---------------

if(TALLER_TESTS)
    enable_testing()
    # Let's use google test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    # (borrowed from https://google.github.io/googletest/quickstart-cmake.html)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    # target for testing
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_tests)

    # HEY!! TODO XXX: I'm assuming that the code under testing is in game_common
    # Change this if you have to.
    add_dependencies(taller_tests game_common)

    # Say where to find the xoz headers
    # HEY!! TODO XXX: add more subfolders here
    target_include_directories(taller_tests PUBLIC .)

    # Add the source files to the taller_tests target
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(tests/)

    # Set the compiler warnings to the tests target (but be a little lesser strict)
    set_project_warnings(taller_tests ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)

    # Say where googletest headers can be found
    target_include_directories(taller_tests
        PUBLIC
        ${gtest_SOURCE_DIR}/include
        ${gmock_SOURCE_DIR}/include
        )

    # HEY!! TODO XXX: I'm assuming that the code under testing is in game_common
    # Change this if you have to.
    target_link_libraries(taller_tests
        game_common
        GTest::gtest_main
    )
endif()

# Installation
foreach(program game_client game_server map_editor)
    if(TARGET ${program})
        install(TARGETS ${program} RUNTIME DESTINATION bin)
    endif()
endforeach()

foreach(lib SDL2pp SDL2_image SDL2_ttf SDL2_mixer)
    if(TARGET ${lib})
        install(TARGETS ${lib} LIBRARY DESTINATION lib/${APP_NAME})
    endif()
endforeach()

install(DIRECTORY client_src/data DESTINATION share/${APP_NAME})
install(DIRECTORY editor/maps DESTINATION share/${APP_NAME})
install(DIRECTORY config/ DESTINATION "$ENV{HOME}/.config/${APP_NAME}")
