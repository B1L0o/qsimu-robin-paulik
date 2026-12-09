#ifndef QSIMU_CORE_QPU_HPP
#define QSIMU_CORE_QPU_HPP

#include <cstdint>
#include <string>
#include <utility>
#include <vector>


namespace qsimu::core {
    /*
     * SAMPLE: measure the final state. OBSERVABLE: compute the expectation
     * value of an observable.
     */
    enum run_mode_t {
        SAMPLE = 0UL,
        OBSERVABLE = 1UL
    };

    /**
     * A term in the observable, represented as a product of Pauli operators.
     */
    using term_t = std::pair<std::string, std::vector<uint64_t>>;

    /**
     * A collection of terms, representing an observable.
     */
    using observable_t = std::vector<term_t>;
} // namespace qsimu::core

#endif
