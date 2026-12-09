"""Your qsimu backend.

    from qsimu.core import Circuit
    from qsimu.backend import Qpu

    circuit = Circuit(2)
    circuit.H(0)
    circuit.CX(0, 1)

    result = Qpu().run(circuit)
    print(result.samples)
"""

from qsimu.backend.qpu import Qpu

__all__ = ["Qpu"]
