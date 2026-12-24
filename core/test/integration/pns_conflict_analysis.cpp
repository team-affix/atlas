// Integration: conflict analysis over the real stores, clash explanation, finder, failed-alternatives finder and
// learner. The scenario is the one that shows why a forced resolution must expand to its own causes:
//
//   decision E (goal g0, options e1 | e2) binds X = a
//   decision D (goal g1, options d1 | d2) creates goal g
//   g's candidate c1 clashes with X = a, so c2 is a unit propagation P, which binds Y = b and creates goal h
//   h's only candidate clashes with Y = b: h is left without candidates
//
// Blaming P's binding on the last decision alone would give {D}, and once D's options are exhausted, the empty set
// would wrongly refute. Expanded properly, the set is {E, D}.

#include <gtest/gtest.h>
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pns_base_read_recorder.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_binding_horizon.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_clash_explainer.hpp"
#include "infrastructure/pns_conflict_set_finder.hpp"
#include "infrastructure/pns_failed_alternatives_finder.hpp"
#include "infrastructure/pns_goal_clashes.hpp"
#include "infrastructure/pns_goal_nogood_eliminations.hpp"
#include "infrastructure/pns_nogood_learner.hpp"
#include "infrastructure/pns_nogood_store.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "infrastructure/pns_path_pool.hpp"
#include "infrastructure/pns_resolution_explainer.hpp"
#include "infrastructure/pns_resolution_nodes.hpp"
#include "infrastructure/pns_resolution_unifications.hpp"
#include "infrastructure/pns_turn_records.hpp"
#include "infrastructure/unifier.hpp"
#include "functor_fixture.hpp"
#include "value_objects/expr.hpp"

namespace {

using shared_map_t = pns_binding_log<globalizer>;
using horizon_t = pns_binding_horizon<shared_map_t, pns_binding_owners>;
using recorder_t = pns_base_read_recorder<horizon_t>;
using overlay_t = pns_overlay_bind_map<globalizer, recorder_t>;
using unifier_t = unifier<globalizer, overlay_t>;
using explainer_t = pns_clash_explainer<horizon_t, overlay_t, recorder_t, unifier_t, recorder_t>;
using resolution_explainer_t =
    pns_resolution_explainer<pns_resolution_unifications, horizon_t, overlay_t, recorder_t, unifier_t, recorder_t>;
using finder_t = pns_conflict_set_finder<pns_resolution_nodes, pns_goal_clashes, explainer_t, resolution_explainer_t,
                                         pns_binding_owners, pns_goal_nogood_eliminations, pns_nogood_store,
                                         pns_turn_records>;
using alternatives_t = pns_failed_alternatives_finder<pns_turn_records, pns_path_pool, pns_nogood_store>;
using learner_t = pns_nogood_learner<pns_turn_records, pns_nogood_store, alternatives_t, finder_t>;

struct PnsConflictAnalysisIntegrationTest : public ::testing::Test {
    PnsConflictAnalysisIntegrationTest() {
        decision_e = paths.intern_path(nullptr, &e1);
        resolution_nodes.record_node(&e1, decision_e);
        unifications.record_unification(decision_e, pns_resolution_unification{.goal = {&e_x, 0}, .head = {&e_a, 0}});
        turns.record_turn(decision_e, pns_turn_record{.options = {&e1, &e2}, .turn_count = 1, .decision_count = 1});
        shared.record_binding(0, {&a, 0});
        owners.record_owner(0, decision_e);

        decision_d = paths.intern_path(decision_e, &d1);
        resolution_nodes.record_node(&d1, decision_d);
        unifications.record_unification(decision_d, pns_resolution_unification{.goal = {&d_x, 0}, .head = {&d_z, 0}});
        shared.record_binding(2, {&a, 0});
        owners.record_owner(2, decision_d);
        turns.record_turn(decision_d, pns_turn_record{.options = {&d1, &d2}, .turn_count = 2, .decision_count = 2});

        clashes.add_clash(&g, pns_clash{.unification = {.goal = {&p_x, 0}, .head = {&p_b, 0}},
                                          .node = decision_d});
        propagation_p = paths.intern_path(decision_d, &c2);
        resolution_nodes.record_node(&c2, propagation_p);
        unifications.record_unification(propagation_p,
                                        pns_resolution_unification{.goal = {&s_y, 0}, .head = {&s_b, 0}});
        shared.record_binding(1, {&b, 0});
        owners.record_owner(1, propagation_p);

        clashes.add_clash(&h, pns_clash{.unification = {.goal = {&q_y, 0}, .head = {&q_a, 0}},
                                          .node = propagation_p});
    }

    test_functors functors;
    globalizer globals;
    shared_map_t shared{globals};
    pns_binding_owners owners;
    horizon_t horizon{shared, owners};
    recorder_t recorder{horizon};
    overlay_t overlay{globals, recorder};
    unifier_t unify{globals, &overlay};
    explainer_t explainer{horizon, overlay, recorder, unify, recorder};
    pns_resolution_unifications unifications;
    resolution_explainer_t resolution_explainer{unifications, horizon, overlay, recorder, unify, recorder};

    pns_path_pool paths;
    pns_nogood_store nogoods;
    pns_turn_records turns;
    pns_resolution_nodes resolution_nodes;
    pns_goal_clashes clashes;
    pns_goal_nogood_eliminations nogood_eliminations;
    finder_t finder{resolution_nodes, clashes, explainer, resolution_explainer, owners, nogood_eliminations, nogoods,
                    turns};
    alternatives_t alternatives{turns, paths, nogoods};
    learner_t learner{turns, nogoods, alternatives, finder};

    goal_lineage g0{.parent = nullptr, .idx = 0};
    goal_lineage g1{.parent = nullptr, .idx = 1};
    resolution_lineage e1{.parent = &g0, .idx = 0};
    resolution_lineage e2{.parent = &g0, .idx = 1};
    resolution_lineage d1{.parent = &g1, .idx = 0};
    resolution_lineage d2{.parent = &g1, .idx = 1};
    goal_lineage g{.parent = &d1, .idx = 0};
    resolution_lineage c2{.parent = &g, .idx = 1};
    goal_lineage h{.parent = &c2, .idx = 0};
    goal_lineage k{.parent = nullptr, .idx = 2};

    const pns_path* decision_e;
    const pns_path* decision_d;
    const pns_path* propagation_p;

    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr z{expr::var{2}};
    expr a{expr::functor{functors.id("a"), {}}};
    expr b{expr::functor{functors.id("b"), {}}};
    expr p_x{expr::functor{functors.id("p"), {&x}}};
    expr p_b{expr::functor{functors.id("p"), {&b}}};
    expr q_y{expr::functor{functors.id("q"), {&y}}};
    expr q_a{expr::functor{functors.id("q"), {&a}}};
    expr r_z{expr::functor{functors.id("r"), {&z}}};
    expr r_b{expr::functor{functors.id("r"), {&b}}};
    expr e_x{expr::functor{functors.id("e"), {&x}}};
    expr e_a{expr::functor{functors.id("e"), {&a}}};
    expr d_x{expr::functor{functors.id("d"), {&x}}};
    expr d_z{expr::functor{functors.id("d"), {&z}}};
    expr s_y{expr::functor{functors.id("s"), {&y}}};
    expr s_b{expr::functor{functors.id("s"), {&b}}};
};

}

TEST_F(PnsConflictAnalysisIntegrationTest, AForcedResolutionIsBlamedOnTheDecisionsBehindItsOwnCauses) {
    EXPECT_EQ(finder.find_conflict_set(&h).decisions, (std::set<const pns_path*>{decision_e, decision_d}));
}

// d's unification bound Z to X's value a, already dereferenced, so the binding of Z leads back to e only through the
// shared binding of X that d's unification read.
TEST_F(PnsConflictAnalysisIntegrationTest, ABindingADecisionDereferencedIsAlsoBlamedOnTheDecisionsBehindWhatItRead) {
    clashes.add_clash(&k, pns_clash{.unification = {.goal = {&r_z, 0}, .head = {&r_b, 0}},
                                    .node = propagation_p});
    EXPECT_EQ(finder.find_conflict_set(&k).decisions, (std::set<const pns_path*>{decision_e, decision_d}));
}

TEST_F(PnsConflictAnalysisIntegrationTest, TheNewestBlamedDecisionIsLearnedAndRetracted) {
    EXPECT_EQ(learner.learn(finder.find_conflict_set(&h)), std::optional<const pns_path*>{decision_d});
    ASSERT_NE(nogoods.find_nogood(decision_d), nullptr);
    EXPECT_EQ(nogoods.find_nogood(decision_d)->decisions, (std::set<const pns_path*>{decision_e, decision_d}));
}

TEST_F(PnsConflictAnalysisIntegrationTest, WhenBothOptionsOfTheLaterDecisionFailTheSearchBackjumpsToTheEarlierOne) {
    learner.learn(finder.find_conflict_set(&h));
    const pns_path* decision_d2 = paths.intern_path(decision_e, &d2);
    turns.record_turn(decision_d2, pns_turn_record{.options = {&d1, &d2}, .turn_count = 2, .decision_count = 2});

    EXPECT_EQ(learner.learn(pns_conflict_set{.decisions = {decision_e, decision_d2}}),
              std::optional<const pns_path*>{decision_e});
    ASSERT_NE(nogoods.find_nogood(decision_e), nullptr);
    EXPECT_EQ(nogoods.find_nogood(decision_e)->decisions, (std::set<const pns_path*>{decision_e}));
}

TEST_F(PnsConflictAnalysisIntegrationTest, OnlyWhenEveryOptionOfEveryBlamedDecisionFailsAreTheGoalsRefuted) {
    learner.learn(finder.find_conflict_set(&h));
    const pns_path* decision_d2 = paths.intern_path(decision_e, &d2);
    turns.record_turn(decision_d2, pns_turn_record{.options = {&d1, &d2}, .turn_count = 2, .decision_count = 2});
    learner.learn(pns_conflict_set{.decisions = {decision_e, decision_d2}});
    const pns_path* decision_e2 = paths.intern_path(nullptr, &e2);
    turns.record_turn(decision_e2, pns_turn_record{.options = {&e1, &e2}, .turn_count = 1, .decision_count = 1});

    EXPECT_FALSE(learner.learn(pns_conflict_set{.decisions = {decision_e2}}).has_value());
}
