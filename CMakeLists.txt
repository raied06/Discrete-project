cmake_minimum_required(VERSION 3.16)
project(EmailMotifs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(motifs main.cpp)

if(MSVC)
  target_compile_options(motifs PRIVATE /W4)
else()
  target_compile_options(motifs PRIVATE -Wall -Wextra -pedantic)
endif()

enable_testing()
add_test(NAME motif_self_tests COMMAND motifs --test)
