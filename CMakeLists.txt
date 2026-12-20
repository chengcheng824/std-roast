cmake_minimum_required(VERSION 3.10)
project(std-roast VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(std-roast main.cpp)

# 兼容旧版 GCC (GCC 8 及以下需要显式链接 filesystem 库)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    target_link_libraries(std-roast stdc++fs)
endif()

# 优化编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(MSVC)
        target_compile_options(std-roast PRIVATE /O2)
    else()
        target_compile_options(std-roast PRIVATE -O3)
    endif()
endif()