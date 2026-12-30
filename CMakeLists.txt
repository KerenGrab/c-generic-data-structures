# CLion helper only — NOT part of the submission. The official build is the makefile.
cmake_minimum_required(VERSION 3.10)
project(JerryBoree C)

# Same as the makefile: -std=c99 (not gnu99) -Wall
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(JerryBoree
        JerryBoreeMain.c
        Jerry.c
        LinkedList.c
        KeyValuePair.c
        HashTable.c
        MultiValueHashTable.c
)

target_compile_options(JerryBoree PRIVATE -Wall)
