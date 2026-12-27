find_package(GTest QUIET)

if(NOT GTest_FOUND)
    message(STATUS "There is no gtest installed. Fetching from github")
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
else()
    message(STATUS "Found gtest")
endif()

add_executable(tests 
    test_main.cpp 
    test_transform.cpp
    test_sequence.cpp
 "test_expression.cpp")

target_link_libraries(
    tests PRIVATE 
    ${PROJECT_NAME}::${PROJECT_NAME}
    ${PROJECT_NAME}::Examples
    GTest::gtest GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(tests)
