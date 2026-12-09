find_package(GTest REQUIRED)
include(GoogleTest)

add_subdirectory(core)
add_subdirectory(backend)
add_subdirectory(python)

# gtest suites first, then pytest.
add_custom_target(check
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    COMMAND ${QSIMU_PYTEST_COMMAND}
    DEPENDS qsimu-core-tests qsimu-backend-tests
    USES_TERMINAL
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
