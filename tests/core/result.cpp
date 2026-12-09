#include <gtest/gtest.h>

#include "qsimu/core/result.hpp"

using namespace qsimu::core;


static samples_t make_samples() {
    return { {0b00, 42UL}, {0b01, 8UL}, {0b10, 50UL} };
}


TEST(result, samples_result_holds_samples_and_nothing_else) {
    result r(make_samples());

    EXPECT_TRUE(r.is_samples());
    EXPECT_FALSE(r.is_value());
    EXPECT_EQ(r.get_samples().size(), 3);
}


TEST(result, value_result_holds_a_value_and_nothing_else) {
    const obs_value_t obs{0.5, -0.3};
    result r(obs);

    EXPECT_TRUE(r.is_value());
    EXPECT_FALSE(r.is_samples());
    EXPECT_EQ(r.get_value(), obs);
}


TEST(result, empty_samples_are_still_a_sample_result) {
    // An empty sample map is still a sample result.
    result r(samples_t{});

    EXPECT_TRUE(r.is_samples());
    EXPECT_FALSE(r.is_value());
    EXPECT_TRUE(r.get_samples().empty());
}


TEST(result, zero_value_is_still_a_value_result) {
    result r(obs_value_t{0.0, 0.0});

    EXPECT_TRUE(r.is_value());
    EXPECT_FALSE(r.is_samples());
    EXPECT_EQ(r.get_value(), obs_value_t(0.0, 0.0));
}


TEST(result, reading_the_other_half_throws) {
    result samples(make_samples());
    result value(obs_value_t{1.0, 0.0});

    EXPECT_THROW((void)samples.get_value(), std::bad_variant_access);
    EXPECT_THROW((void)value.get_samples(), std::bad_variant_access);
}


TEST(result, get_samples_returns_correct_values) {
    result r(make_samples());
    const auto & s = r.get_samples();

    EXPECT_EQ(s.at(0b00), 42UL);
    EXPECT_EQ(s.at(0b01), 8UL);
    EXPECT_EQ(s.at(0b10), 50UL);
}


TEST(result, get_samples_returns_const_reference) {
    result r(make_samples());

    EXPECT_EQ(&r.get_samples(), &r.get_samples());
}


TEST(result, value_real_and_imaginary_parts) {
    result r(obs_value_t{1.0, -2.0});
    const auto val = r.get_value();

    EXPECT_DOUBLE_EQ(val.real(), 1.0);
    EXPECT_DOUBLE_EQ(val.imag(), -2.0);
}


TEST(result, value_purely_imaginary) {
    result r(obs_value_t{0.0, 1.0});
    const auto val = r.get_value();

    EXPECT_DOUBLE_EQ(val.real(), 0.0);
    EXPECT_DOUBLE_EQ(val.imag(), 1.0);
}


TEST(result, is_a_value_type) {
    result r(make_samples());
    result copy = r;
    const result moved = std::move(r);

    EXPECT_EQ(copy.get_samples(), moved.get_samples());
}
