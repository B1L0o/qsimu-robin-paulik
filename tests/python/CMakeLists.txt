find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Runs pytest on the installed package (`pip install .`), from the repo root.
# Not registered with ctest, to keep pytest's own output.
file(RELATIVE_PATH pytest_dir ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
set(pytest_command
    ${CMAKE_COMMAND} -E chdir ${CMAKE_SOURCE_DIR}
    ${Python3_EXECUTABLE} -m pytest ${pytest_dir}
)

set(QSIMU_PYTEST_COMMAND ${pytest_command} PARENT_SCOPE)

add_custom_target(check-python
    COMMAND ${pytest_command}
    USES_TERMINAL
)
