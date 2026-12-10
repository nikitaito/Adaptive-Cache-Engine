cmake_minimum_required(VERSION 3.16)
project(AdaptiveCache LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Library: all .cpp files in src/ except main.cpp
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LIB_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
add_library(cachelib ${LIB_SOURCES})
target_include_directories(cachelib PUBLIC include)

# Program
add_executable(cachesim src/main.cpp)
target_link_libraries(cachesim cachelib)

# Tests (Catch2)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.7.1)
FetchContent_MakeAvailable(Catch2)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
add_executable(tests ${TEST_SOURCES})
target_link_libraries(tests cachelib Catch2::Catch2WithMain)

enable_testing()
add_test(NAME tests COMMAND tests)