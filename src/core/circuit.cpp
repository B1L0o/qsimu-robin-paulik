#include <algorithm>
#include <format>
#include <stdexcept>

#include "qsimu/core/circuit.hpp"


namespace qsimu::core {
    circuit::circuit(uint64_t nqubits)
        : _declared_nqubits(nqubits),
          _reached_nqubits(0UL) {}


    uint64_t circuit::get_nqubits() const noexcept {
        return std::max(_declared_nqubits, _reached_nqubits);
    }


    const std::vector<std::unique_ptr<instruction_base>> & circuit::get_instructions() const noexcept {
        return _instructions;
    }


    const gate_dict_t & circuit::get_gates() const noexcept {
        return _gates;
    }


    const gate_matrix_t & circuit::get_gate_matrix(const gate_key & key) const {
        const auto known = _gates.find(key);
        if (known == _gates.end())
            throw std::invalid_argument(std::format(
                "Gate {} is not defined in this circuit.", key.to_string()
            ));

        return known->second;
    }


    const gate_matrix_t & circuit::_resolve(const gate_key & key) {
        const auto known = _gates.find(key);
        if (known != _gates.end())
            return known->second;

        // Built-in gates are added on first use.
        auto builtin = builtin_gate_matrix(key);
        if (!builtin)
            throw std::invalid_argument(std::format(
                "Gate {} is not defined in this circuit: pass its matrix once, "
                "through define_gate() or add_gate().", key.to_string()
            ));

        return _gates.emplace(key, std::move(*builtin)).first->second;
    }


    circuit & circuit::define_gate(gate_key key, gate_matrix_t matrix) {
        validate_gate_matrix(key, matrix);

        // Built-in gates cannot be redefined.
        if (is_builtin_gate(key.name))
            throw std::invalid_argument(std::format(
                "Gate {} is built in and cannot be redefined.", key.name
            ));

        const auto known = _gates.find(key);
        if (known != _gates.end()) {
            if (known->second != matrix)
                throw std::invalid_argument(std::format(
                    "Gate {} is already defined in this circuit, with a different matrix.",
                    key.to_string()
                ));

            return *this;
        }

        _gates.emplace(std::move(key), std::move(matrix));
        return *this;
    }


    void circuit::add(std::unique_ptr<instruction_base> instruction) {
        // TODO(student): resolve the gate, check its width, widen the circuit, append
        _instructions.push_back(std::move(instruction));
    }


    circuit & circuit::add_gate(gate_key key, const std::vector<uint64_t> & qubits) {
        add(make_instruction(std::move(key), qubits));
        return *this;
    }


    circuit & circuit::add_gate(
        gate_key key,
        gate_matrix_t matrix,
        const std::vector<uint64_t> & qubits
    ) {
        define_gate(key, std::move(matrix));
        return add_gate(std::move(key), qubits);
    }


    circuit & circuit::I(uint64_t qubit) { return add_gate("I", { qubit }); }
    circuit & circuit::H(uint64_t qubit) { return add_gate("H", { qubit }); }
    circuit & circuit::X(uint64_t qubit) { return add_gate("X", { qubit }); }
    circuit & circuit::Y(uint64_t qubit) { return add_gate("Y", { qubit }); }
    circuit & circuit::Z(uint64_t qubit) { return add_gate("Z", { qubit }); }

    circuit & circuit::CX(uint64_t control, uint64_t target) {
        return add_gate("CX", { control, target });
    }

    circuit & circuit::CY(uint64_t control, uint64_t target) {
        return add_gate("CY", { control, target });
    }

    circuit & circuit::CZ(uint64_t control, uint64_t target) {
        return add_gate("CZ", { control, target });
    }

    circuit & circuit::RX(uint64_t qubit, double theta) {
        return add_gate({ "RX", { theta } }, { qubit });
    }

    circuit & circuit::RY(uint64_t qubit, double theta) {
        return add_gate({ "RY", { theta } }, { qubit });
    }

    circuit & circuit::RZ(uint64_t qubit, double theta) {
        return add_gate({ "RZ", { theta } }, { qubit });
    }
}
