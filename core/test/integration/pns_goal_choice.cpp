// Integration: Gallium's goal choice. pns_constrained_goal_chooser reads the real pns_active_goals, the real
// pns_head_elimination_counts and pns_shared_degree_finder over the real representative index, which tracks goals
// through pns_representative_tracking_active_goals and bindings through pns_representative_tracking_binder over the
// shared dbuct_bind_map.
//
// The contract checked here: the goal with the lowest survivor fraction over one plus its shared degree is chosen,
// a binding that changes what goals share changes the choice, an erased goal is never chosen, and ties go to the
// goal the active set lists first.

#include <cstdint>
#include <gtest/gtest.h>
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_goal_exprs.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/lineage_pool.hpp"
#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_constrained_goal_chooser.hpp"
#include "infrastructure/pns_head_elimination_counts.hpp"
#include "infrastructure/pns_representative_collector.hpp"
#include "infrastructure/pns_representative_tracking_active_goals.hpp"
#include "infrastructure/pns_representative_tracking_binder.hpp"
#include "infrastructure/pns_shared_degree_finder.hpp"
#include "infrastructure/pns_shared_representatives.hpp"
#include "functor_fixture.hpp"

namespace {

using shared_bind_map_t = dbuct_bind_map<globalizer>;
using collector_t = pns_representative_collector<shared_bind_map_t, globalizer>;
using index_t = pns_shared_representatives<dbuct_goal_exprs, collector_t>;
using degree_finder_t = pns_shared_degree_finder<index_t, index_t>;
using tracking_goals_t = pns_representative_tracking_active_goals<pns_active_goals, index_t, index_t,
                                                                  pns_active_goals>;
using tracking_binder_t = pns_representative_tracking_binder<shared_bind_map_t, index_t>;
using chooser_t = pns_constrained_goal_chooser<pns_active_goals, pns_head_elimination_counts, degree_finder_t>;

struct PnsGoalChoiceIntegrationTest : public ::testing::Test {
    test_functors functors;
    expr_pool pool;
    globalizer globals;
    shared_bind_map_t shared{globals};
    lineage_pool lineages;
    dbuct_goal_exprs goal_exprs;
    pns_active_goals active_goals;
    pns_head_elimination_counts counts;
    collector_t collector{shared, globals};
    index_t index{goal_exprs, collector};
    degree_finder_t degrees{index, index};
    tracking_goals_t tracking_goals{active_goals, index, index, active_goals};
    tracking_binder_t binder{shared, index};
    chooser_t chooser{active_goals, counts, degrees};
    uint32_t next_goal_index = 0;

    const expr* var(uint32_t index) {
        return pool.make_var(index);
    }

    const expr* atom(const char* name) {
        return pool.make_functor(functors.id(name), {});
    }

    const expr* fun(const char* name, std::vector<const expr*> args) {
        return pool.make_functor(functors.id(name), std::move(args));
    }

    // Activates a goal at frame 0 whose candidates, survivors of head unification included, are already counted.
    const goal_lineage* activate(const expr* goal, size_t candidate_count, size_t survivor_count) {
        const goal_lineage* gl = lineages.make_goal_lineage(nullptr, next_goal_index++);
        goal_exprs.set(gl, framed_expr{goal, 0});
        tracking_goals.insert_active_goal(gl);
        for (size_t candidate = 0; candidate < candidate_count; ++candidate)
            counts.count_candidate(gl);
        for (size_t survivor = 0; survivor < survivor_count; ++survivor)
            counts.count_survivor(gl);
        return gl;
    }
};

}

TEST_F(PnsGoalChoiceIntegrationTest, TheGoalWithTheFewestSurvivingCandidatesIsChosen) {
    activate(fun("p", {atom("a")}), 2, 2);
    const goal_lineage* constrained = activate(fun("q", {atom("a")}), 4, 1);
    activate(fun("r", {atom("a")}), 3, 2);
    EXPECT_EQ(chooser.choose_goal(), constrained);
}

TEST_F(PnsGoalChoiceIntegrationTest, AGoalSharingItsVariablesWithManyGoalsCanOutweighAFewerSurvivorsGoal) {
    activate(fun("p", {atom("a")}), 10, 3);
    const goal_lineage* hub = activate(fun("q", {var(0)}), 2, 1);
    activate(fun("r", {var(0)}), 1, 1);
    activate(fun("s", {var(0)}), 1, 1);
    activate(fun("t", {var(0)}), 1, 1);
    EXPECT_EQ(chooser.choose_goal(), hub);
}

TEST_F(PnsGoalChoiceIntegrationTest, ABindingThatGroundsASharedVariableChangesTheChoice) {
    const goal_lineage* sharing = activate(fun("p", {var(0)}), 2, 1);
    activate(fun("r", {var(0)}), 1, 1);
    const goal_lineage* fewer = activate(fun("q", {var(1), var(2)}), 3, 1);
    ASSERT_EQ(chooser.choose_goal(), sharing);

    binder.bind(globals.globalize(0, 0), framed_expr{atom("a"), 0});

    EXPECT_EQ(chooser.choose_goal(), fewer);
}

TEST_F(PnsGoalChoiceIntegrationTest, ABindingThatJoinsTwoVariablesChangesTheChoice) {
    const goal_lineage* fewer = activate(fun("p", {atom("a")}), 3, 1);
    const goal_lineage* joined = activate(fun("q", {var(0)}), 2, 1);
    activate(fun("r", {var(1)}), 1, 1);
    activate(fun("s", {var(1)}), 1, 1);
    ASSERT_EQ(chooser.choose_goal(), fewer);

    binder.bind(globals.globalize(0, 1), framed_expr{var(0), 0});

    EXPECT_EQ(chooser.choose_goal(), joined);
}

TEST_F(PnsGoalChoiceIntegrationTest, AnErasedGoalIsNeverChosen) {
    const goal_lineage* constrained = activate(fun("p", {atom("a")}), 4, 1);
    const goal_lineage* other = activate(fun("q", {atom("a")}), 2, 2);
    tracking_goals.erase_active_goal(constrained);
    EXPECT_EQ(chooser.choose_goal(), other);
}

TEST_F(PnsGoalChoiceIntegrationTest, ATieGoesToTheGoalTheActiveSetListsFirst) {
    activate(fun("p", {atom("a")}), 2, 1);
    activate(fun("q", {atom("a")}), 2, 1);
    activate(fun("r", {atom("a")}), 2, 1);
    EXPECT_EQ(chooser.choose_goal(), *active_goals.list_active_goals().begin());
}
