#include <cstddef>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_record_slab.hpp"

using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockCarveChunk {
    MOCK_METHOD(std::byte*, carve_chunk, ());
};

struct PnsRecordSlabTest : public ::testing::Test {
    std::byte first_chunk[100];
    std::byte second_chunk[100];
    StrictMock<MockCarveChunk> carve_chunk;
    pns_record_slab<StrictMock<MockCarveChunk>> slab{carve_chunk, 100, 24};
};

}

TEST_F(PnsRecordSlabTest, RecordsAreCutOneAfterAnotherFromACarvedChunk) {
    EXPECT_CALL(carve_chunk, carve_chunk()).WillOnce(Return(first_chunk));
    EXPECT_EQ(slab.allocate_record(), first_chunk);
    EXPECT_EQ(slab.allocate_record(), first_chunk + 24);
    EXPECT_EQ(slab.allocate_record(), first_chunk + 48);
}

TEST_F(PnsRecordSlabTest, ARecordThatWouldCrossTheChunkEndComesFromANewChunk) {
    EXPECT_CALL(carve_chunk, carve_chunk()).WillOnce(Return(first_chunk)).WillOnce(Return(second_chunk));
    for (int record = 0; record < 4; ++record)
        slab.allocate_record();
    EXPECT_EQ(slab.allocate_record(), second_chunk);
}

TEST_F(PnsRecordSlabTest, ReleasedRecordsAreHandedOutAgainLatestFirst) {
    EXPECT_CALL(carve_chunk, carve_chunk()).WillOnce(Return(first_chunk));
    void* first = slab.allocate_record();
    void* second = slab.allocate_record();
    slab.release_record(first);
    slab.release_record(second);
    EXPECT_EQ(slab.allocate_record(), second);
    EXPECT_EQ(slab.allocate_record(), first);
    EXPECT_EQ(slab.allocate_record(), first_chunk + 48);
}
