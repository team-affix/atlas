#include <cstdint>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_residency_trimmer.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

struct MockMeasureResidentBytes {
    MOCK_METHOD(size_t, measure_resident_bytes, (), (const));
};

struct MockListChunkEpochs {
    MOCK_METHOD(const std::vector<uint64_t>&, list_chunk_epochs, (), (const));
};

struct MockPageOutChunk {
    MOCK_METHOD(void, page_out_chunk, (size_t));
};

struct PnsResidencyTrimmerTest : public ::testing::Test {
    std::vector<uint64_t> epochs{5, 2, 7, 3, 0};
    StrictMock<MockMeasureResidentBytes> measure;
    StrictMock<MockListChunkEpochs> list_epochs;
    StrictMock<MockPageOutChunk> page_out;
    pns_residency_trimmer<StrictMock<MockMeasureResidentBytes>, StrictMock<MockListChunkEpochs>,
                          StrictMock<MockPageOutChunk>>
        trimmer{measure, list_epochs, page_out, 800};
};

}

TEST_F(PnsResidencyTrimmerTest, WithinTheBudgetNothingIsPagedOut) {
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(800));
    trimmer.trim_residency();
}

TEST_F(PnsResidencyTrimmerTest, OverTheBudgetTheOldestChunksArePagedOutUntilAtSevenEighthsOfIt) {
    InSequence order;
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(801));
    EXPECT_CALL(list_epochs, list_chunk_epochs()).WillOnce(ReturnRef(epochs));
    EXPECT_CALL(page_out, page_out_chunk(1));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(701));
    EXPECT_CALL(page_out, page_out_chunk(3));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(700));
    trimmer.trim_residency();
}

TEST_F(PnsResidencyTrimmerTest, PagingOutStopsWhenNoTouchedChunkIsLeft) {
    InSequence order;
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(2000));
    EXPECT_CALL(list_epochs, list_chunk_epochs()).WillOnce(ReturnRef(epochs));
    EXPECT_CALL(page_out, page_out_chunk(1));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(1900));
    EXPECT_CALL(page_out, page_out_chunk(3));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(1800));
    EXPECT_CALL(page_out, page_out_chunk(0));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(1700));
    EXPECT_CALL(page_out, page_out_chunk(2));
    EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(1600));
    trimmer.trim_residency();
}

TEST_F(PnsResidencyTrimmerTest, AChunkNotTouchedSinceItWasPagedOutIsNotPagedOutAgain) {
    EXPECT_CALL(list_epochs, list_chunk_epochs()).WillRepeatedly(ReturnRef(epochs));
    {
        InSequence order;
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(801));
        EXPECT_CALL(page_out, page_out_chunk(1));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(700));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(801));
        EXPECT_CALL(page_out, page_out_chunk(3));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(700));
    }
    trimmer.trim_residency();
    trimmer.trim_residency();
}

TEST_F(PnsResidencyTrimmerTest, AChunkTouchedAgainAfterItWasPagedOutCanBePagedOutAgain) {
    EXPECT_CALL(list_epochs, list_chunk_epochs()).WillRepeatedly(ReturnRef(epochs));
    {
        InSequence order;
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(801));
        EXPECT_CALL(page_out, page_out_chunk(1));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(700));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(801));
        EXPECT_CALL(page_out, page_out_chunk(3));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(780));
        EXPECT_CALL(page_out, page_out_chunk(0));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(760));
        EXPECT_CALL(page_out, page_out_chunk(2));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(740));
        EXPECT_CALL(page_out, page_out_chunk(1));
        EXPECT_CALL(measure, measure_resident_bytes()).WillOnce(Return(700));
    }
    trimmer.trim_residency();
    epochs[1] = 8;
    trimmer.trim_residency();
}
