#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_conflict_set_finder.hpp"
#include "value_objects/expr.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockFindResolutionNode {
    MOCK_METHOD(const pns_path*, find_node, (const resolution_lineage*), (const));
};

struct MockGetClashes {
    MOCK_METHOD(const std::vector<pns_clash>&, get_clashes, (const goal_lineage*), (const));
};

struct MockExplainClash {
    MOCK_METHOD(std::vector<uint32_t>, explain, (const pns_clash&));
};

struct MockExplainResolution {
    MOCK_METHOD(std::vector<uint32_t>, explain_resolution, (const pns_path*));
};

struct MockFindBindingOwner {
    MOCK_METHOD(const pns_path*, find_owner, (uint32_t), (const));
};

struct MockGetNogoodEliminations {
    MOCK_METHOD(const std::vector<const pns_path*>&, get_nogood_eliminations, (const goal_lineage*), (const));
};

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

// The search below starts from initial goal `root_goal`. Decision `decision` resolves it, creating `child_goal`.
// `propagation` resolves `child_goal`, creating `grandchild_goal`. Nodes have no turn record unless a test gives one.
struct PnsConflictSetFinderTest : public ::testing::Test {
    PnsConflictSetFinderTest() {
        ON_CALL(clashes, get_clashes(_)).WillByDefault(ReturnRef(no_clashes));
        ON_CALL(nogoods_of_goal, get_nogood_eliminations(_)).WillByDefault(ReturnRef(no_nogoods));
        ON_CALL(turns, find_turn(_)).WillByDefault(Return(nullptr));
        ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(&decision_turn));
        ON_CALL(turns, find_turn(&other_decision)).WillByDefault(Return(&decision_turn));
        ON_CALL(resolution_nodes, find_node(&decision_rl)).WillByDefault(Return(&decision));
        ON_CALL(resolution_nodes, find_node(&propagation_rl)).WillByDefault(Return(&propagation));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage decision_rl{.parent = &root_goal, .idx = 0};
    goal_lineage child_goal{.parent = &decision_rl, .idx = 0};
    resolution_lineage propagation_rl{.parent = &child_goal, .idx = 0};
    goal_lineage grandchild_goal{.parent = &propagation_rl, .idx = 0};
    resolution_lineage other_rl{.parent = &root_goal, .idx = 1};

    pns_path decision{.parent = nullptr, .resolution = &decision_rl};
    pns_path propagation{.parent = &decision, .resolution = &propagation_rl};
    pns_path other_decision{.parent = nullptr, .resolution = &other_rl};

    pns_turn_record decision_turn{.options = {&decision_rl, &other_rl}, .turn_count = 1, .decision_count = 1};
    pns_turn_record forced_turn{.options = {&decision_rl}, .turn_count = 1, .decision_count = 0};

    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_clash clash{.unification = {.goal = {&goal_expr, 0}, .head = {&head_expr, 4}}};
    std::vector<pns_clash> no_clashes{};
    std::vector<pns_clash> one_clash{clash};
    std::vector<const pns_path*> no_nogoods{};

    NiceMock<MockFindResolutionNode> resolution_nodes;
    NiceMock<MockGetClashes> clashes;
    NiceMock<MockExplainClash> explainer;
    NiceMock<MockExplainResolution> resolution_explainer;
    NiceMock<MockFindBindingOwner> owners;
    NiceMock<MockGetNogoodEliminations> nogoods_of_goal;
    NiceMock<MockFindNogood> nogoods;
    NiceMock<MockFindTurn> turns;
    pns_conflict_set_finder<NiceMock<MockFindResolutionNode>, NiceMock<MockGetClashes>, NiceMock<MockExplainClash>,
                            NiceMock<MockExplainResolution>, NiceMock<MockFindBindingOwner>,
                            NiceMock<MockGetNogoodEliminations>, NiceMock<MockFindNogood>, NiceMock<MockFindTurn>>
        finder{resolution_nodes, clashes, explainer, resolution_explainer, owners, nogoods_of_goal, nogoods, turns};
};

}

TEST_F(PnsConflictSetFinderTest, AnInitialGoalWithNoEliminationReasonsDependsOnNoDecision) {
    EXPECT_TRUE(finder.find_conflict_set(&root_goal).decisions.empty());
}

TEST_F(PnsConflictSetFinderTest, AGoalCreatedByADecisionBlamesThatDecision) {
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, AGoalCreatedByAPropagationBlamesWhatThePropagationsGoalDependsOn) {
    EXPECT_EQ(finder.find_conflict_set(&grandchild_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, AClashBlamesTheDecisionsOwningTheBindingsItRead) {
    ON_CALL(clashes, get_clashes(&root_goal)).WillByDefault(ReturnRef(one_clash));
    ON_CALL(explainer, explain(clash)).WillByDefault(Return(std::vector<uint32_t>{5, 6}));
    ON_CALL(owners, find_owner(5)).WillByDefault(Return(&decision));
    ON_CALL(owners, find_owner(6)).WillByDefault(Return(&other_decision));
    EXPECT_EQ(finder.find_conflict_set(&root_goal).decisions,
              pns_conflict_set::of({&decision, &other_decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, AClashOnABindingOwnedByAPropagationExpandsThroughThePropagation) {
    ON_CALL(clashes, get_clashes(&root_goal)).WillByDefault(ReturnRef(one_clash));
    ON_CALL(explainer, explain(clash)).WillByDefault(Return(std::vector<uint32_t>{5}));
    ON_CALL(owners, find_owner(5)).WillByDefault(Return(&propagation));
    EXPECT_EQ(finder.find_conflict_set(&root_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, ANogoodEliminationAddsItsConflictSetLessTheNogoodItself) {
    const pns_conflict_set stored = pns_conflict_set::of({&other_decision, &decision});
    const std::vector<const pns_path*> eliminated_by{&other_decision};
    ON_CALL(nogoods_of_goal, get_nogood_eliminations(&root_goal)).WillByDefault(ReturnRef(eliminated_by));
    ON_CALL(nogoods, find_nogood(&other_decision)).WillByDefault(Return(&stored));
    EXPECT_EQ(finder.find_conflict_set(&root_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, ATurnANogoodLeftWithOneOptionIsExpandedRatherThanBlamed) {
    ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(&forced_turn));
    EXPECT_TRUE(finder.find_conflict_set(&child_goal).decisions.empty());
}

TEST_F(PnsConflictSetFinderTest, AGoalReachedTwiceIsExpandedOnce) {
    ON_CALL(clashes, get_clashes(&child_goal)).WillByDefault(ReturnRef(one_clash));
    ON_CALL(owners, find_owner(5)).WillByDefault(Return(&propagation));
    EXPECT_CALL(explainer, explain(clash)).Times(1).WillRepeatedly(Return(std::vector<uint32_t>{5}));
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, ADecisionAlsoBlamesTheOwnersOfTheBindingsItsOwnUnificationRead) {
    ON_CALL(resolution_explainer, explain_resolution(&decision)).WillByDefault(Return(std::vector<uint32_t>{7}));
    ON_CALL(owners, find_owner(7)).WillByDefault(Return(&other_decision));
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions,
              pns_conflict_set::of({&decision, &other_decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, APropagationBlamesTheOwnersOfTheBindingsItsOwnUnificationRead) {
    ON_CALL(resolution_explainer, explain_resolution(&propagation)).WillByDefault(Return(std::vector<uint32_t>{7}));
    ON_CALL(owners, find_owner(7)).WillByDefault(Return(&other_decision));
    EXPECT_EQ(finder.find_conflict_set(&grandchild_goal).decisions,
              pns_conflict_set::of({&decision, &other_decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, ANodeReachedTwiceIsExplainedOnce) {
    ON_CALL(clashes, get_clashes(&child_goal)).WillByDefault(ReturnRef(one_clash));
    ON_CALL(explainer, explain(clash)).WillByDefault(Return(std::vector<uint32_t>{5}));
    ON_CALL(owners, find_owner(5)).WillByDefault(Return(&decision));
    EXPECT_CALL(resolution_explainer, explain_resolution(&decision)).Times(1);
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}

TEST_F(PnsConflictSetFinderTest, ALaterSearchRevisitsWhatAnEarlierOneVisited) {
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions, pns_conflict_set::of({&decision}).decisions);
    EXPECT_EQ(finder.find_conflict_set(&child_goal).decisions, pns_conflict_set::of({&decision}).decisions);
}
