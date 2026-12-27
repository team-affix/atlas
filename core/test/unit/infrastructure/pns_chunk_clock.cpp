#include <cstdint>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_chunk_clock.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindChunk {
    MOCK_METHOD(size_t, find_chunk, (const void*), (const));
};

struct PnsChunkClockTest : public ::testing::Test {
    int first_address = 0;
    int second_address = 0;
    NiceMock<MockFindChunk> find_chunk;
    pns_chunk_clock<NiceMock<MockFindChunk>> clock{find_chunk};

    void SetUp() override {
        ON_CALL(find_chunk, find_chunk(&first_address)).WillByDefault(Return(0));
        ON_CALL(find_chunk, find_chunk(&second_address)).WillByDefault(Return(2));
    }
};

}

TEST_F(PnsChunkClockTest, NoChunkIsListedBeforeAnyTouch) {
    EXPECT_TRUE(clock.list_chunk_epochs().empty());
}

TEST_F(PnsChunkClockTest, ATouchedChunkHoldsTheFirstEpochAndUntouchedOnesHoldZero) {
    clock.touch(&second_address);
    EXPECT_EQ(clock.list_chunk_epochs(), (std::vector<uint64_t>{0, 0, 1}));
}

TEST_F(PnsChunkClockTest, AChunkHoldsTheEpochOfItsLatestTouch) {
    clock.touch(&first_address);
    clock.touch(&second_address);
    clock.advance_epoch();
    clock.advance_epoch();
    clock.touch(&first_address);
    EXPECT_EQ(clock.list_chunk_epochs(), (std::vector<uint64_t>{3, 0, 1}));
}
