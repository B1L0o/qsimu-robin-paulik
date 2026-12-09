# qsimu — a quantum circuit emulator

You are going to implement the core of a quantum emulator in C++:
first the base types describing a quantum circuit, then your own **backend** (also known as QPU), the engine that will execute those circuits and return measurements.

The project is driven from Python, but the computing must be done in C++.

Here is an example of the Python interface:
```python
from qsimu.core import Circuit
from qsimu.backend import Qpu

circuit = Circuit(2)
circuit.H(0)
circuit.CX(0, 1)

result = Qpu().run(circuit)
print(result.samples)   # {0: ~512, 3: ~512}: a Bell pair
```

---

## I. The project
### Part 1 — the core (C++)

Core is almost entirely provided. It has holes though, marked as
`// TODO(student): ...`

| Files | To implement |
|---|---|
| `include/qsimu/core/instruction.hpp` | `instruction<N>::get_qubits()` and `to_string()` (template in the header) |
| `src/core/instruction.cpp` | `get_id()`, `get_params()` |
| `src/core/circuit.cpp` | `circuit::add()`: resolve gate, check sizes, increase size, add an instruction |
| `src/core/result.cpp` | ctors, `is_samples()` / `is_value()`, `get_samples()` / `get_value()` |

### Part 2 — the backend

This is the largest part of the project. The implementation is up to you.
There are 2 constraints:

1. **The emulation engine must be written in C++** inside `src/backend/` and
   `include/qsimu/backend/`. The provided `engine` is a placeholder so the project compiles. You should replace it.
2. **`Qpu.run()` must be written in Python** inside `python/qsimu/backend/qpu.py`.
   It is the only interface that will be run to test your work. It iterates through a quantum circuit and calls your C++ engine exposed via pybind11 in `src/pybind/backend.cpp`.

What `run()` should be able to do:

- **Sampling** (`RunMode.SAMPLE`): returns `Result(samples={state: count})` over `nbshots` shots, where `state` is an integer. Qubit 0 is the most significant bit (MSB) of the state: on 2 qubits, `|10>` is `2`.
- **Observable measurement** (`RunMode.OBSERVABLE`): returns a `Result(value=<expectation value>)`. An observable is a list of terms `(pauli_str, qubits)`, and the observable is their sum.
  `[("ZZ", [0, 1])]` equals <Z₀Z₁>, `[("Z", [0]), ("Z", [1])]` equals <Z₀> + <Z₁>.
- **Execute any gate**, including custom gates defined by the user (`circuit.define_gate(...)`). You never need to recognise a gate by its name: `circuit.gate_matrix(instruction.gate)` gives you its flat matrix in row-major representation (4 coeffs for 1 qubit gates, 16 coeffs for 2 qubit gates).
- **Be reproducible**: `Qpu(seed=s)` must give the same results for the same seed. `self.next_seed()` (from `QpuBase`) gives a new seed for each run.
- **Raise `RuntimeError`** for an `OBSERVABLE` run without an observable, and for a circuit too wide for your backend (rather than running out of memory).

The docstring of `run()` in `qpu.py` details all of that. 

---

## II. Install and compile
Requirements: a C++20 compiler (GCC ≥ 11 or Clang ≥ 14), CMake ≥ 3.20,
GoogleTest, Python ≥ 3.9. On Ubuntu/Debian:

```sh
sudo apt install build-essential cmake libgtest-dev libeigen3-dev
```

Eigen is installed in CI: you can use it, but you don't have to.

### C++ side: compile and run tests
You should use the provided `build` **script** to build your project and run your tests. The build directory is named `build_dir/`.
It builds in `Release` by default, like the CI.
```sh
./build check-core      # core tests
./build check-backend   # your own tests
./build check           # all tests
```
For debugging, prefix with `CMAKE_BUILD_TYPE=Debug` (adds `-g`).

### Python side: install the package

You can do that once in your favorite python environment:
```sh
pip install scikit-build-core pybind11 pytest
pip install -e . --no-build-isolation
```

After that, every `import qsimu...` automatically recompiles the modified C++ code.
A compilation error is raised at import time. You should not have to launch `pip` again.

To run only the python tests:
```sh
python3 -m pytest tests/python -q
```

---

## III. Repository layout

```
include/qsimu/core/     core's headers           (part 1)
src/core/               core's implementation    (part 1)
include/qsimu/backend/  your headers             (part 2)
src/backend/            your C++ engine          (part 2)
src/pybind/backend.cpp  your python bindings     (part 2)
python/qsimu/backend/   your Qpu.run()           (part 2)
tests/core/             core tests               (provided)
tests/backend/          your tests               (todo)
tests/python/           functional tests         (provided)
```

**Do not modify** the provided tests (`tests/core/`, `tests/python/`) nor `.github/workflows/grading.yml`. Grading uses the original versions.

---

## IV. Grading

On each `git push`, on any branch, GitHub Actions compiles your project and runs the tests. Your group score displays in the **Actions** tab, on
the **Summary** page of the run.

| Step | What's tested | Points |
|---|---|---|
| core-cpp | `check-core` | 40 |
| backend-cpp | `check-backend` | 20 |
| core-types | `tests/python/test_core_types.py` | 10 |
| sampling | `tests/python/test_sampling.py` | 15 |
| custom-gates | `tests/python/test_custom_gates.py` | 5 |
| observables | `tests/python/test_observables.py` | 10 |
| **Total** | | **100** |

Each step is **all or nothing**: a single failing test gives 0 for the whole step. A project that doesn't compile gets 0 everywhere.

The initial repository scores **20/100**: only the backend placeholder test passes.

In addition to that automatic score, your code will be reviewed (engine design, C++ code quality, the tests you wrote).

The CI score counts for 70% of the final grade, the review for 30%.