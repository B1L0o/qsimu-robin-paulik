"""Example circuits."""

from qsimu.core import gates
from qsimu.core._core import Circuit


def bell_pair() -> Circuit:
    """(|00> + |11>) / sqrt(2)"""
    circuit = Circuit(2)
    circuit.add_gate(gates.H, [0])
    circuit.add_gate(gates.CX, [0, 1])
    return circuit


def ghz(nqubits: int) -> Circuit:
    """(|0..0> + |1..1>) / sqrt(2) on nqubits."""
    if nqubits < 1:
        raise ValueError("ghz requires at least 1 qubit")

    circuit = Circuit(nqubits)
    circuit.add_gate(gates.H, [0])
    for qubit in range(nqubits - 1):
        circuit.add_gate(gates.CX, [qubit, qubit + 1])
    return circuit


def flip_all(nqubits: int) -> Circuit:
    """X on every qubit: |0..0> becomes |1..1>."""
    circuit = Circuit(nqubits)
    for qubit in range(nqubits):
        circuit.add_gate(gates.X, [qubit])
    return circuit
