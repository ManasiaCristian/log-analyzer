cmake_minimum_required(VERSION 3.20)
project(LogAnalyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# With MinGW, put the C++ runtime inside the program, so it also starts on
# computers that do not have the MinGW DLLs.
if(MINGW)
  add_link_options(-static)
endif()

find_package(Threads REQUIRED)

# The logic is a library, so the program and the tests can both use it.
add_library(analyzer src/analyzer.cpp src/log_line.cpp src/thread_pool.cpp)
target_include_directories(analyzer PUBLIC src)
target_link_libraries(analyzer PUBLIC Threads::Threads)

add_executable(log-analyzer src/main.cpp)
target_link_libraries(log-analyzer PRIVATE analyzer)

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE analyzer)
add_test(NAME unit-tests COMMAND tests)
