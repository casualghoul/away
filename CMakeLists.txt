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
target_link_libraries(away_lib PUBLIC SDL3::SDL3)

# --- game executable ---
add_executable(away src/main.cpp)
target_link_libraries(away PRIVATE away_lib)

# --- tests ---
enable_testing()
add_executable(away_tests tests/test_player.cpp)
target_link_libraries(away_tests PRIVATE away_lib doctest::doctest)
add_test(NAME away_tests COMMAND away_tests)
