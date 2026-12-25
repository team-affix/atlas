#include <stdexcept>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_mhu_elimination_generator.hpp"
#include "infrastructure/coroutine.hpp"
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockMakeResolutionLineage {
    MOCK_METHOD(const resolution_lineage*, make_resolution_lineage, (const goal_lineage*, rule_id));
};

struct MockMakeVar {
    MOCK_METHOD(const expr*, make_var, (uint32_t));
};

struct MockGetGoalCandidateRuleIds {
    MOCK_METHOD(ra_rule_id_set&, get, (const goal_lineage*), (const));
};

using bind_map_t = dbuct_bind_map<globalizer>;
using bind_map_factory_t = dbuct_bind_map_factory<globalizer>;
using unifier_t = unifier<globalizer, bind_map_t>;
using unifier_factory_t = unifier_factory<globalizer, bind_map_t>;
using bind_map_pool_t = pool_allocator<bind_map_t>;
using mhu_t = pns_mhu_elimination_generator<bind_map_t, bind_map_t, bind_map_t, bind_map_pool_t, bind_map_pool_t,
                                            bind_map_pool_t, bind_map_factory_t, unifier_t, unifier_factory_t,
                                            NiceMock<MockMakeResolutionLineage>, NiceMock<MockMakeVar>, globalizer,
                                            NiceMock<MockGetGoalCandidateRuleIds>>;

std::vector<const resolution_lineage*> collect_eliminations(coroutine<const resolution_lineage*, void> task) {
    std::vector<const resolution_lineage*> eliminated;
    while (!task.done()) {
        task.resume();
        if (task.has_yield())
            eliminated.push_back(task.consume_yield());
    }
    return eliminated;
}

// The bind maps, unifiers and their pool are real: a head is a real unification. Goal a and goal b share variable 0
// (global key 0); goal a has candidates 0 and 1, goal b has candidate 0. Each test picks the heads.
struct PnsMhuEliminationGeneratorTest : public ::testing::Test {
    test_functors functors;
    globalizer globalize;
    bind_map_t common{globalize};
    bind_map_factory_t bind_map_factory{globalize};
    bind_map_pool_t bind_map_pool;
    unifier_factory_t unifier_factory{globalize};
    NiceMock<MockMakeResolutionLineage> lineages;
    NiceMock<MockMakeVar> vars;
    NiceMock<MockGetGoalCandidateRuleIds> candidate_rules;
    std::vector<expr> var_exprs;
    ra_rule_id_set a_candidates;
    ra_rule_id_set b_candidates;
    goal_lineage goal_a{nullptr, 0};
    goal_lineage goal_b{nullptr, 1};
    resolution_lineage a_0{&goal_a, 0};
    resolution_lineage a_1{&goal_a, 1};
    resolution_lineage b_0{&goal_b, 0};
    expr shared{expr::var{0}};
    expr head_f{expr::functor{functors.id("f"), {}}};
    expr head_g{expr::functor{functors.id("g"), {}}};
    mhu_t mhu{common, common, lineages, vars, globalize, bind_map_pool, bind_map_pool, bind_map_pool,
              bind_map_factory, unifier_factory, candidate_rules};

    PnsMhuEliminationGeneratorTest() {
        for (uint32_t index = 0; index < 8; ++index)
            var_exprs.push_back(expr{expr::var{index}});
        for (uint32_t index = 0; index < 8; ++index)
            ON_CALL(vars, make_var(index)).WillByDefault(Return(&var_exprs[index]));
        a_candidates.insert(0);
        a_candidates.insert(1);
        b_candidates.insert(0);
        ON_CALL(candidate_rules, get(&goal_a)).WillByDefault(ReturnRef(a_candidates));
        ON_CALL(candidate_rules, get(&goal_b)).WillByDefault(ReturnRef(b_candidates));
        ON_CALL(lineages, make_resolution_lineage(&goal_a, 0)).WillByDefault(Return(&a_0));
        ON_CALL(lineages, make_resolution_lineage(&goal_a, 1)).WillByDefault(Return(&a_1));
        ON_CALL(lineages, make_resolution_lineage(&goal_b, 0)).WillByDefault(Return(&b_0));
    }
};

}

TEST_F(PnsMhuEliminationGeneratorTest, AHeadThatDoesNotUnifyWithItsGoalIsNotAdded) {
    EXPECT_FALSE(mhu.try_add_head(&a_0, {&head_f, 0}, {&head_g, 0}));
}

TEST_F(PnsMhuEliminationGeneratorTest, AHeadThatUnifiesWithItsGoalIsAdded) {
    EXPECT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
}

TEST_F(PnsMhuEliminationGeneratorTest, ARemovedHeadCanBeAddedAgain) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    mhu.remove_head(&a_0);
    EXPECT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
}

TEST_F(PnsMhuEliminationGeneratorTest, RemovingAHeadTwiceIsHarmless) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    mhu.remove_head(&a_0);
    mhu.remove_head(&a_0);
    EXPECT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
}

TEST_F(PnsMhuEliminationGeneratorTest, ConstrainingARemovedHeadBreaksTheInvariant) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    mhu.remove_head(&a_0);
    EXPECT_THROW(collect_eliminations(mhu.constrain(&a_0)), std::out_of_range);
}

TEST_F(PnsMhuEliminationGeneratorTest, PoppingAFrameRestoresAHeadRemovedInIt) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    mhu.push_frame();
    mhu.remove_head(&a_0);
    mhu.pop_frame();
    EXPECT_NO_THROW(collect_eliminations(mhu.constrain(&a_0)));
}

TEST_F(PnsMhuEliminationGeneratorTest, PoppingAFrameForgetsAHeadAddedInIt) {
    mhu.push_frame();
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    mhu.pop_frame();
    EXPECT_THROW(collect_eliminations(mhu.constrain(&a_0)), std::out_of_range);
}

TEST_F(PnsMhuEliminationGeneratorTest, ConstrainingAResolutionYieldsAHeadItsBindingsNoLongerUnify) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    ASSERT_TRUE(mhu.try_add_head(&b_0, {&shared, 0}, {&head_g, 0}));
    EXPECT_THAT(collect_eliminations(mhu.constrain(&a_0)), ElementsAre(&b_0));
}

TEST_F(PnsMhuEliminationGeneratorTest, ConstrainingAResolutionYieldsNothingWhenEveryOtherHeadStillUnifies) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    ASSERT_TRUE(mhu.try_add_head(&b_0, {&shared, 0}, {&head_f, 0}));
    EXPECT_THAT(collect_eliminations(mhu.constrain(&a_0)), IsEmpty());
}

TEST_F(PnsMhuEliminationGeneratorTest, ConstrainingAResolutionBindsTheSharedVariablesItsHeadBound) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    collect_eliminations(mhu.constrain(&a_0));
    EXPECT_EQ(common.whnf({&shared, 0}).skeleton, &head_f);
}

TEST_F(PnsMhuEliminationGeneratorTest, ConstrainingAResolutionDropsItsGoalsOtherHeads) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    ASSERT_TRUE(mhu.try_add_head(&a_1, {&shared, 0}, {&head_f, 0}));
    collect_eliminations(mhu.constrain(&a_0));
    EXPECT_THROW(collect_eliminations(mhu.constrain(&a_1)), std::out_of_range);
}

TEST_F(PnsMhuEliminationGeneratorTest, PoppingAFrameRestoresTheLinksAConstrainBroke) {
    ASSERT_TRUE(mhu.try_add_head(&a_0, {&shared, 0}, {&head_f, 0}));
    ASSERT_TRUE(mhu.try_add_head(&b_0, {&shared, 0}, {&head_g, 0}));
    common.push_frame();
    mhu.push_frame();
    ASSERT_THAT(collect_eliminations(mhu.constrain(&a_0)), ElementsAre(&b_0));
    mhu.pop_frame();
    common.pop_frame();
    EXPECT_THAT(collect_eliminations(mhu.constrain(&a_0)), ElementsAre(&b_0));
}

TEST_F(PnsMhuEliminationGeneratorTest, PoppingTheBaseFrameBreaksTheInvariant) {
    EXPECT_THROW(mhu.pop_frame(), std::logic_error);
}
