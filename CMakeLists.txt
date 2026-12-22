cmake_minimum_required(VERSION 3.20)
project(NeonCity VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep the Windows build portable by using static raylib and the static MSVC runtime.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

find_package(raylib 5.5 QUIET)
if(NOT raylib_FOUND)
  include(FetchContent)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(raylib)
endif()

add_executable(NeonCity src/main.cpp)
target_link_libraries(NeonCity PRIVATE raylib)

if(MSVC)
  target_compile_options(NeonCity PRIVATE /W3)
  target_compile_definitions(NeonCity PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
