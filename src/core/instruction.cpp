#include <format>
#include <stdexcept>
#include <string>

#include "qsimu/core/instruction.hpp"

namespace qsimu::core {
    const std::vector<uint64_t> instruction_base::get_qubits() const noexcept {
        return {};
    }


    const gate_key & instruction_base::get_gate() const noexcept {
        return key_;
    }


    const std::string_view instruction_base::get_id() const noexcept {
        // TODO(student): return the name of the gate this instruction applies
        return {};
    }


    const std::vector<double> & instruction_base::get_params() const noexcept {
        // TODO(student): return the gate's parameters, empty if it takes none
        static const std::vector<double> none; return none;
    }


    std::unique_ptr<instruction_base> make_instruction(
        gate_key key,
        const std::vector<uint64_t> & qubits
    ) {
        switch (qubits.size()) {
        case 1UL:
            return std::make_unique<single_qubit_instruction>(qubits[0UL], std::move(key));
        case 2UL:
            return std::make_unique<two_qubit_instruction>(qubits[0UL], qubits[1UL], std::move(key));
        default:
            throw std::invalid_argument(std::format(
                "an instruction only supports 1- or 2-qubit gates, got {}.", qubits.size()
            ));
        }
    }
} // namespace qsimu::core
