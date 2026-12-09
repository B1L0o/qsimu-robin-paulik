"""Cross-checks the backend's sampling against Qiskit's reference simulator.

Skipped if qiskit is not installed (it is not in CI).
"""

import math

import pytest

qiskit = pytest.importorskip("qiskit")
qiskit_aer = pytest.importorskip("qiskit_aer")

from qsimu.core import Circuit, Instruction, RunMode

NBSHOTS = 8192
SEED = 1234

# Clifford circuits only: probabilities are multiples of 0.25, far above the
# sampling noise (~0.01).
TOLERANCE = 0.05

# qsimu gate id -> QuantumCircuit method.
QISKIT_METHODS = {
    "I": "id",
    "H": "h",
    "X": "x",
    "Y": "y",
    "Z": "z",
    "CX": "cx",
    "CY": "cy",
    "CZ": "cz",
    "RX": "rx",
    "RY": "ry",
    "RZ": "rz",
}

# name -> (nqubits, ops), ops being the (gate_id, qubits) list.
CIRCUITS = {
    "x_on_first_qubit": (2, [("X", [0])]),
    "x_on_last_qubit": (3, [("X", [2])]),
    "identity_is_a_noop": (2, [("H", [0]), ("I", [1])]),
    "bell_pair": (2, [("H", [0]), ("CX", [0, 1])]),
    "ghz": (4, [("H", [0]), ("CX", [0, 1]), ("CX", [1, 2]), ("CX", [2, 3])]),
    "flip_all": (3, [("X", [0]), ("X", [1]), ("X", [2])]),
    # Asymmetric circuits, to catch a reversed qubit order.
    "bell_pair_with_idle_qubit": (3, [("H", [0]), ("CX", [0, 1])]),
    "cy_with_idle_first_qubit": (3, [("H", [1]), ("CY", [1, 2])]),
    # H P H turns a phase into a bit flip, so X, Y and Z can be told apart.
    "x_between_hadamards": (1, [("H", [0]), ("X", [0]), ("H", [0])]),
    "y_between_hadamards": (1, [("H", [0]), ("Y", [0]), ("H", [0])]),
    "z_between_hadamards": (1, [("H", [0]), ("Z", [0]), ("H", [0])]),
    "cz_conjugated_into_cx": (2, [("H", [0]), ("H", [1]), ("CZ", [0, 1]), ("H", [1])]),
    "cy_on_superposition": (2, [("H", [0]), ("CY", [0, 1])]),
    "control_above_target": (3, [("H", [2]), ("CX", [2, 0]), ("X", [1])]),
    "non_adjacent_control": (3, [("X", [0]), ("CX", [0, 2])]),
    # A third element in an op is the gate's params.
    "rotation_on_idle_register": (3, [("RY", [1], [math.pi / 3]), ("X", [2])]),
    "rotation_on_entangled_pair": (
        2,
        [("H", [0]), ("CX", [0, 1]), ("RZ", [1], [math.pi / 2]), ("H", [0]), ("H", [1])],
    ),
}

# 0 (identity), angles giving irrational amplitudes, and pi.
ROTATION_ANGLES = [0.0, math.pi / 4, math.pi / 3, math.pi / 2, 2 * math.pi / 3, math.pi]


def _qsimu_probabilities(qpu, nqubits, ops, custom_gates=None):
    circuit = Circuit(nqubits)
    # Custom gates are defined on the circuit.
    for id_, matrix in (custom_gates or {}).items():
        circuit.define_gate(id_, matrix)

    for op in ops:
        gate, qubits = op[0], op[1]
        params = op[2] if len(op) > 2 else None
        circuit.add(Instruction(gate, qubits, params=params))

    samples = qpu.run(circuit, None, RunMode.SAMPLE, NBSHOTS).samples
    return {state: count / NBSHOTS for state, count in samples.items()}


def _qiskit_probabilities(nqubits, ops):
    circuit = qiskit.QuantumCircuit(nqubits)
    for op in ops:
        gate, qubits = op[0], op[1]
        params = op[2] if len(op) > 2 else []
        getattr(circuit, QISKIT_METHODS[gate])(*params, *qubits)
    circuit.measure_all()

    simulator = qiskit_aer.AerSimulator()
    counts = (
        simulator.run(qiskit.transpile(circuit, simulator), shots=NBSHOTS, seed_simulator=SEED)
        .result()
        .get_counts()
    )
    # Qiskit puts qubit 0 last in a bitstring, qsimu in the most significant bit.
    return {int(bits[::-1], 2): count / NBSHOTS for bits, count in counts.items()}


def _assert_same_distribution(nqubits, ours, reference):
    for state in set(ours) | set(reference):
        assert ours.get(state, 0.0) == pytest.approx(reference.get(state, 0.0), abs=TOLERANCE), (
            f"state |{state:0{nqubits}b}>: qsimu {ours.get(state, 0.0)}, qiskit {reference.get(state, 0.0)}"
        )


@pytest.mark.parametrize("name", list(CIRCUITS))
def test_sampling_matches_qiskit(qpu, name):
    nqubits, ops = CIRCUITS[name]

    _assert_same_distribution(
        nqubits,
        _qsimu_probabilities(qpu, nqubits, ops),
        _qiskit_probabilities(nqubits, ops),
    )


@pytest.mark.parametrize("gate", ["RX", "RY", "RZ"])
@pytest.mark.parametrize("angle", ROTATION_ANGLES)
def test_rotation_matches_qiskit(qpu, gate, angle):
    # H RZ H makes the phase visible. Checks R_P(theta) = exp(-i * theta / 2 * P).
    ops = [("H", [0]), (gate, [0], [angle]), ("H", [0])]

    _assert_same_distribution(1, _qsimu_probabilities(qpu, 1, ops), _qiskit_probabilities(1, ops))


# Gates that are not built-in, checked against Qiskit. S and T have complex
# matrices, which catches conjugation errors.
CUSTOM_GATES = {
    "S": ([[1, 0], [0, 1j]], "s"),
    "T": ([[1, 0], [0, (1 + 1j) / math.sqrt(2)]], "t"),
    "SWAP": ([[1, 0, 0, 0], [0, 0, 1, 0], [0, 1, 0, 0], [0, 0, 0, 1]], "swap"),
}


@pytest.mark.parametrize("name", list(CUSTOM_GATES))
def test_registered_gate_matches_qiskit(qpu, name):
    matrix, qiskit_method = CUSTOM_GATES[name]
    nqubits = 2 if len(matrix) == 4 else 1
    qubits = [0, 1] if nqubits == 2 else [0]

    # H sandwich for phase gates. The two-qubit case starts with an X so a swap
    # is visible.
    if nqubits == 2:
        ops = [("X", [0]), (name, qubits)]
    else:
        ops = [("H", [0]), (name, qubits), ("H", [0])]

    ours = _qsimu_probabilities(qpu, nqubits, ops, custom_gates={name: matrix})

    circuit = qiskit.QuantumCircuit(nqubits)
    if nqubits == 2:
        circuit.x(0)
        getattr(circuit, qiskit_method)(0, 1)
    else:
        circuit.h(0)
        getattr(circuit, qiskit_method)(0)
        circuit.h(0)
    circuit.measure_all()

    simulator = qiskit_aer.AerSimulator()
    counts = (
        simulator.run(qiskit.transpile(circuit, simulator), shots=NBSHOTS, seed_simulator=SEED)
        .result()
        .get_counts()
    )
    reference = {int(bits[::-1], 2): count / NBSHOTS for bits, count in counts.items()}

    _assert_same_distribution(nqubits, ours, reference)
