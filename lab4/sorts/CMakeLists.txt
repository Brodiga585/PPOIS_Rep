cmake_minimum_required(VERSION 3.14)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Lab4Sorts CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    enable_testing()
endif()

option(LAB4_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(LAB4_BUILD_TESTS "Build the unit test suite" ON)
option(LAB4_ENABLE_COVERAGE "Enable code coverage and check threshold" OFF)

if(LAB4_ENABLE_COVERAGE)
    find_program(GCOVR_PATH gcovr)
    if(NOT GCOVR_PATH)
        message(FATAL_ERROR "gcovr not found. Install gcovr (pip install gcovr) or disable LAB4_ENABLE_COVERAGE.")
    endif()
endif()

add_library(sorts_core STATIC src/Student.cpp)
target_include_directories(sorts_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(sorts_cli cli/main.cpp)
target_link_libraries(sorts_cli PRIVATE sorts_core)

set(SORTS_TARGETS sorts_core sorts_cli)

if(LAB4_BUILD_TESTS)
    file(GLOB SORTS_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")

    add_executable(sorts_tests ${SORTS_TEST_SOURCES})
    target_link_libraries(sorts_tests PRIVATE sorts_core)
    target_include_directories(sorts_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")

    add_test(NAME sorts_tests COMMAND sorts_tests)
    set_target_properties(sorts_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")
    list(APPEND SORTS_TARGETS sorts_tests)
endif()

foreach(target IN LISTS SORTS_TARGETS)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(LAB4_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(LAB4_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endforeach()

set_target_properties(sorts_cli PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")

if(LAB4_BUILD_TESTS AND LAB4_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(sorts_core PRIVATE --coverage -O0 -g)
    target_link_options(sorts_core PRIVATE --coverage)

    target_compile_options(sorts_tests PRIVATE --coverage -O0 -g)
    target_link_options(sorts_tests PRIVATE --coverage)

    target_link_options(sorts_cli PRIVATE --coverage)

    add_custom_target(coverage_sorts
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure -R sorts_tests
        COMMAND ${GCOVR_PATH}
            --root ${CMAKE_CURRENT_SOURCE_DIR}
            --filter ${CMAKE_CURRENT_SOURCE_DIR}/src/
            --fail-under-line 90
            --print-summary
            ${CMAKE_CURRENT_BINARY_DIR}
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        DEPENDS sorts_tests
        USES_TERMINAL
        COMMENT "Running sorting tests and checking line coverage >= 90%"
        VERBATIM
    )
endif()
