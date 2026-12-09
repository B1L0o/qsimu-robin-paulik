#include <gtest/gtest.h>

#include "qsimu/backend/engine.hpp"

// TODO(student): write the tests of your engine here.
TEST(engine, builds) {
    qsimu::backend::engine engine(2UL);
    ASSERT_EQ(engine.get_nqubits(), 2UL);
}
