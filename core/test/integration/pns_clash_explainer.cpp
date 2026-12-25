// Integration: a clash is explained over the real shared bind map, binding owners, horizon, read recorder, overlay and
// unifier, so the bindings it blames are exactly the shared ones made up to its node that unification walks through,
// chains included.

#include <set>
#include <gtest/gtest.h>
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pns_base_read_recorder.hpp"
#include "infrastructure/pns_binding_log.hpp"
#include "infrastructure/pns_binding_horizon.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_clash_explainer.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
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

struct PnsClashExplainerIntegrationTest : public ::testing::Test {
    std::set<const pns_path*> blamed_owners(const pns_clash& clash) {
        std::set<const pns_path*> owners;
        for (const uint32_t key : explainer.explain(clash))
            owners.insert(binding_owners.find_owner(key));
        return owners;
    }

    test_functors functors;
    globalizer globals;
    shared_map_t shared{globals};
    pns_binding_owners binding_owners;
    horizon_t horizon{shared, binding_owners};
    recorder_t recorder{horizon};
    overlay_t overlay{globals, recorder};
    unifier_t unify{globals, &overlay};
    explainer_t explainer{horizon, overlay, recorder, unify, recorder};

    pns_path first_owner{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path second_owner{.parent = &first_owner, .resolution = nullptr, .depth = 2};
    pns_path unrelated_owner{.parent = &second_owner, .resolution = nullptr, .depth = 3};

    expr x{expr::var{0}};
    expr y{expr::var{1}};
    expr z{expr::var{2}};
    expr w{expr::var{3}};
    expr a{expr::functor{functors.id("a"), {}}};
    expr b{expr::functor{functors.id("b"), {}}};
    expr f_z{expr::functor{functors.id("f"), {&z}}};
    expr f_b{expr::functor{functors.id("f"), {&b}}};
    expr g_w{expr::functor{functors.id("g"), {&w}}};
    expr p_z_a{expr::functor{functors.id("p"), {&z, &a}}};
    expr p_b_b{expr::functor{functors.id("p"), {&b, &b}}};
    expr p_y_x{expr::functor{functors.id("p"), {&y, &x}}};
    expr p_a_b{expr::functor{functors.id("p"), {&a, &b}}};
    pns_clash f_z_against_f_b{.unification = {.goal = {&f_z, 0}, .head = {&f_b, 0}}, .node = &unrelated_owner};
    pns_clash f_z_against_g_w{.unification = {.goal = {&f_z, 0}, .head = {&g_w, 0}}, .node = &unrelated_owner};
};

}

TEST_F(PnsClashExplainerIntegrationTest, EveryBindingOfAChainAClashWalksThroughIsBlamed) {
    shared.record_binding(2, {&y, 0});
    binding_owners.record_owner(2, &first_owner);
    shared.record_binding(1, {&a, 0});
    binding_owners.record_owner(1, &second_owner);
    shared.record_binding(3, {&b, 0});
    binding_owners.record_owner(3, &unrelated_owner);

    EXPECT_EQ(blamed_owners(f_z_against_f_b),
              (std::set<const pns_path*>{&first_owner, &second_owner}));
}

TEST_F(PnsClashExplainerIntegrationTest, AClashOfFunctorsAloneBlamesNoBinding) {
    shared.record_binding(3, {&b, 0});
    binding_owners.record_owner(3, &unrelated_owner);

    EXPECT_TRUE(blamed_owners(f_z_against_g_w).empty());
}

TEST_F(PnsClashExplainerIntegrationTest, ExplainingLeavesTheSharedBindingsUnchanged) {
    shared.record_binding(2, {&y, 0});
    shared.record_binding(1, {&a, 0});
    binding_owners.record_owner(2, &first_owner);
    binding_owners.record_owner(1, &second_owner);

    (void)explainer.explain(f_z_against_f_b);

    ASSERT_NE(shared.find(2), nullptr);
    EXPECT_EQ(shared.find(2)->skeleton, &y);
    EXPECT_EQ(shared.find(0), nullptr);
}

TEST_F(PnsClashExplainerIntegrationTest, ScratchBindingsOfOneExplanationDoNotLeakIntoTheNext) {
    shared.record_binding(1, {&a, 0});
    binding_owners.record_owner(1, &second_owner);

    const pns_clash binds_z_then_fails{.unification = {.goal = {&p_z_a, 0}, .head = {&p_b_b, 0}},
                                       .node = &unrelated_owner};
    (void)explainer.explain(binds_z_then_fails);
    shared.record_binding(2, {&y, 0});
    binding_owners.record_owner(2, &first_owner);

    EXPECT_EQ(blamed_owners(f_z_against_f_b),
              (std::set<const pns_path*>{&first_owner, &second_owner}));
}

TEST_F(PnsClashExplainerIntegrationTest, BindingsMadeAfterTheClashsNodeAreNotBlamed) {
    shared.record_binding(0, {&a, 0});
    binding_owners.record_owner(0, &first_owner);
    shared.record_binding(1, {&b, 0});
    binding_owners.record_owner(1, &second_owner);

    const pns_clash p_y_x_against_p_a_b{.unification = {.goal = {&p_y_x, 0}, .head = {&p_a_b, 0}},
                                        .node = &first_owner};
    EXPECT_EQ(blamed_owners(p_y_x_against_p_a_b),
              (std::set<const pns_path*>{&first_owner}));
}
