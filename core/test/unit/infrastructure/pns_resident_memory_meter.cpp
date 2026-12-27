#include <cstddef>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/pns_resident_memory_meter.hpp"

namespace {

struct PnsResidentMemoryMeterTest : public ::testing::Test {
    pns_resident_memory_meter meter{};
};

}

TEST_F(PnsResidentMemoryMeterTest, TheProcessHasSomeResidentMemory) {
    EXPECT_GT(meter.measure_resident_bytes(), 0u);
}

TEST_F(PnsResidentMemoryMeterTest, WritingFreshMemoryRaisesTheResidentBytes) {
    const size_t before = meter.measure_resident_bytes();
    std::vector<char> filled(size_t(64) << 20, 1);
    const size_t after = meter.measure_resident_bytes();
    EXPECT_GE(after, before + (size_t(32) << 20));
    EXPECT_EQ(filled.back(), 1);
}
