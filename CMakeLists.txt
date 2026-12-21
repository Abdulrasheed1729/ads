cmake_minimum_required(VERSION 4.1)
project(ads)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(strings-basics cpp/strings_basics.cpp
        cpp/utils.h)

target_compile_options(strings-basics PRIVATE -Wall -Werror -Wpedantic)

# add_executable(boyer-moore
#         cpp/utils.h
#         cpp/boyer_moore.cpp)

# target_compile_options(boyer-moore PRIVATE -Wall -Werror -Wpedantic)