"""Backend tests, part 1: sampling with built-in gates."""

import math

from qsimu.core import Circuit, QpuBase, RunMode
from qsimu.core import bell_pair, flip_all, gates, ghz

NBSHOTS = 4096


def _samples(qpu, circuit, nbshots=NBSHOTS):
    return qpu.run(circuit, None, RunMode.SAMPLE, nbshots).samples


def test_the_backend_derives_from_qpu_base(qpu):
    assert isinstance(qpu, QpuBase)


def test_same_seed_gives_same_samples(qpu_type):
    circuit = Circuit(6)
    for qubit in range(6):
        circuit.H(qubit)

    first, second = qpu_type(seed=1234), qpu_type(seed=1234)
    for _ in range(2):
        assert _samples(first, circuit) == _samples(second, circuit)


def test_different_seeds_give_different_samples(qpu_type):
    circuit = Circuit(6)
    for qubit in range(6):
        circuit.H(qubit)

    assert _samples(qpu_type(seed=1), circuit) != _samples(qpu_type(seed=2), circuit)


def test_bell_pair_only_correlated_outcomes(qpu):
    result = qpu.run(bell_pair(), None, RunMode.SAMPLE, NBSHOTS)

    # A SAMPLE run returns samples, not a value.
    assert result.value is None
    assert set(result.samples) <= {0, 3}
    assert sum(result.samples.values()) == NBSHOTS


def test_bell_pair_roughly_balanced(qpu):
    samples = _samples(qpu, bell_pair())
    assert abs(samples.get(0, 0) - samples.get(3, 0)) < NBSHOTS * 0.15


def test_ghz_only_correlated_outcomes(qpu):
    nqubits = 5
    samples = _samples(qpu, ghz(nqubits))

    assert set(samples) <= {0, 2 ** nqubits - 1}
    assert sum(samples.values()) == NBSHOTS


def test_flip_all_is_deterministic(qpu):
    nqubits = 3
    assert _samples(qpu, flip_all(nqubits)) == {2 ** nqubits - 1: NBSHOTS}


def test_add_gate_builds_single_and_two_qubit_gates(qpu):
    circuit = Circuit(2)
    circuit.add_gate(gates.X, [0])
    circuit.add_gate(gates.CX, [0, 1])

    assert _samples(qpu, circuit) == {3: NBSHOTS}


def test_idle_qubits_still_count_towards_the_register_width(qpu):
    # The width comes from the circuit: X on qubit 0 of 3 qubits gives 0b100.
    circuit = Circuit(3)
    circuit.X(0)

    assert _samples(qpu, circuit) == {0b100: NBSHOTS}


def test_a_qpu_is_reusable_across_runs(qpu):
    # Every run starts from |0...0>.
    flip = Circuit(1)
    flip.X(0)

    for _ in range(2):
        assert _samples(qpu, flip) == {1: NBSHOTS}


def test_a_qpu_resizes_between_runs(qpu):
    # The same qpu runs circuits of different widths.
    for nqubits in (1, 4, 2):
        assert _samples(qpu, flip_all(nqubits)) == {2 ** nqubits - 1: NBSHOTS}


def test_rx_by_pi_is_a_bit_flip(qpu):
    circuit = Circuit(1)
    circuit.add_gate(gates.RX, [0], params=[math.pi])

    assert _samples(qpu, circuit) == {1: NBSHOTS}


def test_rotation_by_zero_is_a_noop(qpu):
    circuit = Circuit(1)
    circuit.add_gate(gates.RY, [0], params=[0.0])

    assert _samples(qpu, circuit) == {0: NBSHOTS}
