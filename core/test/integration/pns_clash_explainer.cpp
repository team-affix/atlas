// Integration: a clash is explained over the real shared bind map, read recorder, overlay and unifier, so the
// bindings it blames are exactly the shared ones unification walks through, chains included.

#include <set>
#include <gtest/gtest.h>
#include "infrastructure/globalizer.hpp"
#include "infrastructure/pns_base_read_recorder.hpp"
#include "infrastructure/pns_bind_map.hpp"
#include "infrastructure/pns_binding_owners.hpp"
#include "infrastructure/pns_clash_explainer.hpp"
#include "infrastructure/pns_overlay_bind_map.hpp"
#include "infrastructure/unifier.hpp"
#include "functor_fixture.hpp"
#include "value_objects/expr.hpp"

namespace {

using shared_map_t = pns_bind_map<globalizer>;
using recorder_t = pns_base_read_recorder<shared_map_t>;
using overlay_t = pns_overlay_bind_map<globalizer, recorder_t>;
using unifier_t = unifier<globalizer, overlay_t>;
using explainer_t = pns_clash_explainer<overlay_t, recorder_t, unifier_t, recorder_t>;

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
    recorder_t recorder{shared};
    overlay_t overlay{globals, recorder};
    unifier_t unify{globals, &overlay};
    explainer_t explainer{overlay, recorder, unify, recorder};
    pns_binding_owners binding_owners;

    pns_path first_owner{.parent = nullptr, .resolution = nullptr};
    pns_path second_owner{.parent = &first_owner, .resolution = nullptr};
    pns_path unrelated_owner{.parent = &second_owner, .resolution = nullptr};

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
};

}

TEST_F(PnsClashExplainerIntegrationTest, EveryBindingOfAChainAClashWalksThroughIsBlamed) {
    shared.bind(2, {&y, 0});
    binding_owners.record_owner(2, &first_owner);
    shared.bind(1, {&a, 0});
    binding_owners.record_owner(1, &second_owner);
    shared.bind(3, {&b, 0});
    binding_owners.record_owner(3, &unrelated_owner);

    EXPECT_EQ(blamed_owners(pns_clash{.goal = {&f_z, 0}, .head = {&f_b, 0}}),
              (std::set<const pns_path*>{&first_owner, &second_owner}));
}

TEST_F(PnsClashExplainerIntegrationTest, AClashOfFunctorsAloneBlamesNoBinding) {
    shared.bind(3, {&b, 0});
    binding_owners.record_owner(3, &unrelated_owner);

    EXPECT_TRUE(blamed_owners(pns_clash{.goal = {&f_z, 0}, .head = {&g_w, 0}}).empty());
}

TEST_F(PnsClashExplainerIntegrationTest, ExplainingLeavesTheSharedBindingsUnchanged) {
    shared.bind(2, {&y, 0});
    shared.bind(1, {&a, 0});
    binding_owners.record_owner(2, &first_owner);
    binding_owners.record_owner(1, &second_owner);

    (void)explainer.explain(pns_clash{.goal = {&f_z, 0}, .head = {&f_b, 0}});

    ASSERT_NE(shared.find(2), nullptr);
    EXPECT_EQ(shared.find(2)->skeleton, &y);
    EXPECT_EQ(shared.find(0), nullptr);
}

TEST_F(PnsClashExplainerIntegrationTest, ScratchBindingsOfOneExplanationDoNotLeakIntoTheNext) {
    shared.bind(1, {&a, 0});
    binding_owners.record_owner(1, &second_owner);

    const pns_clash binds_z_then_fails{.goal = {&p_z_a, 0}, .head = {&p_b_b, 0}};
    (void)explainer.explain(binds_z_then_fails);
    shared.bind(2, {&y, 0});
    binding_owners.record_owner(2, &first_owner);

    EXPECT_EQ(blamed_owners(pns_clash{.goal = {&f_z, 0}, .head = {&f_b, 0}}),
              (std::set<const pns_path*>{&first_owner, &second_owner}));
}
