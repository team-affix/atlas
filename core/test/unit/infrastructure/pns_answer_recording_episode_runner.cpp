#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_answer_recording_episode_runner.hpp"
#include "value_objects/sim_termination.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockRunEpisode {
    MOCK_METHOD(sim_termination, run, ());
};

struct MockIsQuerySolution {
    MOCK_METHOD(bool, is_query_solution, (), (const));
};

struct MockRecordAnswer {
    MOCK_METHOD(void, record_answer, ());
};

struct PnsAnswerRecordingEpisodeRunnerTest : public ::testing::Test {

    NiceMock<MockRunEpisode> episodes;
    NiceMock<MockIsQuerySolution> query;
    StrictMock<MockRecordAnswer> recorder;
    pns_answer_recording_episode_runner<NiceMock<MockRunEpisode>, NiceMock<MockIsQuerySolution>,
                                        StrictMock<MockRecordAnswer>>
        sut{episodes, query, recorder};
};

}

TEST_F(PnsAnswerRecordingEpisodeRunnerTest, ASolvedTableTaskRecordsItsAnswer) {
    ON_CALL(episodes, run()).WillByDefault(Return(sim_termination::solved));
    EXPECT_CALL(recorder, record_answer());
    EXPECT_EQ(sut.run(), sim_termination::solved);
}

TEST_F(PnsAnswerRecordingEpisodeRunnerTest, ASolvedQueryRecordsNothing) {
    ON_CALL(episodes, run()).WillByDefault(Return(sim_termination::solved));
    ON_CALL(query, is_query_solution()).WillByDefault(Return(true));
    EXPECT_EQ(sut.run(), sim_termination::solved);
}

TEST_F(PnsAnswerRecordingEpisodeRunnerTest, AnUnsolvedEpisodeRecordsNothing) {
    ON_CALL(episodes, run()).WillByDefault(Return(sim_termination::conflicted));
    EXPECT_EQ(sut.run(), sim_termination::conflicted);
    ON_CALL(episodes, run()).WillByDefault(Return(sim_termination::depth_exceeded));
    EXPECT_EQ(sut.run(), sim_termination::depth_exceeded);
}
