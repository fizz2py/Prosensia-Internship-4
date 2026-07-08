cmake_minimum_required(VERSION 3.10)
project(legacy_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_compile_options(-g)

# Strict warnings-as-errors, as required by the submission checklist.
add_compile_options(-Wall -Wextra -Werror)

option(USE_ASAN "Build with AddressSanitizer instrumentation" ON)
if(USE_ASAN)
    add_compile_options(-fsanitize=address)
    add_link_options(-fsanitize=address)
endif()

add_executable(legacy_engine legacyengine_Patched.cpp)
