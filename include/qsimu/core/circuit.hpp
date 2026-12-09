#ifndef QSIMU_CORE_CIRCUIT_HPP
#define QSIMU_CORE_CIRCUIT_HPP

#include <memory>
#include <string>
#include <vector>

#include "qsimu/core/gate.hpp"
#include "qsimu/core/instruction.hpp"


namespace qsimu::core {
    /*
     * A list of instructions, and the matrices of the gates they use.
     *
     * Built-in gates (I, H, X, Y, Z, CX, CY, CZ, RX, RY, RZ) are added to the
     * dictionary the first time they are used. Other gates must be defined
     * with define_gate() first.
     *
     * The number of qubits given to the constructor is a minimum: using a
     * qubit past it widens the circuit. Circuit(3) with an instruction on
     * qubit 7 has 8 qubits.
     */
    class circuit {
    private:
        std::vector<std::unique_ptr<instruction_base>> _instructions;
        gate_dict_t _gates;
        uint64_t _declared_nqubits;
        uint64_t _reached_nqubits;

        /*
         * Returns the matrix of `key`, adding it to the dictionary if it is a
         * built-in gate. Throws if the gate is unknown.
         */
        const gate_matrix_t & _resolve(const gate_key & key);
    public:
        explicit circuit(uint64_t nqubits = 0UL);

        /*
         * Not copyable (unique_ptr). The copy constructor must be deleted
         * explicitly, otherwise pybind11 thinks the class is copyable and
         * fails to compile.
         */
        circuit(const circuit &) = delete;
        circuit & operator=(const circuit &) = delete;
        circuit(circuit &&) = default;
        circuit & operator=(circuit &&) = default;

        /* The declared number of qubits, or more if an instruction uses more. */
        uint64_t get_nqubits() const noexcept;

        const std::vector<std::unique_ptr<instruction_base>> & get_instructions() const noexcept;

        /* The gates used by this circuit, with their matrices. */
        const gate_dict_t & get_gates() const noexcept;

        /*
         * The matrix of a gate. Throws std::invalid_argument if the circuit
         * does not define it.
         */
        const gate_matrix_t & get_gate_matrix(const gate_key & key) const;

        /*
         * Defines a custom gate, to use later by name. Throws if the key is
         * already defined with a different matrix.
         */
        circuit & define_gate(gate_key key, gate_matrix_t matrix);

        void add(std::unique_ptr<instruction_base> instruction);

        /*
         * Appends a gate on the given qubits. Throws if the gate is neither
         * built-in nor defined.
         *
         *     c.add_gate("CX", {0, 1});
         *     c.add_gate({"RZ", {std::numbers::pi / 2}}, {0});
         *     c.add_gate("MY_GATE", {0});          // after define_gate()
         */
        circuit & add_gate(gate_key key, const std::vector<uint64_t> & qubits);

        /*
         * Same as define_gate() followed by add_gate():
         *
         *     c.add_gate("SWAP", {1,0,0,0, 0,0,1,0, 0,1,0,0, 0,0,0,1}, {0, 1});
         */
        circuit & add_gate(
            gate_key key,
            gate_matrix_t matrix,
            const std::vector<uint64_t> & qubits
        );

        /*
         * Shortcuts for the built-in gates. They return the circuit, so calls
         * can be chained:
         *
         *     c.H(0).CX(0, 1);                 // a Bell pair
         */
        circuit & I(uint64_t qubit);
        circuit & H(uint64_t qubit);
        circuit & X(uint64_t qubit);
        circuit & Y(uint64_t qubit);
        circuit & Z(uint64_t qubit);

        circuit & CX(uint64_t control, uint64_t target);
        circuit & CY(uint64_t control, uint64_t target);
        circuit & CZ(uint64_t control, uint64_t target);

        circuit & RX(uint64_t qubit, double theta);
        circuit & RY(uint64_t qubit, double theta);
        circuit & RZ(uint64_t qubit, double theta);
    };
}


#endif
