#ifndef QSIMU_BACKEND_ENGINE_HPP
#define QSIMU_BACKEND_ENGINE_HPP

#include <cstdint>

namespace qsimu::backend {
    /*
     * TODO(student): your simulation engine (statevector, tensor network...).
     * This class is a placeholder, replace it. You can add as many files as
     * you need in src/backend/ and include/qsimu/backend/.
     */
    class engine {
    private:
        uint64_t _nqubits;
    public:
        explicit engine(uint64_t nqubits) : _nqubits(nqubits) {}

        uint64_t get_nqubits() const noexcept { return _nqubits; }
    };
} // namespace qsimu::backend

#endif
