"""Tests of the qsimu.core types. No backend needed."""

import pytest

from qsimu.core import Circuit, GateKey, Instruction, RunMode, QpuBase, Result
from qsimu.core import gates


class DummyQpu(QpuBase):
    """A qpu that runs nothing: it just reports what it was handed."""

    def run(self, circuit, observable=None, run_mode=RunMode.SAMPLE, nbshots=1024):
        return Result(samples={circuit.nqubits: nbshots})


def test_instruction_exposes_its_data():
    instruction = Instruction(gates.X, [1])

    assert instruction.id == "X"
    assert instruction.qubits == [1]
    assert instruction.params == []
    assert instruction.gate == GateKey("X")


def test_instruction_formats_itself_through_the_core():
    assert str(Instruction(gates.X, [0])) == "X(0)"
    assert str(Instruction(gates.CX, [0, 1])) == "CX(0, 1)"
    assert str(Instruction("RZ", [0], params=[1.57])) == "RZ[1.57](0)"


def test_instruction_rejects_unsupported_qubit_counts():
    with pytest.raises(ValueError):
        Instruction(gates.X, [0, 1, 2])


def test_instruction_is_reusable_across_circuits():
    # add() must not consume the Instruction: adding it twice must work.
    flip = Instruction(gates.X, [0])

    first, second = Circuit(1), Circuit(1)
    first.add(flip)
    second.add(flip)
    second.add(flip)

    assert len(first) == 1
    assert len(second) == 2


def test_circuit_carries_its_register_width():
    assert Circuit(4).nqubits == 4


def test_add_gate_rejects_unsupported_qubit_counts():
    circuit = Circuit(3)
    with pytest.raises(ValueError):
        circuit.add_gate(gates.X, [0, 1, 2])


def test_get_instructions_reads_a_circuit_back():
    # Instructions read back must match the ones added.
    circuit = Circuit(2)
    circuit.H(0)
    circuit.add(Instruction(gates.CX, [0, 1]))
    circuit.add_gate(gates.RZ, [1], params=[1.57])

    instructions = circuit.get_instructions()
    assert len(circuit) == len(instructions) == 3
    assert [i.id for i in instructions] == ["H", "CX", "RZ"]
    assert [i.qubits for i in instructions] == [[0], [0, 1], [1]]
    assert [i.params for i in instructions] == [[], [], [1.57]]


def test_gate_helpers_match_add_gate():
    helpers = Circuit(2)
    helpers.H(0)
    helpers.CX(0, 1)

    explicit = Circuit(2)
    explicit.add_gate(gates.H, [0])
    explicit.add(Instruction(gates.CX, [0, 1]))

    assert [(i.id, i.qubits) for i in helpers.get_instructions()] == [
        (i.id, i.qubits) for i in explicit.get_instructions()
    ]


# --------------------------------------------------------------------- results
#
# A Result holds samples or a value, never both. The other one reads as None.


def test_a_result_holds_samples():
    result = Result(samples={0: 512, 3: 512})

    assert result.samples == {0: 512, 3: 512}
    assert result.value is None


def test_a_result_holds_an_observable_value():
    result = Result(value=0.5 - 0.25j)

    assert result.value == 0.5 - 0.25j
    assert result.samples is None


def test_empty_samples_are_still_samples():
    # An empty sample map is still a sample result.
    result = Result(samples={})

    assert result.samples == {}
    assert result.value is None


def test_a_result_is_one_or_the_other():
    with pytest.raises(ValueError):
        Result(samples={0: 1}, value=1.0)

    with pytest.raises(ValueError):
        Result()


def test_a_result_is_built_by_name_only():
    # samples= and value= are keyword-only.
    with pytest.raises(TypeError):
        Result({0: 1})


def test_qpu_base_can_be_subclassed_from_python():
    qpu = DummyQpu()

    assert isinstance(qpu, QpuBase)
    assert qpu.run(Circuit(3), nbshots=8).samples == {3: 8}


def test_qpu_base_seed_is_reproducible():
    assert DummyQpu(seed=7).seed == 7
    assert DummyQpu().seed is None
    assert DummyQpu(seed=7).next_seed() == DummyQpu(seed=7).next_seed()


def test_qpu_base_cannot_be_instantiated_and_run_on_its_own():
    # QpuBase.run() raises if a backend does not implement it.
    with pytest.raises(RuntimeError):
        QpuBase().run(Circuit(1))


# --------------------------------------------------------- the gate dictionary
#
# A circuit stores the matrix of every gate it uses, and rejects unknown or
# invalid gates when they are added.

SWAP = [[1, 0, 0, 0], [0, 0, 1, 0], [0, 1, 0, 0], [0, 0, 0, 1]]
S = [[1, 0], [0, 1j]]


def test_a_builtin_gate_defines_itself_on_first_use():
    circuit = Circuit(2)
    circuit.H(0).CX(0, 1)

    assert {str(key) for key in circuit.gates} == {"H", "CX"}
    assert len(circuit.gate_matrix("H")) == 4
    assert len(circuit.gate_matrix("CX")) == 16


def test_a_gate_used_twice_is_defined_once():
    circuit = Circuit(2)
    circuit.H(0).H(1).CX(0, 1)

    assert len(circuit.gates) == 2


def test_an_angle_is_part_of_what_identifies_a_gate():
    circuit = Circuit(1)
    circuit.RZ(0, 1.57)
    circuit.RZ(0, 0.78)
    circuit.RZ(0, 1.57)

    assert len(circuit) == 3
    assert len(circuit.gates) == 2
    assert circuit.gate_matrix("RZ", params=[1.57]) != circuit.gate_matrix("RZ", params=[0.78])


def test_a_gate_key_reads_back_as_a_value():
    circuit = Circuit(1)
    circuit.RZ(0, 1.57)

    key = circuit.get_instructions()[0].gate
    assert key == GateKey("RZ", [1.57])
    assert str(key) == "RZ[1.57]"
    assert circuit.gates[key] == circuit.gate_matrix(key)


def test_a_gate_of_ones_own_is_defined_then_used_by_name():
    circuit = Circuit(2)
    circuit.define_gate("SWAP", SWAP)
    circuit.add_gate("SWAP", [0, 1])
    circuit.add_gate("SWAP", [0, 1])

    assert len(circuit) == 2
    assert len(circuit.gates) == 1


def test_a_gate_can_be_defined_on_the_way_in():
    circuit = Circuit(1)
    circuit.add_gate("S", [0], matrix=S)
    circuit.add_gate("S", [0])  # known from here on

    assert len(circuit) == 2


def test_a_matrix_may_be_written_flat_or_nested():
    nested = Circuit(1)
    nested.define_gate("S", S)

    flat = Circuit(1)
    flat.define_gate("S", [1, 0, 0, 1j])

    assert nested.gate_matrix("S") == flat.gate_matrix("S")


def test_an_undefined_gate_is_refused_as_the_circuit_is_built():
    circuit = Circuit(1)
    with pytest.raises(ValueError):
        circuit.add_gate("ISWAP", [0])

    assert len(circuit) == 0


def test_a_rotation_without_its_angle_is_refused():
    circuit = Circuit(1)
    with pytest.raises(ValueError):
        circuit.add_gate(gates.RZ, [0])


def test_a_gate_whose_width_does_not_match_the_instruction_is_refused():
    circuit = Circuit(2)
    circuit.define_gate("SWAP", SWAP)

    with pytest.raises(ValueError):
        circuit.add_gate("SWAP", [0])
    with pytest.raises(ValueError):
        circuit.add_gate(gates.RX, [0, 1], params=[3.14])


def test_a_matrix_that_cannot_define_a_gate_is_refused():
    circuit = Circuit(1)

    with pytest.raises(ValueError):  # not unitary
        circuit.define_gate("BAD", [[2, 0], [0, 1]])
    with pytest.raises(ValueError):  # neither 2x2 nor 4x4
        circuit.define_gate("BAD", [[1, 0, 0], [0, 1, 0], [0, 0, 1]])
    with pytest.raises(ValueError):  # not square
        circuit.define_gate("BAD", [[1, 0], [0, 1], [0, 0]])
    with pytest.raises(ValueError):  # a built-in means the same thing everywhere
        circuit.define_gate(gates.X, [[0, 1], [1, 0]])


def test_one_name_means_one_gate():
    circuit = Circuit(1)
    circuit.define_gate("S", S)
    circuit.define_gate("S", S)

    with pytest.raises(ValueError):
        circuit.define_gate("S", [[1, 0], [0, -1]])


def test_the_dictionary_is_per_circuit():
    taught = Circuit(2)
    taught.define_gate("SWAP", SWAP)

    with pytest.raises(ValueError):
        Circuit(2).add_gate("SWAP", [0, 1])


# ------------------------------------------------------------------ the width
#
# The declared width is a minimum: using a qubit past it widens the circuit.

def test_a_declared_width_is_kept_when_instructions_stay_below_it():
    circuit = Circuit(3)
    circuit.X(0)

    assert circuit.nqubits == 3


def test_a_qubit_past_the_declared_width_widens_the_circuit():
    circuit = Circuit(2)
    circuit.X(7)

    assert circuit.nqubits == 8
    assert len(circuit) == 1


def test_a_circuit_declares_no_width_by_default():
    circuit = Circuit()
    assert circuit.nqubits == 0

    circuit.CX(1, 4)
    assert circuit.nqubits == 5
