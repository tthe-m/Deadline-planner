
cmake_minimum_required(VERSION 3.16)

project(DeadlinePlanner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(absl CONFIG REQUIRED)

add_executable(DeadlinePlanner "Deadline planner.cpp")

target_link_libraries(DeadlinePlanner PRIVATE absl::strings)
