// Integration: one turn of a prefix-nogood search. pns_turn_taker runs over the real pns_nogood_filter (with the real
// pns_nogood_child_finder over the path pool and nogood store, MHU, candidate deactivator and nogood-elimination
// store), the real conflict detection behind pns_conflict_goal_recorder, the real pns_path_advancer over the path
// pool, cursor and pns_frontier_budget, and the real decision counter, frame-depth tracker and turn records. The
// goal chooser and DBUCT's option choice are policies outside this slice and are mocked.
//
// The contract checked here: candidates whose child path is a nogood are eliminated before the choice and recorded;
// a goal left with no candidate is a conflict, found before any frame is pushed; two or more options make a decision;
// only a child path not yet interned is charged to the budget, so walking back down an interned path is free.

#include <cstdint>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/candidate_deactivator.hpp"
#include "infrastructure/conflict_detector.hpp"
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/dbuct_candidate_frame_offsets.hpp"
#include "infrastructure/dbuct_goal_candidate_rules.hpp"
#include "infrastructure/dbuct_mhu_elimination_generator.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pns_conflict_goal_recorder.hpp"
#include "infrastructure/pns_decision_counter.hpp"
#include "infrastructure/pns_frontier_budget.hpp"
#include "infrastructure/pns_goal_nogood_eliminations.hpp"
#include "infrastructure/pns_lineage_pinning_path_interner.hpp"
#include "infrastructure/pns_lineage_pool.hpp"
#include "infrastructure/pns_nogood_child_finder.hpp"
#include "infrastructure/pns_nogood_filter.hpp"
#include "infrastructure/pns_nogood_store.hpp"
#include "infrastructure/pns_path_advancer.hpp"
#include "infrastructure/pns_path_cursor.hpp"
#include "infrastructure/pns_path_pool.hpp"
#include "infrastructure/pns_turn_records.hpp"
#include "infrastructure/pns_turn_taker.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/solver_frame_depth_tracker.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

using ::testing::_;
using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockChooseGoal {
    MOCK_METHOD(const goal_lineage*, choose_goal, (), (const));
};

struct MockChooseOption {
    MOCK_METHOD(const resolution_lineage*, choose_option, (const std::vector<const resolution_lineage*>&));
};

using shared_bind_map_t = dbuct_bind_map<globalizer>;
using local_bind_map_t = dbuct_bind_map<globalizer>;
using local_pool_t = pool_allocator<local_bind_map_t>;
using mhu_t = dbuct_mhu_elimination_generator<
    local_bind_map_t, shared_bind_map_t, shared_bind_map_t, local_pool_t, local_pool_t, local_pool_t,
    dbuct_bind_map_factory<globalizer>, unifier<globalizer, local_bind_map_t>,
    unifier_factory<globalizer, local_bind_map_t>, pns_lineage_pool, expr_pool, globalizer, dbuct_goal_candidate_rules>;
using candidate_deactivator_t = candidate_deactivator<dbuct_candidate_frame_offsets, dbuct_goal_candidate_rules>;
using nogood_child_finder_t = pns_nogood_child_finder<dbuct_goal_candidate_rules, pns_lineage_pool, pns_path_cursor,
                                                      pns_path_pool, pns_nogood_store>;
using nogood_filter_t = pns_nogood_filter<nogood_child_finder_t, mhu_t, candidate_deactivator_t,
                                          pns_goal_nogood_eliminations>;
using conflict_recorder_t = pns_conflict_goal_recorder<conflict_detector<dbuct_goal_candidate_rules>>;
using pinning_interner_t = pns_lineage_pinning_path_interner<pns_lineage_pool, pns_path_pool>;
using advancer_t = pns_path_advancer<pns_path_cursor, pns_path_pool, pinning_interner_t, pns_frontier_budget,
                                     pns_path_cursor>;
using turn_taker_t = pns_turn_taker<NiceMock<MockChooseGoal>, nogood_filter_t, conflict_recorder_t,
                                    solver_frame_depth_tracker, dbuct_goal_candidate_rules, pns_lineage_pool,
                                    NiceMock<MockChooseOption>, advancer_t, pns_decision_counter,
                                    solver_frame_depth_tracker, pns_decision_counter, pns_turn_records>;

struct PnsTurnIntegrationTest : public ::testing::Test {
    test_functors functors;
    expr_pool pool;
    globalizer globals;
    shared_bind_map_t shared{globals};
    dbuct_bind_map_factory<globalizer> local_factory{globals};
    local_pool_t local_pool;
    unifier_factory<globalizer, local_bind_map_t> unifiers{globals};
    pns_lineage_pool lineages;
    ra_rule_id_set_factory rule_sets;
    dbuct_goal_candidate_rules candidates{rule_sets};
    dbuct_candidate_frame_offsets offsets;
    mhu_t mhu{shared, shared, lineages, pool, globals, local_pool, local_pool, local_pool, local_factory, unifiers,
              candidates};
    pns_path_pool paths;
    pns_path_cursor cursor;
    pns_nogood_store nogoods;
    pns_goal_nogood_eliminations nogood_eliminations;
    pns_frontier_budget budget{1};
    pns_decision_counter decisions;
    pns_turn_records turns;
    solver_frame_depth_tracker depth;
    conflict_detector<dbuct_goal_candidate_rules> detector{candidates};
    conflict_recorder_t conflict_recorder{detector};
    candidate_deactivator_t deactivator{offsets, candidates};
    nogood_child_finder_t nogood_child_finder{candidates, lineages, cursor, paths, nogoods};
    nogood_filter_t filter{nogood_child_finder, mhu, deactivator, nogood_eliminations};
    pinning_interner_t pinning_interner{lineages, paths};
    advancer_t advancer{cursor, paths, pinning_interner, budget, cursor};
    NiceMock<MockChooseGoal> goal_chooser;
    NiceMock<MockChooseOption> option_chooser;
    turn_taker_t turn_taker{goal_chooser, filter, conflict_recorder, depth, candidates, lineages, option_chooser,
                            advancer, decisions, depth, decisions, turns};

    const expr* goal_expr = pool.make_functor(functors.id("p"), {pool.make_var(0)});
    const goal_lineage* goal = lineages.make_goal_lineage(nullptr, 0);
    const resolution_lineage* first = lineages.make_resolution_lineage(goal, rule_id{0});
    const resolution_lineage* second = lineages.make_resolution_lineage(goal, rule_id{1});

    // The goal p(X) has two linked candidates, p(a) and p(b), whose heads are in MHU; the goal chooser picks it.
    PnsTurnIntegrationTest() {
        candidates.insert(goal);
        add_candidate(first, "a", 1);
        add_candidate(second, "b", 2);
        ON_CALL(goal_chooser, choose_goal()).WillByDefault(Return(goal));
    }

    void add_candidate(const resolution_lineage* rl, const char* constant, uint32_t offset) {
        const expr* head = pool.make_functor(functors.id("p"), {pool.make_functor(functors.id(constant), {})});
        EXPECT_TRUE(mhu.try_add_head(rl, framed_expr{goal_expr, 0}, framed_expr{head, offset}));
        offsets.set(rl, offset);
        candidates.link_goal_candidate(goal, rl->idx);
    }

    void learn_nogood(const resolution_lineage* rl) {
        nogoods.insert_nogood(paths.intern_path(nullptr, rl), pns_conflict_set{});
    }
};

}

TEST_F(PnsTurnIntegrationTest, ANogoodChildIsEliminatedBeforeTheChoiceAndItsNogoodIsRecorded) {
    learn_nogood(first);
    EXPECT_CALL(option_chooser, choose_option(ElementsAre(second))).WillOnce(Return(second));

    EXPECT_EQ(turn_taker.take_turn(), std::optional<const resolution_lineage*>{second});

    EXPECT_FALSE(candidates.get(goal).contains(rule_id{0}));
    EXPECT_EQ(nogood_eliminations.get_nogood_eliminations(goal),
              (std::vector<const pns_path*>{paths.find_path(nullptr, first)}));
    const pns_turn_record* record = turns.find_turn(cursor.current());
    ASSERT_NE(record, nullptr);
    EXPECT_EQ(record->options, (std::vector<const resolution_lineage*>{second}));
    EXPECT_EQ(record->decision_count, 0u);
}

TEST_F(PnsTurnIntegrationTest, AGoalWhoseChildrenAreAllNogoodsIsAConflictFoundBeforeAnyFrameIsPushed) {
    learn_nogood(first);
    learn_nogood(second);
    const size_t depth_before = depth.solver_frame_depth();
    EXPECT_CALL(option_chooser, choose_option(_)).Times(0);

    EXPECT_FALSE(turn_taker.take_turn().has_value());

    EXPECT_EQ(conflict_recorder.find_conflict_goal(), goal);
    EXPECT_EQ(depth.solver_frame_depth(), depth_before);
    EXPECT_EQ(cursor.current(), nullptr);
    EXPECT_FALSE(budget.is_spent());
}

TEST_F(PnsTurnIntegrationTest, TwoOptionsMakeADecisionAndANewChildPathIsCharged) {
    EXPECT_CALL(option_chooser, choose_option(ElementsAre(first, second))).WillOnce(Return(second));

    EXPECT_EQ(turn_taker.take_turn(), std::optional<const resolution_lineage*>{second});

    const pns_path* child = paths.find_path(nullptr, second);
    ASSERT_NE(child, nullptr);
    EXPECT_EQ(cursor.current(), child);
    EXPECT_EQ(decisions.count(), 1u);
    EXPECT_TRUE(budget.is_spent());
    const pns_turn_record* record = turns.find_turn(child);
    ASSERT_NE(record, nullptr);
    EXPECT_EQ(record->decision_count, 1u);
    EXPECT_EQ(record->turn_count, depth.solver_frame_depth() - 1);
}

TEST_F(PnsTurnIntegrationTest, WalkingBackDownAnInternedChildPathIsNotCharged) {
    const pns_path* interned = paths.intern_path(nullptr, second);
    EXPECT_CALL(option_chooser, choose_option(_)).WillOnce(Return(second));

    EXPECT_EQ(turn_taker.take_turn(), std::optional<const resolution_lineage*>{second});

    EXPECT_EQ(cursor.current(), interned);
    EXPECT_FALSE(budget.is_spent());
}
