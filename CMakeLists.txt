cmake_minimum_required(VERSION 3.20)
project(away LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)  # use -std=c++17, not -std=gnu++17 (portable C++)

include(FetchContent)

# --- SDL3 ---
FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3)

# --- SDL3_image (PNG loading) ---
set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JPG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  SDL3_image
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
  GIT_TAG release-3.2.0
)
FetchContent_MakeAvailable(SDL3_image)

# --- doctest ---
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

# --- shared game library ---
add_library(away_lib STATIC
  src/Player.cpp
  src/Game.cpp
)
target_include_directories(away_lib PUBLIC src)
target_link_libraries(away_lib PUBLIC SDL3::SDL3 SDL3_image::SDL3_image)

# --- game executable ---
add_executable(away src/main.cpp)
target_link_libraries(away PRIVATE away_lib)

# copy assets next to the executable after each build
add_custom_command(TARGET away POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:away>/assets)

# --- tests ---
enable_testing()
add_executable(away_tests tests/test_player.cpp)
target_link_libraries(away_tests PRIVATE away_lib doctest::doctest)
add_test(NAME away_tests COMMAND away_tests)
