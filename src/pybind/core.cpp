#include <complex>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <pybind11/complex.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "qsimu/core/circuit.hpp"
#include "qsimu/core/gate.hpp"
#include "qsimu/core/instruction.hpp"
#include "qsimu/core/qpu.hpp" // run_mode_t
#include "qsimu/core/result.hpp"

namespace py = pybind11;

namespace {
    using namespace qsimu::core;

    using nested_matrix_t = std::vector<std::vector<std::complex<double>>>;

    /* Accepts a flat or a nested (row by row) matrix, returns it flat. */
    gate_matrix_t to_flat(const std::variant<gate_matrix_t, nested_matrix_t> & matrix) {
        if (std::holds_alternative<gate_matrix_t>(matrix))
            return std::get<gate_matrix_t>(matrix);

        const auto & nested = std::get<nested_matrix_t>(matrix);
        gate_matrix_t flat;
        flat.reserve(nested.size() * nested.size());
        for (const auto & row : nested) {
            if (row.size() != nested.size())
                throw std::invalid_argument("a gate matrix must be square, and 2x2 or 4x4");
            flat.insert(flat.end(), row.begin(), row.end());
        }
        return flat;
    }

    /* Adds the optional parameters to the gate key. */
    gate_key key_of(gate_key gate, const std::optional<std::vector<double>> & params) {
        if (params)
            gate.params = *params;
        return gate;
    }

    /*
     * Python Instruction. pybind11 cannot pass a unique_ptr to circuit::add(),
     * so it stores plain data and builds a core instruction on each add().
     */
    struct py_instruction {
        gate_key gate;
        std::vector<uint64_t> qubits;

        std::unique_ptr<instruction_base> build() const {
            return make_instruction(gate, qubits);
        }
    };
} // namespace


/* qsimu.core._core: core types, independent of any backend. */
PYBIND11_MODULE(_core, m) {
    m.doc() = "Core qsimu types: gates, circuits, instructions and results.";

    py::enum_<run_mode_t>(m, "RunMode")
        .value("SAMPLE", run_mode_t::SAMPLE)
        .value("OBSERVABLE", run_mode_t::OBSERVABLE);

    // A str converts implicitly to a GateKey: circuit.add_gate("H", [0]).
    py::class_<gate_key>(m, "GateKey")
        .def(
            py::init<std::string, std::vector<double>>(),
            py::arg("name"), py::arg("params") = std::vector<double>{}
        )
        .def_readonly("name", &gate_key::name)
        .def_readonly("params", &gate_key::params)
        .def("__str__", &gate_key::to_string)
        .def("__repr__", [](const gate_key & self) {
            return "<GateKey " + self.to_string() + ">";
        })
        .def("__eq__", [](const gate_key & self, const gate_key & other) { return self == other; })
        .def("__hash__", [](const gate_key & self) {
            return py::hash(py::str(self.to_string()));
        });
    py::implicitly_convertible<py::str, gate_key>();

    // Only 1 and 2 qubit instructions exist, more qubits raises.
    py::class_<py_instruction>(m, "Instruction")
        .def(
            py::init([](gate_key gate, std::vector<uint64_t> qubits, std::optional<std::vector<double>> params) {
                py_instruction instruction{ key_of(std::move(gate), params), std::move(qubits) };
                instruction.build(); // throws on an unsupported qubit count
                return instruction;
            }),
            py::arg("id"), py::arg("qubits"), py::arg("params") = std::nullopt
        )
        .def_readonly("gate", &py_instruction::gate)
        .def_property_readonly("id", [](const py_instruction & self) { return self.gate.name; })
        .def_property_readonly("params", [](const py_instruction & self) { return self.gate.params; })
        .def_readonly("qubits", &py_instruction::qubits)
        .def("__str__", [](const py_instruction & self) { return self.build()->to_string(); })
        .def("__repr__", [](const py_instruction & self) {
            return "<Instruction " + self.build()->to_string() + ">";
        });

    py::class_<circuit>(m, "Circuit")
        .def(py::init<uint64_t>(), py::arg("nqubits") = 0UL)
        .def_property_readonly("nqubits", &circuit::get_nqubits)
        .def("get_instructions", [](const circuit & self) {
            std::vector<py_instruction> instructions;
            instructions.reserve(self.get_instructions().size());
            for (const auto & instruction : self.get_instructions())
                instructions.push_back(py_instruction{
                    instruction->get_gate(),
                    instruction->get_qubits()
                });
            return instructions;
        })
        .def("__len__", [](const circuit & self) { return self.get_instructions().size(); })
        .def_property_readonly("gates", &circuit::get_gates)
        .def(
            "gate_matrix", [](const circuit & self, gate_key gate, std::optional<std::vector<double>> params) {
                return self.get_gate_matrix(key_of(std::move(gate), params));
            },
            py::arg("gate"), py::arg("params") = std::nullopt,
            "Returns the flat, row-major matrix of a gate."
        )
        .def(
            "define_gate", [](
                circuit & c,
                gate_key gate,
                const std::variant<gate_matrix_t, nested_matrix_t> & matrix,
                std::optional<std::vector<double>> params
            ) -> circuit & {
                return c.define_gate(key_of(std::move(gate), params), to_flat(matrix));
            },
            py::arg("id"), py::arg("matrix"), py::arg("params") = std::nullopt,
            py::return_value_policy::reference_internal,
            "Defines a custom gate, to use later by name."
        )
        .def(
            "add", [](circuit & c, const py_instruction & instruction) { c.add(instruction.build()); },
            py::arg("instruction")
        )
        .def(
            "add_gate", [](
                circuit & c,
                gate_key gate,
                std::vector<uint64_t> qubits,
                std::optional<std::vector<double>> params,
                std::optional<std::variant<gate_matrix_t, nested_matrix_t>> matrix
            ) -> circuit & {
                auto key = key_of(std::move(gate), params);
                if (matrix)
                    return c.add_gate(std::move(key), to_flat(*matrix), qubits);
                return c.add_gate(std::move(key), qubits);
            },
            py::arg("id"), py::arg("qubits"), py::arg("params") = std::nullopt,
            py::arg("matrix") = std::nullopt,
            py::return_value_policy::reference_internal,
            "Appends a gate. Pass `matrix` to define a custom gate at the same time."
        )
#define QSIMU_GATE_1(NAME) \
    .def(#NAME, [](circuit & c, uint64_t qubit) -> circuit & { return c.NAME(qubit); }, \
         py::arg("qubit"), py::return_value_policy::reference_internal)
#define QSIMU_GATE_2(NAME) \
    .def(#NAME, [](circuit & c, uint64_t control, uint64_t target) -> circuit & { return c.NAME(control, target); }, \
         py::arg("control"), py::arg("target"), py::return_value_policy::reference_internal)
#define QSIMU_GATE_R(NAME) \
    .def(#NAME, [](circuit & c, uint64_t qubit, double theta) -> circuit & { return c.NAME(qubit, theta); }, \
         py::arg("qubit"), py::arg("theta"), py::return_value_policy::reference_internal)
        QSIMU_GATE_1(I) QSIMU_GATE_1(X) QSIMU_GATE_1(Y) QSIMU_GATE_1(Z) QSIMU_GATE_1(H)
        QSIMU_GATE_2(CX) QSIMU_GATE_2(CY) QSIMU_GATE_2(CZ)
        QSIMU_GATE_R(RX) QSIMU_GATE_R(RY) QSIMU_GATE_R(RZ);
#undef QSIMU_GATE_1
#undef QSIMU_GATE_2
#undef QSIMU_GATE_R

    //     Result(samples={0: 512, 3: 512})
    //     Result(value=0.5 + 0j)
    //
    // The attribute that was not given returns None.
    py::class_<result>(m, "Result")
        .def(
            py::init([](std::optional<samples_t> samples, std::optional<obs_value_t> value) {
                if (samples.has_value() == value.has_value())
                    throw std::invalid_argument(
                        "a Result holds either samples= or value=, not both and not neither"
                    );
                if (samples)
                    return result(std::move(*samples));
                return result(*value);
            }),
            py::kw_only(), py::arg("samples") = std::nullopt, py::arg("value") = std::nullopt
        )
        .def_property_readonly("samples", [](const result & self) -> py::object {
            if (!self.is_samples())
                return py::none();
            return py::cast(self.get_samples());
        })
        .def_property_readonly("value", [](const result & self) -> py::object {
            if (!self.is_value())
                return py::none();
            return py::cast(self.get_value());
        })
        .def("__repr__", [](const result & self) {
            const auto held = self.is_samples()
                ? py::cast(self.get_samples())
                : py::cast(self.get_value());
            const auto half = std::string(self.is_samples() ? "samples=" : "value=");
            return "<Result " + half + py::repr(held).cast<std::string>() + ">";
        });
}
