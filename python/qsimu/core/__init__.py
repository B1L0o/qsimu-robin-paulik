"""Core types: circuits, instructions, results and QpuBase.

    from qsimu.core import Circuit
    from qsimu.sv import Qpu

    circuit = Circuit(2)
    circuit.H(0)
    circuit.CX(0, 1)

    result = Qpu().run(circuit)
    print(result.samples)
"""

from qsimu.core._core import (
    Circuit,
    GateKey,
    Instruction,
    RunMode,
    Result,
)
from qsimu.core.qpu import QpuBase
from qsimu.core import gates
from qsimu.core.circuits import bell_pair, flip_all, ghz

__all__ = [
    "Circuit",
    "GateKey",
    "Instruction",
    "RunMode",
    "QpuBase",
    "Result",
    "gates",
    "bell_pair",
    "flip_all",
    "ghz",
]
