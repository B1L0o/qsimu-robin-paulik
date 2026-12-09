add_executable(qsimu-core-tests
    circuit.cpp
    gate.cpp
    instruction.cpp
    result.cpp
)
target_link_libraries(qsimu-core-tests
    PRIVATE
        GTest::GTest
        GTest::gtest_main
        qsimu-core
)

gtest_discover_tests(qsimu-core-tests PROPERTIES LABELS core)

add_custom_target(check-core
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure --no-tests=error -L core
    DEPENDS qsimu-core-tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
