# The backend-agnostic half of qsimu: gates, circuits, instructions and results.
# It depends on nothing else in the repo.
qsimu_add_library(qsimu-core
    gate.cpp
    instruction.cpp
    circuit.cpp
    result.cpp
)
