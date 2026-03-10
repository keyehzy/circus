cmake_minimum_required(VERSION 3.20)
project(circus LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Eigen3 REQUIRED)

add_executable(circus main.cpp)
target_link_libraries(circus PRIVATE Eigen3::Eigen)
