"""Your Qpu. The grading tests only use Qpu.run()."""

from qsimu.core import RunMode, QpuBase, Result

from qsimu.backend import _backend  # noqa: F401  (your compiled engine)

DEFAULT_NBSHOTS = 1024


class Qpu(QpuBase):
    """TODO(student): your qpu.

    A Qpu must run circuits of any width. Add your own settings to
    __init__ if you need some, and call super().__init__(seed).

    Qpu(seed=s) must be reproducible: same seed, same results. Use
    self.next_seed() to get a seed for each run.
    """

    def run(
        self,
        circuit,
        observable=None,
        run_mode=RunMode.SAMPLE,
        nbshots: int = DEFAULT_NBSHOTS,
    ):
        """TODO(student): run `circuit` and return a Result.

        `circuit.nqubits` is the number of qubits and
        `circuit.get_instructions()` the list of instructions. Each instruction
        has a `gate` and the `qubits` it acts on.
        `circuit.gate_matrix(instruction.gate)` returns the gate's matrix,
        flat and row-major (4 entries for 1 qubit, 16 for 2 qubits):

            for instruction in circuit.get_instructions():
                matrix = circuit.gate_matrix(instruction.gate)
                ...  # apply it to instruction.qubits

        SAMPLE run: return Result(samples={state: count}) over `nbshots`
        shots. `state` is an int, qubit 0 is its most significant bit.

        OBSERVABLE run: return Result(value=<expectation value>).
        `observable` is a list of terms (pauli_string, qubits), and the
        observable is the sum of its terms:
            [("ZZ", [0, 1])]          ->  <Z0 Z1>
            [("Z", [0]), ("Z", [1])]  ->  <Z0> + <Z1>

        Raise RuntimeError for an OBSERVABLE run without observable, and for
        a circuit too wide for your backend.
        """
        raise NotImplementedError("run: not implemented")
