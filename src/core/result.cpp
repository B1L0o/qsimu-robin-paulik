#include <utility>

#include "qsimu/core/result.hpp"


namespace qsimu::core {
    result::result(samples_t samples) {
        // TODO(student): hold the samples of a SAMPLE run
    }

    result::result(obs_value_t value) {
        // TODO(student): hold the expectation value of an OBSERVABLE run
    }

    bool result::is_samples() const {
        // TODO(student): say whether this result holds samples
        return false;
    }

    bool result::is_value() const {
        // TODO(student): say whether this result holds an expectation value
        return false;
    }

    const samples_t & result::get_samples() const {
        // TODO(student): return the samples, and throw if this is a value result
        static const samples_t empty{}; return empty;
    }

    obs_value_t result::get_value() const {
        // TODO(student): return the expectation value, and throw if this is a sample result
        return {};
    }
} // namespace qsimu::core
