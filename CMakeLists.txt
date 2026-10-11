cmake_minimum_required(VERSION 3.16)
project(fa18_interceptor LANGUAGES C)
# Keep the game/core visible and group generated IDE projects as in AB3D2.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT fa18_native)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
# Local CTest checks need no Continuous/Experimental/Nightly CDash projects.
option(BUILD_TESTING "Build the testing tree" ON)
if(BUILD_TESTING)
    enable_testing()
endif()
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/build/_deps/sdl2-src/CMakeLists.txt AND NOT FETCHCONTENT_SOURCE_DIR_SDL2)
    set(FETCHCONTENT_SOURCE_DIR_SDL2 ${CMAKE_CURRENT_SOURCE_DIR}/build/_deps/sdl2-src)
endif()
FetchContent_Declare(SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.11
    GIT_SHALLOW TRUE)
set(CMAKE_FOLDER "Third Party")
FetchContent_MakeAvailable(SDL2)
unset(CMAKE_FOLDER)
add_subdirectory(src native)
