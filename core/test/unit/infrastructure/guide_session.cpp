#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_session.hpp"

using ::testing::InSequence;
using ::testing::Return;

namespace {

struct MockGuideFunctions {
    MOCK_METHOD(void*, create, ());
    MOCK_METHOD(void, destroy, (void*));
    MOCK_METHOD(std::optional<const goal_lineage*>, try_choose_goal, (void*, const solver_view&));
    MOCK_METHOD(std::optional<rule_id>, try_choose_candidate,
                (void*, const solver_view&, const goal_lineage*, const std::vector<rule_id>&));
};

MockGuideFunctions* functions = nullptr;

void* create() {
    return functions->create();
}

void destroy(void* guide) {
    functions->destroy(guide);
}

std::optional<const goal_lineage*> try_choose_goal(void* guide, const solver_view& view) {
    return functions->try_choose_goal(guide, view);
}

std::optional<rule_id> try_choose_candidate(void* guide, const solver_view& view, const goal_lineage* gl,
                                            const std::vector<rule_id>& candidates) {
    return functions->try_choose_candidate(guide, view, gl, candidates);
}

struct GuideSessionTest : public ::testing::Test {
    GuideSessionTest() { functions = &guide_functions; }
    ~GuideSessionTest() { functions = nullptr; }

    int state = 0;
    goal_lineage goal{.parent = nullptr, .idx = 0};
    solver_view view{};
    std::vector<rule_id> candidates{2, 5};
    MockGuideFunctions guide_functions;
    guide_definition definition{
        .version = k_guide_version,
        .create = &create,
        .destroy = &destroy,
        .try_choose_goal = &try_choose_goal,
        .try_choose_candidate = &try_choose_candidate};
};

}

TEST_F(GuideSessionTest, OneGuideAnswersEveryQuestionFromConstructionToDestruction) {
    InSequence sequence;
    EXPECT_CALL(guide_functions, create()).WillOnce(Return(&state));
    EXPECT_CALL(guide_functions, try_choose_goal(&state, view)).WillOnce(Return(&goal));
    EXPECT_CALL(guide_functions, try_choose_candidate(&state, view, &goal, candidates)).WillOnce(Return(5));
    EXPECT_CALL(guide_functions, destroy(&state));

    guide_session session{definition};
    EXPECT_EQ(session.try_choose_goal(view), &goal);
    EXPECT_EQ(session.try_choose_candidate(view, &goal, candidates), 5);
}

TEST_F(GuideSessionTest, NoOpinionIsPassedOn) {
    EXPECT_CALL(guide_functions, create()).WillOnce(Return(&state));
    EXPECT_CALL(guide_functions, try_choose_goal(&state, view)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(guide_functions, try_choose_candidate(&state, view, &goal, candidates)).WillOnce(Return(std::nullopt));
    EXPECT_CALL(guide_functions, destroy(&state));

    guide_session session{definition};
    EXPECT_EQ(session.try_choose_goal(view), std::nullopt);
    EXPECT_EQ(session.try_choose_candidate(view, &goal, candidates), std::nullopt);
}
