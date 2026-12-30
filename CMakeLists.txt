cmake_minimum_required(VERSION 3.16)
project(bf CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(bf main.cpp compiler.cpp vm.cpp jit.cpp mappedregion.cpp)
target_compile_options(bf PRIVATE -Wall -Wextra)
