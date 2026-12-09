#ifndef QSIMU_CORE_GATE_HPP
#define QSIMU_CORE_GATE_HPP

#include <complex>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>


namespace qsimu::core {
    /**
     * A gate matrix, flat and row-major: 4 entries for a 1-qubit gate, 16 for
     * a 2-qubit gate. Not an Eigen type, so core has no linear algebra
     * dependency.
     */
    using gate_matrix_t = std::vector<std::complex<double>>;

    /*
     * Identifies a gate: its name and its parameters.
     *
     * The parameters are part of the key: RZ(pi/2) and RZ(pi/4) are two
     * different keys with two different matrices.
     */
    struct gate_key {
        std::string name;
        std::vector<double> params; // empty if the gate has no parameter

        gate_key(const char * name) : name(name) {}
        gate_key(std::string name, std::vector<double> params = {})
            : name(std::move(name)), params(std::move(params)) {}

        bool operator==(const gate_key &) const = default;
        auto operator<=>(const gate_key &) const = default;

        /* "H", "CX", "RZ[1.5708]" */
        std::string to_string() const;
    };

    /**
     * The gates used by a circuit, with their matrices.
     */
    using gate_dict_t = std::map<gate_key, gate_matrix_t>;

    /*
     * Matrix of a built-in gate: I, H, X, Y, Z, CX, CY, CZ, RX, RY, RZ.
     * Returns nullopt if the name is not a built-in gate.
     *
     * Throws std::invalid_argument if the parameters are wrong (e.g. a
     * rotation without its angle).
     */
    std::optional<gate_matrix_t> builtin_gate_matrix(const gate_key & key);

    /* Whether `name` is a built-in gate. */
    bool is_builtin_gate(const std::string & name);

    /**
     * Number of qubits a matrix acts on: 1 for 2x2, 2 for 4x4.
     * Throws std::invalid_argument for any other size.
     */
    uint64_t gate_nqubits(const gate_matrix_t & matrix);

    /*
     * Throws std::invalid_argument if the matrix is not 2x2 or 4x4, or is not
     * unitary.
     */
    void validate_gate_matrix(const gate_key & key, const gate_matrix_t & matrix);
} // namespace qsimu::core

#endif
