#include <limits>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_retractor.hpp"

using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockSetValueDelta {
    MOCK_METHOD(void, set_value, (double));
};

struct MockTerminate {
    MOCK_METHOD(void, terminate, ());
};

struct MockGetMctsFrameDepth {
    MOCK_METHOD(size_t, size, (), (const));
};

struct MockBackstepMctsFrame {
    MOCK_METHOD(void, backstep, ());
};

struct MockGetSolverFrameDepth {
    MOCK_METHOD(size_t, solver_frame_depth, (), (const));
};

struct MockPopSolverFrame {
    MOCK_METHOD(void, pop_frame, ());
};

struct DbuctPnsRetractorTest : public ::testing::Test {
    StrictMock<MockSetValueDelta> delta;
    StrictMock<MockTerminate> terminator;
    NiceMock<MockGetMctsFrameDepth> mcts_depth;
    NiceMock<MockBackstepMctsFrame> backstepper;
    NiceMock<MockGetSolverFrameDepth> solver_depth;
    NiceMock<MockPopSolverFrame> popper;
    dbuct_pns_retractor<StrictMock<MockSetValueDelta>, StrictMock<MockTerminate>, NiceMock<MockGetMctsFrameDepth>,
                        NiceMock<MockBackstepMctsFrame>, NiceMock<MockGetSolverFrameDepth>,
                        NiceMock<MockPopSolverFrame>>
        retractor{delta, terminator, mcts_depth, backstepper, solver_depth, popper};
};

}

TEST_F(DbuctPnsRetractorTest, TheRewardIsSetBeforeDbuctTerminates) {
    ON_CALL(mcts_depth, size()).WillByDefault(Return(3));
    ON_CALL(solver_depth, solver_frame_depth()).WillByDefault(Return(3));
    InSequence order;
    EXPECT_CALL(delta, set_value(-2.0));
    EXPECT_CALL(terminator, terminate());
    retractor.retract(-2.0, 5);
}

TEST_F(DbuctPnsRetractorTest, WhenTheKeptTurnsAreShallowerDbuctBackstepsAndTheSolverFollows) {
    EXPECT_CALL(delta, set_value(-1.0));
    EXPECT_CALL(terminator, terminate());
    EXPECT_CALL(mcts_depth, size())
        .WillOnce(Return(5)).WillOnce(Return(4)).WillOnce(Return(3)).WillRepeatedly(Return(2));
    EXPECT_CALL(backstepper, backstep()).Times(3);
    EXPECT_CALL(solver_depth, solver_frame_depth())
        .WillOnce(Return(5)).WillOnce(Return(4)).WillOnce(Return(3)).WillRepeatedly(Return(2));
    EXPECT_CALL(popper, pop_frame()).Times(3);
    retractor.retract(-1.0, 1);
}

TEST_F(DbuctPnsRetractorTest, WhenDbuctStopsShallowerTheSolverPopsOnlyToDbuctsDepth) {
    EXPECT_CALL(delta, set_value(-1.0));
    EXPECT_CALL(terminator, terminate());
    ON_CALL(mcts_depth, size()).WillByDefault(Return(2));
    EXPECT_CALL(backstepper, backstep()).Times(0);
    EXPECT_CALL(solver_depth, solver_frame_depth())
        .WillOnce(Return(4)).WillOnce(Return(3)).WillRepeatedly(Return(2));
    EXPECT_CALL(popper, pop_frame()).Times(2);
    retractor.retract(-1.0, 4);
}

TEST_F(DbuctPnsRetractorTest, WithNoTurnLimitOnlyDbuctsOwnDepthCounts) {
    EXPECT_CALL(delta, set_value(-1.0));
    EXPECT_CALL(terminator, terminate());
    ON_CALL(mcts_depth, size()).WillByDefault(Return(4));
    ON_CALL(solver_depth, solver_frame_depth()).WillByDefault(Return(4));
    EXPECT_CALL(backstepper, backstep()).Times(0);
    EXPECT_CALL(popper, pop_frame()).Times(0);
    retractor.retract(-1.0, std::numeric_limits<size_t>::max());
}
