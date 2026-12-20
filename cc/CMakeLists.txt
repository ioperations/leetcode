cmake_minimum_required(VERSION 3.13)
project(leetcode LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
SET(CXX "clang++")

if(MSVC)
    set(CXX_FLAGS
        /std:c++17
        /Za)
else()
    set(CXX_FLAGS
        -std=c++17
        -Wextra
        -Wno-conversion
        -Wno-unused-parameter
        -Wno-unused-function
        -Wno-old-style-cast
        -Wno-shorten-64-to-32
        -Wpointer-arith
        -Wno-sign-compare
        -fno-omit-frame-pointer
        -Wall
        -Wpedantic
        -ggdb
        -O3
        )
endif()

enable_testing()

file(GLOB source_list "*.cc")

if(ENABLE_COVERAGE)
    if(UNIX)
        if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            # using Clang
            add_compile_options(--coverage)
            # the coverage runtime is only pulled in when the link step sees it too
            add_link_options(--coverage)
        elseif (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            # using GCC
            add_compile_options(-fprofile-arcs -ftest-coverage)
            add_link_options(-fprofile-arcs -ftest-coverage)
        endif()
    endif()
endif()

foreach (CXX_SRC ${source_list})
    string(REGEX REPLACE "\\.cc" "" OBJ ${CXX_SRC})
    string(REGEX REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" OBJ ${OBJ})
    set(OBJ_FILES ${OBJ})

    set(T ${OBJ_FILES})
    add_executable(${T})
    target_sources(${T} PUBLIC ${CXX_SRC})
    target_compile_options(${T} PUBLIC ${CXX_FLAGS})

    target_link_options(${T} PUBLIC "-fno-plt")

    if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
        target_compile_options(${T} PRIVATE "-stdlib=libc++")
    endif()

    if( UNIX)
        target_link_libraries(${T} pthread)
    endif ()

    if (ENABLE_SANITIZER AND UNIX AND NOT APPLE)
        target_compile_options(${T} PRIVATE "-fsanitize=address")
        target_link_options(${T} PUBLIC "-fsanitize=address")
    endif()
    target_link_libraries(${T} GTest::gtest GTest::gtest_main benchmark::benchmark)
    add_test(NAME ${T} COMMAND ${T} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endforeach()
