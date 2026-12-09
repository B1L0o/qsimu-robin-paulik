#include <cmath>
#include <format>
#include <sstream>
#include <stdexcept>

#include "qsimu/core/gate.hpp"


namespace {
    using namespace qsimu::core;

    const std::complex<double> I_UNIT(0., 1.);
    const double SQRT_HALF = 1. / std::sqrt(2.);

    /*
     * Built-in gates without parameters, flat and row-major. Rotations are
     * built from their angle in builtin_gate_matrix().
     */
    const std::map<std::string, gate_matrix_t> FIXED_GATES = {
        { "I",  { 1., 0., 0., 1. } },
        { "H",  { SQRT_HALF, SQRT_HALF, SQRT_HALF, -SQRT_HALF } },
        { "X",  { 0., 1., 1., 0. } },
        { "Y",  { 0., -I_UNIT, I_UNIT, 0. } },
        { "Z",  { 1., 0., 0., -1. } },
        { "CX", {
            1., 0., 0., 0.,
            0., 1., 0., 0.,
            0., 0., 0., 1.,
            0., 0., 1., 0.
        } },
        { "CY", {
            1., 0., 0., 0.,
            0., 1., 0., 0.,
            0., 0., 0., -I_UNIT,
            0., 0., I_UNIT, 0.
        } },
        { "CZ", {
            1., 0., 0., 0.,
            0., 1., 0., 0.,
            0., 0., 1., 0.,
            0., 0., 0., -1.
        } },
    };

    bool is_rotation(const std::string & name) {
        return name == "RX" || name == "RY" || name == "RZ";
    }

    /* R_P(theta) = exp(-i * theta / 2 * P) */
    gate_matrix_t rotation_matrix(const std::string & name, const double theta) {
        const auto cos_half = std::cos(theta / 2.);
        const auto sin_half = std::sin(theta / 2.);

        if (name == "RX")
            return { cos_half, -I_UNIT * sin_half, -I_UNIT * sin_half, cos_half };
        if (name == "RY")
            return { cos_half, -sin_half, sin_half, cos_half };

        return {
            std::exp(std::complex<double>(0., -theta / 2.)), 0.,
            0., std::exp(std::complex<double>(0., theta / 2.))
        };
    }
} // namespace


namespace qsimu::core {
    std::string gate_key::to_string() const {
        if (params.empty())
            return name;

        std::stringstream ss;
        ss << name << "[";
        for (auto idx = 0UL; idx < params.size(); ++idx) {
            ss << params[idx];
            if (idx < params.size() - 1UL)
                ss << ", ";
        }
        ss << "]";
        return ss.str();
    }


    bool is_builtin_gate(const std::string & name) {
        return FIXED_GATES.contains(name) || is_rotation(name);
    }


    std::optional<gate_matrix_t> builtin_gate_matrix(const gate_key & key) {
        if (is_rotation(key.name)) {
            if (key.params.size() != 1UL)
                throw std::invalid_argument(std::format(
                    "Gate {} takes exactly one parameter, its rotation angle.", key.name
                ));

            return rotation_matrix(key.name, key.params.front());
        }

        const auto fixed = FIXED_GATES.find(key.name);
        if (fixed == FIXED_GATES.end())
            return std::nullopt;

        if (!key.params.empty())
            throw std::invalid_argument(std::format(
                "Gate {} takes no parameter, got {}.", key.name, key.params.size()
            ));

        return fixed->second;
    }


    uint64_t gate_nqubits(const gate_matrix_t & matrix) {
        switch (matrix.size()) {
        case 4UL:
            return 1UL;
        case 16UL:
            return 2UL;
        default:
            throw std::invalid_argument(std::format(
                "A gate matrix holds 4 entries (1 qubit) or 16 (2 qubits), got {}.", matrix.size()
            ));
        }
    }


    void validate_gate_matrix(const gate_key & key, const gate_matrix_t & matrix) {
        const auto dim = (gate_nqubits(matrix) == 1UL) ? 2UL : 4UL;

        // Check that M^dagger M is the identity.
        for (auto row = 0UL; row < dim; ++row) {
            for (auto col = 0UL; col < dim; ++col) {
                std::complex<double> dot = 0.;
                for (auto idx = 0UL; idx < dim; ++idx)
                    dot += std::conj(matrix[idx * dim + row]) * matrix[idx * dim + col];

                const auto expected = (row == col) ? std::complex<double>(1.) : std::complex<double>(0.);
                if (std::abs(dot - expected) > 1e-9)
                    throw std::invalid_argument(std::format(
                        "Gate matrix {} is not unitary.", key.to_string()
                    ));
            }
        }
    }
} // namespace qsimu::core
