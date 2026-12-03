cmake_minimum_required(VERSION 3.20)
project(go_game)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(game_lib
    src/board.cpp
    src/controller.cpp
)
target_compile_options(game_lib PRIVATE -Wall -Wextra)

target_include_directories(game_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(prog src/main.cpp)
target_compile_options(prog PRIVATE -Wall -Wextra)

target_link_libraries(prog PRIVATE game_lib)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)

FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)

FetchContent_MakeAvailable(googletest json)

include(CTest)
enable_testing()

add_subdirectory(tests)