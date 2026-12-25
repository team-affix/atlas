// pns_mhu_elimination_generator against dbuct_mhu_elimination_generator: the same heads, constraints and frames give
// the same eliminations and the same shared bindings.

#include <algorithm>
#include <functional>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/dbuct_bind_map.hpp"
#include "infrastructure/dbuct_bind_map_factory.hpp"
#include "infrastructure/dbuct_goal_candidate_rules.hpp"
#include "infrastructure/dbuct_mhu_elimination_generator.hpp"
#include "infrastructure/expr_pool.hpp"
#include "infrastructure/globalizer.hpp"
#include "infrastructure/lineage_pool.hpp"
#include "infrastructure/pns_mhu_elimination_generator.hpp"
#include "infrastructure/pool_allocator.hpp"
#include "infrastructure/ra_rule_id_set_factory.hpp"
#include "infrastructure/unifier.hpp"
#include "infrastructure/unifier_factory.hpp"
#include "functor_fixture.hpp"

namespace {

using bind_map_t = dbuct_bind_map<globalizer>;
using bind_map_factory_t = dbuct_bind_map_factory<globalizer>;
using unifier_t = unifier<globalizer, bind_map_t>;
using unifier_factory_t = unifier_factory<globalizer, bind_map_t>;
using bind_map_pool_t = pool_allocator<bind_map_t>;
using dbuct_mhu_t = dbuct_mhu_elimination_generator<bind_map_t, bind_map_t, bind_map_t, bind_map_pool_t,
                                                    bind_map_pool_t, bind_map_pool_t, bind_map_factory_t, unifier_t,
                                                    unifier_factory_t, lineage_pool, expr_pool, globalizer,
                                                    dbuct_goal_candidate_rules>;
using pns_mhu_t = pns_mhu_elimination_generator<bind_map_t, bind_map_t, bind_map_t, bind_map_pool_t, bind_map_pool_t,
                                                bind_map_pool_t, bind_map_factory_t, unifier_t, unifier_factory_t,
                                                lineage_pool, expr_pool, globalizer, dbuct_goal_candidate_rules>;

// One generator with its own shared bind map and local bind maps; lineages, variables and candidates are shared.
template<typename IMhu>
struct mhu_world {
    mhu_world(globalizer& globalize, lineage_pool& lineages, expr_pool& exprs,
              const dbuct_goal_candidate_rules& candidate_rules)
        : common(globalize)
        , bind_map_factory(globalize)
        , bind_map_pool()
        , unifier_factory(globalize)
        , mhu(common, common, lineages, exprs, globalize, bind_map_pool, bind_map_pool, bind_map_pool,
              bind_map_factory, unifier_factory, candidate_rules) {}

    std::vector<const resolution_lineage*> constrain(const resolution_lineage* lineage) {
        std::vector<const resolution_lineage*> eliminated;
        auto task = mhu.constrain(lineage);
        while (!task.done()) {
            task.resume();
            if (task.has_yield())
                eliminated.push_back(task.consume_yield());
        }
        std::sort(eliminated.begin(), eliminated.end(), std::less<const resolution_lineage*>());
        return eliminated;
    }

    void push_frame() {
        common.push_frame();
        mhu.push_frame();
    }

    void pop_frame() {
        mhu.pop_frame();
        common.pop_frame();
    }

    bind_map_t common;
    bind_map_factory_t bind_map_factory;
    bind_map_pool_t bind_map_pool;
    unifier_factory_t unifier_factory;
    IMhu mhu;
};

// Goals p(X, Y), q(Y, Z) and r(Z) over shared variables X, Y, Z (frame 0). Each candidate head lives in its own frame.
//   p: p(a, b) | p(c, V)        q: q(b, a) | q(d, W)        r: r(a) | r(c)
struct PnsMhuEliminationGeneratorEquivalenceTest : public ::testing::Test {
    test_functors functors;
    globalizer globalize;
    lineage_pool lineages;
    expr_pool exprs;
    ra_rule_id_set_factory rule_id_sets;
    dbuct_goal_candidate_rules candidate_rules{rule_id_sets};
    mhu_world<dbuct_mhu_t> original{globalize, lineages, exprs, candidate_rules};
    mhu_world<pns_mhu_t> rewritten{globalize, lineages, exprs, candidate_rules};

    const expr* x = exprs.make_var(0);
    const expr* y = exprs.make_var(1);
    const expr* z = exprs.make_var(2);
    const expr* local = exprs.make_var(0);
    const expr* a = exprs.make_functor(functors.id("a"), {});
    const expr* b = exprs.make_functor(functors.id("b"), {});
    const expr* c = exprs.make_functor(functors.id("c"), {});
    const expr* d = exprs.make_functor(functors.id("d"), {});
    const expr* p_goal = exprs.make_functor(functors.id("p"), {x, y});
    const expr* q_goal = exprs.make_functor(functors.id("q"), {y, z});
    const expr* r_goal = exprs.make_functor(functors.id("r"), {z});
    const expr* p_heads[2] = {exprs.make_functor(functors.id("p"), {a, b}),
                              exprs.make_functor(functors.id("p"), {c, local})};
    const expr* q_heads[2] = {exprs.make_functor(functors.id("q"), {b, a}),
                              exprs.make_functor(functors.id("q"), {d, local})};
    const expr* r_heads[2] = {exprs.make_functor(functors.id("r"), {a}), exprs.make_functor(functors.id("r"), {c})};
    const goal_lineage* p_lineage = lineages.make_goal_lineage(nullptr, 0);
    const goal_lineage* q_lineage = lineages.make_goal_lineage(nullptr, 1);
    const goal_lineage* r_lineage = lineages.make_goal_lineage(nullptr, 2);

    const resolution_lineage* resolution(const goal_lineage* goal, rule_id candidate) {
        return lineages.make_resolution_lineage(goal, candidate);
    }

    void add_goal(const goal_lineage* goal, const expr* goal_expr, const expr* const* heads, uint32_t first_frame) {
        candidate_rules.insert(goal);
        for (rule_id candidate = 0; candidate < 2; ++candidate) {
            candidate_rules.link_goal_candidate(goal, candidate);
            const framed_expr head{heads[candidate], first_frame + 16 * candidate};
            const bool original_added = original.mhu.try_add_head(resolution(goal, candidate), {goal_expr, 0}, head);
            const bool rewritten_added = rewritten.mhu.try_add_head(resolution(goal, candidate), {goal_expr, 0}, head);
            ASSERT_EQ(original_added, rewritten_added);
        }
    }

    void add_every_goal() {
        add_goal(p_lineage, p_goal, p_heads, 16);
        add_goal(q_lineage, q_goal, q_heads, 64);
        add_goal(r_lineage, r_goal, r_heads, 112);
    }

    std::vector<const resolution_lineage*> expect_same_constrain(const resolution_lineage* lineage) {
        const std::vector<const resolution_lineage*> eliminated = original.constrain(lineage);
        EXPECT_EQ(eliminated, rewritten.constrain(lineage));
        return eliminated;
    }

    void expect_same_shared_bindings() {
        for (const expr* shared : {x, y, z}) {
            EXPECT_EQ(original.common.whnf({shared, 0}), rewritten.common.whnf({shared, 0}));
        }
    }
};

}

TEST_F(PnsMhuEliminationGeneratorEquivalenceTest, AChainOfConstraintsEliminatesTheSameHeads) {
    add_every_goal();
    EXPECT_THAT(expect_same_constrain(resolution(p_lineage, 0)), ::testing::ElementsAre(resolution(q_lineage, 1)));
    EXPECT_THAT(expect_same_constrain(resolution(q_lineage, 0)), ::testing::ElementsAre(resolution(r_lineage, 1)));
    expect_same_constrain(resolution(r_lineage, 0));
    expect_same_shared_bindings();
}

TEST_F(PnsMhuEliminationGeneratorEquivalenceTest, ConstraintsUndoneByAPopEliminateTheSameHeadsWhenRedone) {
    add_every_goal();
    original.push_frame();
    rewritten.push_frame();
    expect_same_constrain(resolution(p_lineage, 0));
    expect_same_constrain(resolution(q_lineage, 0));
    rewritten.pop_frame();
    original.pop_frame();
    expect_same_shared_bindings();
    expect_same_constrain(resolution(p_lineage, 0));
    expect_same_constrain(resolution(q_lineage, 0));
    expect_same_shared_bindings();
}

TEST_F(PnsMhuEliminationGeneratorEquivalenceTest, AnotherBranchAfterAPopEliminatesTheSameHeads) {
    add_every_goal();
    original.push_frame();
    rewritten.push_frame();
    expect_same_constrain(resolution(p_lineage, 0));
    rewritten.pop_frame();
    original.pop_frame();
    original.push_frame();
    rewritten.push_frame();
    expect_same_constrain(resolution(p_lineage, 1));
    expect_same_constrain(resolution(q_lineage, 1));
    expect_same_constrain(resolution(r_lineage, 1));
    expect_same_shared_bindings();
}

TEST_F(PnsMhuEliminationGeneratorEquivalenceTest, NestedFramesPoppedInTurnLeaveTheSameState) {
    add_every_goal();
    original.push_frame();
    rewritten.push_frame();
    expect_same_constrain(resolution(p_lineage, 1));
    original.push_frame();
    rewritten.push_frame();
    expect_same_constrain(resolution(q_lineage, 1));
    rewritten.pop_frame();
    original.pop_frame();
    expect_same_shared_bindings();
    expect_same_constrain(resolution(q_lineage, 0));
    expect_same_constrain(resolution(r_lineage, 0));
    expect_same_shared_bindings();
}
