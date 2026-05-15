cmake_minimum_required(VERSION 3.19)

project(yadro-project CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

option(BUILD_TESTING "Build tests" OFF)
include(CTest)
include_directories(${PROJECT_SOURCE_DIR}/include)

set(PROJECT_SOURCES
    src/tape.cpp
    src/sort_config.cpp
    src/binary_file_tape.cpp
    src/text_file_tape.cpp
    src/sort.cpp
)

add_executable(tape-sort src/main.cpp ${PROJECT_SOURCES})
add_executable(tape-file test/tape-file.cpp)

if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        message(STATUS "GTest not found on system, downloading via FetchContent...")
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.14.0
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    function(add_gtest TEST_NAME TEST_SRC)
        add_executable(${TEST_NAME} ${TEST_SRC} ${PROJECT_SOURCES})
        target_link_libraries(${TEST_NAME} GTest::gtest_main)
        set_target_properties(${TEST_NAME} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    endfunction()

    add_gtest(sort-config-test test/sort-config-test.cpp)
    add_gtest(binary-file-tape-test test/binary-file-tape-test.cpp)
    add_gtest(text-file-tape-test test/text-file-tape-test.cpp)
    add_gtest(sort-test test/sort-test.cpp)

    add_executable(main-test test/main-test.cpp)
    target_link_libraries(main-test GTest::gtest_main)
    set_target_properties(main-test PROPERTIES EXCLUDE_FROM_ALL TRUE)
    add_dependencies(main-test tape-sort)
    add_test(NAME main-test COMMAND main-test
        WORKING_DIRECTORY $<TARGET_FILE_DIR:tape-sort>)

    set(EXECUTE_TESTS_COMMAND
        ${CMAKE_COMMAND} -E env GTEST_COLOR=1 ${CMAKE_CTEST_COMMAND} --verbose --output-on-failure)
    if(CMAKE_CONFIGURATION_TYPES)
        list(APPEND EXECUTE_TESTS_COMMAND --build-config $<CONFIG>)
    endif()

    add_custom_target(execute-tests
        COMMAND ${EXECUTE_TESTS_COMMAND}
        DEPENDS
            sort-config-test
            binary-file-tape-test
            text-file-tape-test
            sort-test
            main-test
        USES_TERMINAL
    )
endif()
