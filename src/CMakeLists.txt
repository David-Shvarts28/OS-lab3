cmake_minimum_required(VERSION 3.10)
project(lab3 C)

set(CMAKE_C_STANDARD 11)

find_package(Threads REQUIRED)

add_executable(lab3 main.c sort.c)
target_link_libraries(lab3 Threads::Threads)
