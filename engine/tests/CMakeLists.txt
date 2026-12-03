add_executable(run_tests test_main.cpp)
target_compile_options(run_tests PRIVATE -Wall -Wextra)

target_link_libraries(run_tests PRIVATE gtest_main game_lib nlohmann_json::nlohmann_json)

target_compile_definitions(run_tests PRIVATE
    TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

include(GoogleTest)
gtest_discover_tests(run_tests)