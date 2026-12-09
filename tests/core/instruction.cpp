#include "gtest/gtest.h"

#include "qsimu/core/instruction.hpp"

using namespace qsimu::core;

TEST(instruction_base, get_id) {
    instruction<1> instr({ 0 }, "H");
    EXPECT_EQ(instr.get_id(), "H");
}


TEST(instruction_base, get_params_empty_by_default) {
    instruction<1> instr({ 0 }, "H");
    EXPECT_TRUE(instr.get_params().empty());
}


TEST(instruction_base, get_params_values) {
    instruction<1> instr({ 0 }, { "RZ", { 0.5, 1.5 } });
    ASSERT_EQ(instr.get_params().size(), 2);
    EXPECT_DOUBLE_EQ(instr.get_params()[0], 0.5);
    EXPECT_DOUBLE_EQ(instr.get_params()[1], 1.5);
}


TEST(instruction_base, get_nqubits) {
    EXPECT_EQ(instruction<1>({ 0 }, "H").get_nqubits(), 1);
    EXPECT_EQ(instruction<2>({ 0, 1 }, "CNOT").get_nqubits(), 2);
    EXPECT_EQ(instruction<3>({ 0, 1, 2 }, "CCX").get_nqubits(), 3);
}


TEST(instruction, get_qubits_values) {
    instruction<2> instr({ 3, 7 }, "CNOT");
    EXPECT_EQ(instr.get_qubits()[0], 3);
    EXPECT_EQ(instr.get_qubits()[1], 7);
}


TEST(instruction, get_qubits_size) {
    instruction<3> instr({ 0, 1, 2 }, "CCX");
    EXPECT_EQ(instr.get_qubits().size(), 3);
}


TEST(instruction, distinct_ids) {
    instruction<1> a({ 0 }, "H");
    instruction<1> b({ 0 }, "X");
    EXPECT_NE(a.get_id(), b.get_id());
}


TEST(instruction, to_string_no_params) {
    instruction<1> instr({0}, "H");
    EXPECT_EQ(instr.to_string(), "H(0)");
}


TEST(instruction, to_string_single_param) {
    instruction<1> instr({0}, { "RZ", { 0.5 } });
    EXPECT_EQ(instr.to_string(), "RZ[0.5](0)");
}


TEST(instruction, to_string_multiple_params) {
    instruction<1> instr({0}, { "U", { 0.1, 0.2, 0.3 } });
    EXPECT_EQ(instr.to_string(), "U[0.1, 0.2, 0.3](0)");
}


TEST(instruction, to_string_params_and_multiple_qubits) {
    instruction<2> instr({1, 2}, { "CRZ", { 1.57 } });
    EXPECT_EQ(instr.to_string(), "CRZ[1.57](1, 2)");
}


TEST(instruction, to_string_without_params) {
    instruction<1> instr({0}, "X");
    EXPECT_EQ(instr.to_string(), "X(0)");
}


TEST(instruction, carries_the_key_to_look_up) {
    instruction<1> instr({0}, { "RZ", { 1.57 } });
    EXPECT_EQ(instr.get_gate(), (gate_key{ "RZ", { 1.57 } }));
}
