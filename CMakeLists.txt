cmake_minimum_required(VERSION 3.20)

project(qsimu CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-std=c++20 -Wall -Werror -Wpedantic)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g)
endif()

# Declares a module's shared library. `./build` installs it in
# ${CMAKE_INSTALL_PREFIX}/lib, `pip install .` in the wheel's qsimu/lib.
function(qsimu_add_library name)
    add_library(${name} SHARED ${ARGN})
    target_include_directories(${name} PUBLIC ${INCLUDE_DIR})

    if(SKBUILD)
        set_target_properties(${name} PROPERTIES
            INSTALL_RPATH "$ORIGIN"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
        install(TARGETS ${name} LIBRARY DESTINATION qsimu/lib)
    else()
        install(TARGETS ${name}
            LIBRARY DESTINATION lib
            RUNTIME DESTINATION bin
        )
    endif()
endfunction()

add_subdirectory(src)

# `pip install .` only builds the libraries and the python extensions.
if(SKBUILD)
    add_subdirectory(src/pybind)
else()
    install(DIRECTORY ${INCLUDE_DIR}/ DESTINATION include)

    enable_testing()
    add_subdirectory(tests)
endif()
