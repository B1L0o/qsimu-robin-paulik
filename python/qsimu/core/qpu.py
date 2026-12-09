"""Base class of every backend's Qpu."""

import random

from qsimu.core._core import RunMode

DEFAULT_NBSHOTS = 1024


class QpuBase:
    """A backend: something that runs a circuit.

    Two qpus built with the same `seed` give the same results for the same
    sequence of runs. `seed=None` means non-deterministic.
    """

    def __init__(self, seed=None):
        self.seed = seed
        self._rng = random.Random(seed)

    def next_seed(self) -> int:
        """A new 64-bit seed, to use for one run."""
        return self._rng.getrandbits(64)

    def run(
        self,
        circuit,
        observable=None,
        run_mode=RunMode.SAMPLE,
        nbshots: int = DEFAULT_NBSHOTS,
    ):
        """Runs `circuit` and returns a Result.

        Result(samples=...) for a SAMPLE run, Result(value=...) for an
        OBSERVABLE run.
        """
        raise NotImplementedError("This qpu does not implement run().")
