"""Backend tests, part 2: custom gates."""

import math

from qsimu.core import Circuit, RunMode

NBSHOTS = 4096

SQRT_HALF = math.sqrt(0.5)

# RY(pi/2) and SWAP are not built-in gates.
RY90 = [[SQRT_HALF, -SQRT_HALF], [SQRT_HALF, SQRT_HALF]]
SWAP = [[1, 0, 0, 0], [0, 0, 1, 0], [0, 1, 0, 0], [0, 0, 0, 1]]
# S = diag(1, i): its phase only shows through interference.
S = [[1, 0], [0, 1j]]


def _samples(qpu, circuit, nbshots=NBSHOTS):
    return qpu.run(circuit, None, RunMode.SAMPLE, nbshots).samples


def test_a_gate_defined_on_the_circuit_runs(qpu):
    circuit = Circuit(1)
    circuit.define_gate("RY90", RY90)
    circuit.add_gate("RY90", [0])
    circuit.add_gate("RY90", [0])

    # Two 90 degree rotations make a full bit flip.
    assert _samples(qpu, circuit) == {1: NBSHOTS}


def test_a_two_qubit_gate_defined_on_the_way_in_runs(qpu):
    circuit = Circuit(2)
    circuit.X(0)
    circuit.add_gate("SWAP", [0, 1], matrix=SWAP)

    # Qubit 0 is the high bit, so the excitation on qubit 1 gives 0b01.
    assert _samples(qpu, circuit) == {1: NBSHOTS}


def test_a_gate_with_complex_entries_interferes(qpu):
    circuit = Circuit(1)
    circuit.define_gate("S", S)
    circuit.H(0)
    circuit.add_gate("S", [0])
    circuit.H(0)

    # H S H is not the identity: it gives a balanced superposition.
    samples = _samples(qpu, circuit)
    assert set(samples) == {0, 1}
    assert abs(samples[0] - samples[1]) < NBSHOTS * 0.15


def test_a_definition_travels_with_the_circuit(qpu, qpu_type):
    circuit = Circuit(1)
    circuit.define_gate("RY90", RY90)
    circuit.add_gate("RY90", [0])
    circuit.add_gate("RY90", [0])

    # The gate is defined on the circuit, so any fresh qpu can run it.
    assert _samples(qpu, circuit) == {1: NBSHOTS}
    assert _samples(qpu_type(), circuit) == {1: NBSHOTS}
