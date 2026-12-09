#include <pybind11/complex.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "qsimu/backend/engine.hpp"

namespace py = pybind11;


/*
 * TODO(student): expose to python what your Qpu.run() needs from the engine
 * (python/qsimu/backend/qpu.py).
 */
PYBIND11_MODULE(_backend, m) {
    m.doc() = "Simulation engine behind qsimu.backend.";

    py::class_<qsimu::backend::engine>(m, "Engine")
        .def(py::init<uint64_t>(), py::arg("nqubits"))
        .def_property_readonly("nqubits", &qsimu::backend::engine::get_nqubits);
}
