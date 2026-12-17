find_package(GTest REQUIRED)

add_executable(graph_tests graph_test.cpp)
target_link_libraries(graph_tests
    PRIVATE
        dag
            GTest::gtest_main
)

include(GoogleTest)
gtest_add_tests(
    TARGET
        graph_tests
    SOURCES
        graph_test.cpp
)
