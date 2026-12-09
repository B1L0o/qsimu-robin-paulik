# Every .cpp under tests/backend/ is compiled.
file(GLOB backend-tests-src "*.cpp")

add_executable(qsimu-backend-tests ${backend-tests-src})
target_link_libraries(qsimu-backend-tests
    PRIVATE
        GTest::GTest
        GTest::gtest_main
        qsimu-backend
)

gtest_discover_tests(qsimu-backend-tests PROPERTIES LABELS backend)

add_custom_target(check-backend
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --no-tests=error -L backend
    DEPENDS qsimu-backend-tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
