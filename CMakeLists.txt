cmake_minimum_required(VERSION 3.20)
project(A777EMU VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(UNICORN_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    unicorn
    GIT_REPOSITORY https://github.com/unicorn-engine/unicorn.git
    GIT_TAG 2.1.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(unicorn)

add_executable(a777emu src/main.cpp)
target_link_libraries(a777emu PRIVATE unicorn)
