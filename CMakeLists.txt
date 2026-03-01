cmake_minimum_required(VERSION 3.20)
project(cron LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(cron INTERFACE)
add_library(cron::cron ALIAS cron)

target_include_directories(cron INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

if (MSVC)
  target_compile_options(cron INTERFACE /W4 /permissive-)
else()
  target_compile_options(cron INTERFACE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
enable_testing()

add_executable(cron_basic_test tests/test_basic.cpp)
target_link_libraries(cron_basic_test PRIVATE cron::cron)
add_test(NAME cron.basic COMMAND cron_basic_test)
