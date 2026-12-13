cmake_minimum_required(VERSION 3.10)
project(restaurant_orders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(restaurant_orders src/main.cpp)

if(MSVC)
    target_compile_options(restaurant_orders PRIVATE /W4 /utf-8)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(restaurant_orders PRIVATE -Wall -Wextra -Wpedantic)
endif()
