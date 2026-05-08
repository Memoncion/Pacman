cmake_minimum_required(VERSION 3.10)

project(Pacman)

find_package(allegro CONFIG REQUIRED)

add_executable(Pacman pacman.cpp)

target_link_libraries(Pacman PRIVATE allegro)