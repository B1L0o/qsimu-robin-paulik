#include "gtest/gtest.h"

#include <stdexcept>

#include "qsimu/core/gate.hpp"

using namespace qsimu::core;


TEST(gate_key, a_name_alone_is_a_key) {
    const gate_key key = "H";
    EXPECT_EQ(key.name, "H");
    EXPECT_TRUE(key.params.empty());
    EXPECT_EQ(key.to_string(), "H");
}


TEST(gate_key, parameters_are_part_of_the_identity) {
    const gate_key half{ "RZ", { 1.57 } };
    const gate_key quarter{ "RZ", { 0.78 } };

    EXPECT_NE(half, quarter);
    EXPECT_EQ(half, (gate_key{ "RZ", { 1.57 } }));
    EXPECT_EQ(half.to_string(), "RZ[1.57]");
}


TEST(gate_key, orders_as_a_dictionary_key) {
    gate_dict_t gates;
    gates[{ "RZ", { 1.57 } }] = { 1., 0., 0., 1. };
    gates[{ "RZ", { 0.78 } }] = { 1., 0., 0., 1. };
    gates["H"] = { 1., 0., 0., 1. };

    // Two angles are two gates; the same angle twice is one.
    EXPECT_EQ(gates.size(), 3);
    gates[{ "RZ", { 1.57 } }] = { 1., 0., 0., 1. };
    EXPECT_EQ(gates.size(), 3);
}


TEST(builtin_gate_matrix, knows_the_built_in_set_and_nothing_else) {
    ASSERT_TRUE(builtin_gate_matrix("H").has_value());
    EXPECT_EQ(builtin_gate_matrix("H").value().size(), 4UL);
    EXPECT_EQ(builtin_gate_matrix("CZ").value().size(), 16UL);

    // Not built-in: must be defined on the circuit.
    EXPECT_FALSE(builtin_gate_matrix("SWAP").has_value());
    EXPECT_TRUE(is_builtin_gate("CX"));
    EXPECT_FALSE(is_builtin_gate("SWAP"));
}


TEST(builtin_gate_matrix, a_rotation_needs_its_angle) {
    EXPECT_THROW(builtin_gate_matrix("RZ"), std::invalid_argument);
    EXPECT_TRUE(builtin_gate_matrix({ "RZ", { 1.57 } }).has_value());
}


TEST(builtin_gate_matrix, a_fixed_gate_takes_no_angle) {
    EXPECT_THROW(builtin_gate_matrix({ "H", { 1.57 } }), std::invalid_argument);
}


TEST(builtin_gate_matrix, a_rotation_by_zero_is_the_identity) {
    const auto rz = builtin_gate_matrix({ "RZ", { 0. } }).value();
    EXPECT_NEAR(rz[0].real(), 1., 1e-12);
    EXPECT_NEAR(rz[3].real(), 1., 1e-12);
    EXPECT_NEAR(std::abs(rz[1]), 0., 1e-12);
}


TEST(gate_nqubits, reads_the_width_off_the_matrix) {
    EXPECT_EQ(gate_nqubits(builtin_gate_matrix("X").value()), 1UL);
    EXPECT_EQ(gate_nqubits(builtin_gate_matrix("CX").value()), 2UL);
    EXPECT_THROW(gate_nqubits({ 1., 0., 0. }), std::invalid_argument);
}


TEST(validate_gate_matrix, rejects_what_cannot_define_a_gate) {
    // Neither 2x2 nor 4x4.
    EXPECT_THROW(validate_gate_matrix("BAD", { 1., 0., 0. }), std::invalid_argument);
    // Not unitary.
    EXPECT_THROW(validate_gate_matrix("BAD", { 2., 0., 0., 1. }), std::invalid_argument);
    // A genuine SWAP goes through.
    EXPECT_NO_THROW(validate_gate_matrix("SWAP", {
        1., 0., 0., 0.,
        0., 0., 1., 0.,
        0., 1., 0., 0.,
        0., 0., 0., 1.
    }));
}


TEST(validate_gate_matrix, accepts_every_built_in) {
    for (const auto & name : { "I", "H", "X", "Y", "Z", "CX", "CY", "CZ" })
        EXPECT_NO_THROW(validate_gate_matrix(name, builtin_gate_matrix(name).value()));

    for (const auto & name : { "RX", "RY", "RZ" })
        EXPECT_NO_THROW(validate_gate_matrix(name, builtin_gate_matrix({ name, { 0.7 } }).value()));
}
