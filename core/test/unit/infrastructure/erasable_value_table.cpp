#include <gtest/gtest.h>
#include "infrastructure/erasable_value_table.hpp"

namespace {

struct ErasableValueTableTest : public ::testing::Test {
    erasable_value_table values{};
};

}

TEST_F(ErasableValueTableTest, ANodeNeverValuedHasValueZero) {
    EXPECT_EQ(values.get_value(3), 0.0);
}

TEST_F(ErasableValueTableTest, SetValuesAreReadBack) {
    values.set_value(3, -2.5);
    EXPECT_EQ(values.get_value(3), -2.5);
}

TEST_F(ErasableValueTableTest, AnErasedNodeHasValueZeroAndOthersKeepTheirs) {
    values.set_value(3, -2.5);
    values.set_value(4, 1.5);
    values.erase_value(3);
    EXPECT_EQ(values.get_value(3), 0.0);
    EXPECT_EQ(values.get_value(4), 1.5);
}
