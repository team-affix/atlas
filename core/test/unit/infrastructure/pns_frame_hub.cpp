#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_frame_hub.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockFrame {
    MOCK_METHOD(void, push_frame, ());
    MOCK_METHOD(void, pop_frame, ());
};

using hub_t = pns_frame_hub<StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>,
                            StrictMock<MockFrame>, StrictMock<MockFrame>, StrictMock<MockFrame>>;

struct PnsFrameHubTest : public ::testing::Test {
    StrictMock<MockFrame> lineages;
    StrictMock<MockFrame> solver_frame_depth;
    StrictMock<MockFrame> goal_expr;
    StrictMock<MockFrame> goal_candidate_rules;
    StrictMock<MockFrame> chosen_goal_candidates;
    StrictMock<MockFrame> unit_goals;
    StrictMock<MockFrame> candidate_frame_offsets;
    StrictMock<MockFrame> frame_bump_allocator;
    StrictMock<MockFrame> elimination_backlog;
    StrictMock<MockFrame> active_goals;
    StrictMock<MockFrame> bind_map;
    StrictMock<MockFrame> binding_log;
    StrictMock<MockFrame> mhu;
    StrictMock<MockFrame> binding_owners;
    StrictMock<MockFrame> resolution_nodes;
    StrictMock<MockFrame> resolution_unifications;
    StrictMock<MockFrame> goal_clashes;
    StrictMock<MockFrame> goal_nogood_eliminations;
    StrictMock<MockFrame> turn_records;
    StrictMock<MockFrame> decision_count;
    StrictMock<MockFrame> path;
    hub_t hub{lineages, lineages, solver_frame_depth, solver_frame_depth, goal_expr, goal_expr, goal_candidate_rules,
              goal_candidate_rules, chosen_goal_candidates, chosen_goal_candidates, unit_goals, unit_goals,
              candidate_frame_offsets, candidate_frame_offsets, frame_bump_allocator, frame_bump_allocator,
              elimination_backlog, elimination_backlog, active_goals, active_goals, bind_map, bind_map,
              binding_log, binding_log, mhu, mhu, binding_owners, binding_owners, resolution_nodes, resolution_nodes,
              resolution_unifications, resolution_unifications, goal_clashes, goal_clashes, goal_nogood_eliminations,
              goal_nogood_eliminations, turn_records, turn_records, decision_count, decision_count, path, path};
};

}

TEST_F(PnsFrameHubTest, PushingAFramePushesEveryStoreInOrder) {
    InSequence order;
    EXPECT_CALL(lineages, push_frame());
    EXPECT_CALL(solver_frame_depth, push_frame());
    EXPECT_CALL(goal_expr, push_frame());
    EXPECT_CALL(goal_candidate_rules, push_frame());
    EXPECT_CALL(chosen_goal_candidates, push_frame());
    EXPECT_CALL(unit_goals, push_frame());
    EXPECT_CALL(candidate_frame_offsets, push_frame());
    EXPECT_CALL(frame_bump_allocator, push_frame());
    EXPECT_CALL(elimination_backlog, push_frame());
    EXPECT_CALL(active_goals, push_frame());
    EXPECT_CALL(bind_map, push_frame());
    EXPECT_CALL(binding_log, push_frame());
    EXPECT_CALL(mhu, push_frame());
    EXPECT_CALL(binding_owners, push_frame());
    EXPECT_CALL(resolution_nodes, push_frame());
    EXPECT_CALL(resolution_unifications, push_frame());
    EXPECT_CALL(goal_clashes, push_frame());
    EXPECT_CALL(goal_nogood_eliminations, push_frame());
    EXPECT_CALL(turn_records, push_frame());
    EXPECT_CALL(decision_count, push_frame());
    EXPECT_CALL(path, push_frame());
    hub.push_frame();
}

TEST_F(PnsFrameHubTest, PoppingAFramePopsEveryStoreInTheReverseOrder) {
    InSequence order;
    EXPECT_CALL(path, pop_frame());
    EXPECT_CALL(decision_count, pop_frame());
    EXPECT_CALL(turn_records, pop_frame());
    EXPECT_CALL(goal_nogood_eliminations, pop_frame());
    EXPECT_CALL(goal_clashes, pop_frame());
    EXPECT_CALL(resolution_unifications, pop_frame());
    EXPECT_CALL(resolution_nodes, pop_frame());
    EXPECT_CALL(binding_owners, pop_frame());
    EXPECT_CALL(mhu, pop_frame());
    EXPECT_CALL(binding_log, pop_frame());
    EXPECT_CALL(bind_map, pop_frame());
    EXPECT_CALL(active_goals, pop_frame());
    EXPECT_CALL(elimination_backlog, pop_frame());
    EXPECT_CALL(frame_bump_allocator, pop_frame());
    EXPECT_CALL(candidate_frame_offsets, pop_frame());
    EXPECT_CALL(unit_goals, pop_frame());
    EXPECT_CALL(chosen_goal_candidates, pop_frame());
    EXPECT_CALL(goal_candidate_rules, pop_frame());
    EXPECT_CALL(goal_expr, pop_frame());
    EXPECT_CALL(solver_frame_depth, pop_frame());
    EXPECT_CALL(lineages, pop_frame());
    hub.pop_frame();
}
