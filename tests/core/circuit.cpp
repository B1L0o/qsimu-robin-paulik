#include "gtest/gtest.h"

#include <stdexcept>
#include <vector>

#include "qsimu/core/circuit.hpp"

using namespace qsimu::core;

namespace {
    const gate_matrix_t SWAP = {
        1., 0., 0., 0.,
        0., 0., 1., 0.,
        0., 1., 0., 0.,
        0., 0., 0., 1.
    };

    const gate_matrix_t S = { 1., 0., 0., std::complex<double>(0., 1.) };
} // namespace


TEST(circuit, get_instructions_empty_on_default_construction) {
    circuit c(8);
    EXPECT_TRUE(c.get_instructions().empty());
    EXPECT_TRUE(c.get_gates().empty());
}


TEST(circuit, add_increases_instruction_count) {
    circuit c(8);
    c.add(std::make_unique<single_qubit_instruction>(0, "H"));
    EXPECT_EQ(c.get_instructions().size(), 1);
}


TEST(circuit, add_multiple_increases_instruction_count) {
    circuit c(8);
    c.add(std::make_unique<single_qubit_instruction>(0, "H"));
    c.add(std::make_unique<single_qubit_instruction>(1, "X"));
    EXPECT_EQ(c.get_instructions().size(), 2);
}


TEST(circuit, add_preserves_instruction_order) {
    circuit c(8);
    c.add(std::make_unique<single_qubit_instruction>(0, "H"));
    c.add(std::make_unique<single_qubit_instruction>(1, "X"));
    EXPECT_EQ(c.get_instructions()[0]->get_id(), "H");
    EXPECT_EQ(c.get_instructions()[1]->get_id(), "X");
}


TEST(circuit, add_gate_increases_instruction_count) {
    circuit c(8);
    c.add_gate("H", {0});
    EXPECT_EQ(c.get_instructions().size(), 1);
}


TEST(circuit, add_gate_stores_correct_instruction) {
    circuit c(8);
    c.add_gate("H", {0});
    EXPECT_EQ(c.get_instructions()[0]->get_id(), "H");
}


TEST(circuit, add_gate_and_add_are_consistent) {
    circuit c1(8);
    circuit c2(8);
    c1.add(std::make_unique<single_qubit_instruction>(0, "H"));
    c2.add_gate("H", {0});
    EXPECT_EQ(c1.get_instructions()[0]->get_id(), c2.get_instructions()[0]->get_id());
    EXPECT_EQ(c1.get_gates(), c2.get_gates());
}


TEST(circuit, add_gate_rejects_an_unsupported_qubit_count) {
    circuit c(8);
    EXPECT_THROW(c.add_gate("CCX", {0, 1, 2}), std::invalid_argument);
    EXPECT_TRUE(c.get_instructions().empty());
}


TEST(circuit, add_gate_single_qubit_get_qubits_returns_correct_qubit) {
    circuit c(8);
    c.add_gate("X", {7});
    const auto & qubits = c.get_instructions()[0]->get_qubits();
    ASSERT_EQ(qubits.size(), 1);
    EXPECT_EQ(qubits[0], 7);
}


TEST(circuit, add_gate_two_qubit_get_qubits_returns_correct_qubits) {
    circuit c(8);
    c.add_gate("CZ", {4, 6});
    const auto & qubits = c.get_instructions()[0]->get_qubits();
    ASSERT_EQ(qubits.size(), 2);
    EXPECT_EQ(qubits[0], 4);
    EXPECT_EQ(qubits[1], 6);
}


TEST(circuit, get_qubits_independent_across_instructions) {
    circuit c(8);
    c.add(std::make_unique<single_qubit_instruction>(0, "H"));
    c.add(std::make_unique<two_qubit_instruction>(1, 2, "CX"));
    EXPECT_EQ(c.get_instructions()[0]->get_qubits()[0], 0);
    EXPECT_EQ(c.get_instructions()[1]->get_qubits()[0], 1);
    EXPECT_EQ(c.get_instructions()[1]->get_qubits()[1], 2);
}


TEST(circuit, named_gates_build_the_matching_instruction) {
    circuit c(3);
    c.H(0);
    c.CX(0, 1);
    c.RZ(2, 1.57);

    ASSERT_EQ(c.get_instructions().size(), 3);

    EXPECT_EQ(c.get_instructions()[0]->to_string(), "H(0)");
    EXPECT_EQ(c.get_instructions()[1]->to_string(), "CX(0, 1)");
    EXPECT_EQ(c.get_instructions()[2]->to_string(), "RZ[1.57](2)");
}


TEST(circuit, named_gates_chain) {
    circuit c(2);
    c.X(0).Y(1).Z(0).I(1).CY(0, 1).CZ(1, 0).RX(0, 0.5).RY(1, 0.5);
    EXPECT_EQ(c.get_instructions().size(), 8);
}


/* ---------------------------------------------------------------- the width */

TEST(circuit, carries_its_register_width) {
    circuit c(3);
    EXPECT_EQ(c.get_nqubits(), 3);
}


TEST(circuit, keeps_the_declared_width_when_instructions_stay_below_it) {
    circuit c(3);
    c.H(0);
    EXPECT_EQ(c.get_nqubits(), 3);
}


TEST(circuit, widens_rather_than_rejecting_a_qubit_past_the_declared_width) {
    circuit c(2);
    c.X(7);
    EXPECT_EQ(c.get_nqubits(), 8);
    EXPECT_EQ(c.get_instructions().size(), 1);
}


TEST(circuit, widens_to_the_furthest_qubit_of_a_two_qubit_gate) {
    circuit c;
    c.CX(1, 4);
    EXPECT_EQ(c.get_nqubits(), 5);
}


TEST(circuit, declares_no_width_by_default) {
    circuit c;
    EXPECT_EQ(c.get_nqubits(), 0);
    c.H(0);
    EXPECT_EQ(c.get_nqubits(), 1);
}


/* ------------------------------------------------------- the gate dictionary */

TEST(circuit, a_built_in_gate_defines_itself_on_first_use) {
    circuit c(2);
    c.H(0);

    ASSERT_EQ(c.get_gates().size(), 1);
    EXPECT_EQ(c.get_gate_matrix("H").size(), 4);
    EXPECT_EQ(c.get_gate_matrix("H"), builtin_gate_matrix("H").value());
}


TEST(circuit, a_gate_used_twice_is_defined_once) {
    circuit c(2);
    c.H(0).H(1).CX(0, 1);
    EXPECT_EQ(c.get_gates().size(), 2);
}


TEST(circuit, two_angles_are_two_gates) {
    circuit c(1);
    c.RZ(0, 1.57);
    c.RZ(0, 0.78);
    c.RZ(0, 1.57);

    EXPECT_EQ(c.get_instructions().size(), 3);
    EXPECT_EQ(c.get_gates().size(), 2);
    EXPECT_NE(c.get_gate_matrix({ "RZ", { 1.57 } }), c.get_gate_matrix({ "RZ", { 0.78 } }));
}


TEST(circuit, define_gate_then_use_it_by_name) {
    circuit c(2);
    c.define_gate("SWAP", SWAP);
    c.add_gate("SWAP", {0, 1});

    EXPECT_EQ(c.get_gate_matrix("SWAP"), SWAP);
    EXPECT_EQ(c.get_instructions()[0]->get_id(), "SWAP");
}


TEST(circuit, add_gate_can_define_the_gate_on_the_way_in) {
    circuit c(2);
    c.add_gate("SWAP", SWAP, {0, 1});
    c.add_gate("SWAP", {0, 1});  // known from here on

    EXPECT_EQ(c.get_instructions().size(), 2);
    EXPECT_EQ(c.get_gates().size(), 1);
}


TEST(circuit, rejects_an_undefined_gate) {
    circuit c(2);
    EXPECT_THROW(c.add_gate("SWAP", {0, 1}), std::invalid_argument);
    EXPECT_TRUE(c.get_instructions().empty());
}


TEST(circuit, rejects_a_gate_whose_width_does_not_match_the_instruction) {
    circuit c(2);
    c.define_gate("SWAP", SWAP);

    EXPECT_THROW(c.add_gate("SWAP", {0}), std::invalid_argument);
    EXPECT_THROW(c.add_gate("H", {0, 1}), std::invalid_argument);
    EXPECT_TRUE(c.get_instructions().empty());
}


TEST(circuit, rejects_a_matrix_that_cannot_define_a_gate) {
    circuit c(1);
    EXPECT_THROW(c.define_gate("BAD", { 1., 0., 0. }), std::invalid_argument);
    EXPECT_THROW(c.define_gate("BAD", { 2., 0., 0., 1. }), std::invalid_argument);
}


TEST(circuit, one_name_means_one_gate) {
    circuit c(1);
    c.define_gate("S", S);

    EXPECT_NO_THROW(c.define_gate("S", S));  // the same definition twice is fine
    EXPECT_THROW(c.define_gate("S", { 1., 0., 0., -1. }), std::invalid_argument);
}


TEST(circuit, a_built_in_name_cannot_be_redefined) {
    circuit c(1);
    EXPECT_THROW(c.define_gate("X", { 1., 0., 0., -1. }), std::invalid_argument);
    EXPECT_THROW(c.define_gate("X", builtin_gate_matrix("X").value()), std::invalid_argument);
}


TEST(circuit, the_dictionary_is_per_circuit) {
    circuit taught(2);
    taught.add_gate("SWAP", SWAP, {0, 1});

    circuit fresh(2);
    EXPECT_THROW(fresh.add_gate("SWAP", {0, 1}), std::invalid_argument);
}


TEST(circuit, get_gate_matrix_rejects_a_gate_it_does_not_hold) {
    circuit c(1);
    EXPECT_THROW(c.get_gate_matrix("SWAP"), std::invalid_argument);
    EXPECT_THROW(c.get_gate_matrix("H"), std::invalid_argument);  // not used yet
}
