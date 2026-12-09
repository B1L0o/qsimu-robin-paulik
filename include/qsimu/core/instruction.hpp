#ifndef QSIMU_CORE_INSTRUCTION_HPP
#define QSIMU_CORE_INSTRUCTION_HPP

#include <stdint.h>
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <sstream>

#include "qsimu/core/gate.hpp"


namespace qsimu::core {
    /*
     * Base class of an instruction: a gate key and the qubits it acts on.
     * The gate's matrix is stored in the circuit, not here.
     */
    class instruction_base {
    private:
        gate_key key_;

    protected:
        instruction_base(gate_key key) : key_(std::move(key)) {}
    public:
        virtual ~instruction_base() = default;

        virtual const std::vector<uint64_t> get_qubits() const noexcept;
        virtual uint64_t get_nqubits() const noexcept = 0;
        virtual const std::string to_string() const = 0;

        const gate_key & get_gate() const noexcept;

        const std::string_view get_id() const noexcept;
        const std::vector<double> & get_params() const noexcept;
    };


    /* An instruction acts on at least one qubit. */
    template <uint64_t nqubits>
    concept valid_nqubits = (nqubits >= 1);


    /* An instruction on `nqubits` qubits. */
    template <uint64_t nqubits>
        requires valid_nqubits<nqubits>
    class instruction : public instruction_base {
        static constexpr uint64_t nb_qubits = nqubits;

        private:
            std::array<uint64_t, nqubits> qubits_;

        public:
            const std::vector<uint64_t> get_qubits() const noexcept override final {
                // TODO(student): return the qubits this instruction acts on
                return std::vector<uint64_t>(nqubits, 0UL);
            };

            constexpr uint64_t get_nqubits() const noexcept override {
                return nb_qubits;
            }

            const std::string to_string() const override {
                // TODO(student): format as "GATE(qubits)", e.g. "RZ[1.57](0, 1)"
                return {};
            }

            explicit instruction(std::array<uint64_t, nqubits> qubits, gate_key key)
                : instruction_base(std::move(key)), qubits_(qubits) {}
    };


    class single_qubit_instruction : public instruction<1UL> {
    public:
        explicit single_qubit_instruction(uint64_t qubit, gate_key key)
            : instruction<1UL>({qubit}, std::move(key)) {}
    };


    class two_qubit_instruction : public instruction<2UL> {
    public:
        explicit two_qubit_instruction(uint64_t first_qubit, uint64_t second_qubit, gate_key key)
            : instruction<2UL>({first_qubit, second_qubit}, std::move(key)) {}
    };


    /*
     * Builds a single_qubit_instruction or a two_qubit_instruction depending
     * on qubits.size(). Throws std::invalid_argument for any other size.
     */
    std::unique_ptr<instruction_base> make_instruction(
        gate_key key,
        const std::vector<uint64_t> & qubits
    );
} // namespace qsimu::core

#endif
