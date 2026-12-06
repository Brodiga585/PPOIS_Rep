cmake_minimum_required(VERSION 3.14)
project(PizzeriaLab CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PIZZERIA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(PIZZERIA_BUILD_TESTS "Build the unit test suite" ON)
option(PIZZERIA_ENABLE_COVERAGE "Instrument the code for coverage collection" OFF)

file(GLOB_RECURSE PIZZERIA_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(FILTER PIZZERIA_SOURCES EXCLUDE REGEX "/src/main\\.cpp$")

add_library(pizzeria_core STATIC ${PIZZERIA_SOURCES})
target_include_directories(pizzeria_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

add_executable(pizzeria_app src/main.cpp)
target_link_libraries(pizzeria_app PRIVATE pizzeria_core)

if(PIZZERIA_BUILD_TESTS)
    enable_testing()

    file(GLOB PIZZERIA_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")

    add_executable(pizzeria_tests ${PIZZERIA_TEST_SOURCES})
    target_link_libraries(pizzeria_tests PRIVATE pizzeria_core)
    target_include_directories(pizzeria_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")

    add_test(NAME pizzeria_tests COMMAND pizzeria_tests)
    set_target_properties(pizzeria_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

if(PIZZERIA_ENABLE_COVERAGE)
    if(MSVC)
        message(WARNING "Coverage instrumentation is only configured for GCC/Clang")
    else()
        target_compile_options(pizzeria_core PRIVATE --coverage -O0 -g)
        target_link_libraries(pizzeria_core PUBLIC gcov)
        if(TARGET pizzeria_tests)
            target_compile_options(pizzeria_tests PRIVATE --coverage -O0 -g)
            target_link_options(pizzeria_tests PRIVATE --coverage)
        endif()
        target_link_options(pizzeria_app PRIVATE --coverage)
    endif()
endif()

if(PIZZERIA_ENABLE_COVERAGE AND TARGET pizzeria_tests)
    find_program(GCOVR_EXECUTABLE gcovr)
    if(GCOVR_EXECUTABLE)
        add_custom_target(coverage
            COMMAND $<TARGET_FILE:pizzeria_tests>
            COMMAND ${GCOVR_EXECUTABLE}
                --root "${CMAKE_CURRENT_SOURCE_DIR}"
                --filter "${CMAKE_CURRENT_SOURCE_DIR}/src/"
                --exclude ".*/src/main[.]cpp"
                --fail-under-line 90
                --print-summary
                .
            DEPENDS pizzeria_tests
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL)
    else()
        message(WARNING "gcovr was not found; the coverage target is unavailable")
    endif()
endif()


if(MSVC)
    target_compile_options(pizzeria_core PRIVATE /W4 /permissive-)
    target_compile_options(pizzeria_app PRIVATE /W4 /permissive-)
    if(PIZZERIA_WARNINGS_AS_ERRORS)
        target_compile_options(pizzeria_core PRIVATE /WX)
        target_compile_options(pizzeria_app PRIVATE /WX)
    endif()
else()
    target_compile_options(pizzeria_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(pizzeria_app PRIVATE -Wall -Wextra -Wpedantic)
    if(PIZZERIA_WARNINGS_AS_ERRORS)
        target_compile_options(pizzeria_core PRIVATE -Werror)
        target_compile_options(pizzeria_app PRIVATE -Werror)
    endif()
endif()

set_target_properties(pizzeria_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
