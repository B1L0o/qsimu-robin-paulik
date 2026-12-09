# Python extensions, only built by `pip install .`
find_package(pybind11 CONFIG REQUIRED)

# Builds src/pybind/<module>.cpp into qsimu/<module>/_<module>*.so.
# The C++ libraries are installed in qsimu/lib, hence the rpath.
function(qsimu_add_extension module)
    pybind11_add_module(_${module} ${module}.cpp)
    target_link_libraries(_${module} PRIVATE qsimu-${module})

    set_target_properties(_${module} PROPERTIES
        INSTALL_RPATH "$ORIGIN/../lib"
        BUILD_WITH_INSTALL_RPATH TRUE
    )

    install(TARGETS _${module} LIBRARY DESTINATION qsimu/${module})
endfunction()

qsimu_add_extension(core)
qsimu_add_extension(backend)
