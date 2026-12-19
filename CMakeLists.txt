cmake_minimum_required(VERSION 3.21)
project(ghost-assist)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/ui.hpp
)

target_link_libraries(${PROJECT_NAME} Geode::Geode)

include(Geode)
setup_geode_mod(${PROJECT_NAME})
