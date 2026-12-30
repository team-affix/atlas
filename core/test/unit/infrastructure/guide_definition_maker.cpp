#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/guide_definition_maker.hpp"

using ::testing::Return;

namespace {

struct MockGuide {
    MockGuide() { ++alive; }
    ~MockGuide() { --alive; }
    MOCK_METHOD(std::optional<const goal_lineage*>, try_choose_goal, (const solver_view&));
    MOCK_METHOD(std::optional<rule_id>, try_choose_candidate,
                (const solver_view&, const goal_lineage*, const std::vector<rule_id>&));
    static inline int alive = 0;
};

struct GuideDefinitionMakerTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    solver_view view{};
    std::vector<rule_id> candidates{2, 5};
    guide_definition_maker<MockGuide> maker;
    guide_definition definition = maker.make();
};

}

TEST_F(GuideDefinitionMakerTest, TheDefinitionCarriesThisGuideVersion) {
    EXPECT_EQ(definition.version, k_guide_version);
}

TEST_F(GuideDefinitionMakerTest, EachCreateMakesAGuideThatDestroyEnds) {
    void* first = definition.create();
    void* second = definition.create();
    EXPECT_NE(first, second);
    EXPECT_EQ(MockGuide::alive, 2);
    definition.destroy(first);
    definition.destroy(second);
    EXPECT_EQ(MockGuide::alive, 0);
}

TEST_F(GuideDefinitionMakerTest, QuestionsGoToTheGuideTheyAreAskedOf) {
    void* guide = definition.create();
    EXPECT_CALL(*static_cast<MockGuide*>(guide), try_choose_goal(view)).WillOnce(Return(&goal));
    EXPECT_CALL(*static_cast<MockGuide*>(guide), try_choose_candidate(view, &goal, candidates)).WillOnce(Return(5));
    EXPECT_EQ(definition.try_choose_goal(guide, view), &goal);
    EXPECT_EQ(definition.try_choose_candidate(guide, view, &goal, candidates), 5);
    definition.destroy(guide);
}
