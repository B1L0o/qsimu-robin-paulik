"""Backend tests, part 3: observables."""

import pytest

from qsimu.core import Circuit, RunMode
from qsimu.core import bell_pair, flip_all

NBSHOTS = 4096


# ----------------------------------------------------------------- observables
#
# An observable is a list of terms (pauli_string, qubits), and is the sum of
# its terms. [("ZZ", [0, 1])] is <Z0 Z1>, [("Z", [0]), ("Z", [1])] is
# <Z0> + <Z1>.


def _value(qpu, circuit, observable):
    result = qpu.run(circuit, observable, RunMode.OBSERVABLE, NBSHOTS)

    # An OBSERVABLE run returns a value, not samples.
    assert result.samples is None
    return result.value


def test_z_on_a_basis_state(qpu):
    assert _value(qpu, Circuit(1), [("Z", [0])]) == pytest.approx(1.0)
    assert _value(qpu, flip_all(1), [("Z", [0])]) == pytest.approx(-1.0)


def test_x_and_z_on_a_superposition(qpu):
    circuit = Circuit(1)
    circuit.H(0)

    # H|0> is an eigenstate of X, and unbiased in Z.
    assert _value(qpu, circuit, [("X", [0])]) == pytest.approx(1.0)
    assert _value(qpu, circuit, [("Z", [0])]) == pytest.approx(0.0, abs=1e-9)


def test_a_term_names_the_qubit_it_acts_on(qpu):
    # Qubit 1 flipped, qubit 0 not: the results must differ.
    circuit = Circuit(2)
    circuit.X(1)

    assert _value(qpu, circuit, [("Z", [0])]) == pytest.approx(1.0)
    assert _value(qpu, circuit, [("Z", [1])]) == pytest.approx(-1.0)


def test_a_term_is_a_product_of_its_paulis(qpu):
    # On a Bell pair, <Z0 Z1> = 1 while <Z0> = <Z1> = 0.
    assert _value(qpu, bell_pair(), [("ZZ", [0, 1])]) == pytest.approx(1.0)
    assert _value(qpu, bell_pair(), [("Z", [0]), ("Z", [1])]) == pytest.approx(0.0, abs=1e-9)


def test_an_observable_is_the_sum_of_its_terms(qpu):
    # Both qubits flipped: <Z0> = <Z1> = -1, so the two terms add up to -2.
    assert _value(qpu, flip_all(2), [("Z", [0]), ("Z", [1])]) == pytest.approx(-2.0)


def test_an_observable_run_needs_an_observable(qpu):
    with pytest.raises(RuntimeError):
        qpu.run(bell_pair(), None, RunMode.OBSERVABLE, NBSHOTS)
