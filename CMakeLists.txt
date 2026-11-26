cmake_minimum_required(VERSION 3.10)
project(Lab4_FileMapping VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -O2)

add_executable(parent parent.cpp)
add_executable(child  child.cpp)

target_include_directories(parent PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(child  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(parent PRIVATE rt)
target_link_libraries(child  PRIVATE rt)