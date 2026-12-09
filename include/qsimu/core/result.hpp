#ifndef QSIMU_CORE_RESULT_HPP
#define QSIMU_CORE_RESULT_HPP

#include <complex>
#include <cstdint>
#include <map>
#include <variant>

namespace qsimu::core {
    /**
     * Number of times each basis state was measured in a SAMPLE run.
     */
    using samples_t = std::map<uint64_t, uint64_t>;

    /**
     * Expectation value measured by an OBSERVABLE run.
     */
    using obs_value_t = std::complex<double>;

    /**
     * Result of a run: samples (SAMPLE run) or an expectation value
     * (OBSERVABLE run), never both.
     */
    class result {
    private:
        std::variant<samples_t, obs_value_t> _data;
    public:
        explicit result(samples_t samples);
        explicit result(obs_value_t value);

        bool is_samples() const;
        bool is_value() const;

        /**
         * Throws std::bad_variant_access if the result holds a value.
         */
        const samples_t & get_samples() const;

        /**
         * Throws std::bad_variant_access if the result holds samples.
         */
        obs_value_t get_value() const;
    };
} // namespace qsimu::core

#endif
