cmake_minimum_required(VERSION 3.16)
project(bf VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(BF_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
option(BF_BENCHMARK "Count executed instructions in the VM" OFF)

add_executable(bf
  src/main.cpp
  src/compiler.cpp
  src/vm.cpp
  src/jit.cpp
  src/mappedregion.cpp
)
target_include_directories(bf PRIVATE include)
target_compile_options(bf PRIVATE -Wall -Wextra -Wpedantic -Wconversion)

if(BF_SANITIZE)
  target_compile_options(bf PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(bf PRIVATE -fsanitize=address,undefined)
endif()

if(BF_BENCHMARK)
  target_compile_definitions(bf PRIVATE BENCHMARK)
endif()

enable_testing()
add_test(NAME bf_programs
         COMMAND ${CMAKE_SOURCE_DIR}/test/run_tests.sh $<TARGET_FILE:bf>)
