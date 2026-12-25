#include <gtest/gtest.h>
#include "infrastructure/pns_lineage_pool.hpp"

namespace {

struct PnsLineagePoolTest : public ::testing::Test {
    pns_lineage_pool pool{};
};

}

TEST_F(PnsLineagePoolTest, EqualLineagesAreInternedToOnePointer) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    const resolution_lineage* rl = pool.make_resolution_lineage(gl, 3);
    EXPECT_EQ(pool.make_goal_lineage(nullptr, 0), gl);
    EXPECT_EQ(pool.make_resolution_lineage(gl, 3), rl);
    EXPECT_EQ(rl->parent, gl);
    EXPECT_EQ(rl->idx, 3u);
}

TEST_F(PnsLineagePoolTest, FindingALineageNeverMadeGivesNothingAndMakesNothing) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), nullptr);
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), nullptr);
}

TEST_F(PnsLineagePoolTest, AMadeLineageIsFound) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    const resolution_lineage* rl = pool.make_resolution_lineage(gl, 3);
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), rl);
}

TEST_F(PnsLineagePoolTest, PoppingAFrameForgetsTheUnpinnedResolutionLineagesMadeSinceItWasPushed) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    pool.push_frame();
    pool.make_resolution_lineage(gl, 3);
    pool.pop_frame();
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), nullptr);
}

TEST_F(PnsLineagePoolTest, AGoalLineageMadeInAFrameOutlivesItsPop) {
    const goal_lineage* root = pool.make_goal_lineage(nullptr, 0);
    const resolution_lineage* rl = pool.make_resolution_lineage(root, 3);
    pool.pin_resolution_lineage(rl);
    pool.push_frame();
    const goal_lineage* gl = pool.make_goal_lineage(rl, 1);
    pool.pop_frame();
    EXPECT_EQ(pool.make_goal_lineage(rl, 1), gl);
}

TEST_F(PnsLineagePoolTest, AResolutionLineageMadeBeforeAFrameWasPushedOutlivesItsPop) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    const resolution_lineage* rl = pool.make_resolution_lineage(gl, 3);
    pool.push_frame();
    EXPECT_EQ(pool.make_resolution_lineage(gl, 3), rl);
    pool.pop_frame();
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), rl);
}

TEST_F(PnsLineagePoolTest, APinnedResolutionLineageOutlivesThePopOfTheFrameItWasMadeIn) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    pool.push_frame();
    const resolution_lineage* rl = pool.make_resolution_lineage(gl, 3);
    pool.pin_resolution_lineage(rl);
    pool.pop_frame();
    EXPECT_EQ(pool.find_resolution_lineage(gl, 3), rl);
}

TEST_F(PnsLineagePoolTest, NestedFramesForgetTheirResolutionLineagesOneFrameAtATime) {
    const goal_lineage* gl = pool.make_goal_lineage(nullptr, 0);
    pool.push_frame();
    const resolution_lineage* outer = pool.make_resolution_lineage(gl, 1);
    pool.push_frame();
    pool.make_resolution_lineage(gl, 2);
    pool.pop_frame();
    EXPECT_EQ(pool.find_resolution_lineage(gl, 2), nullptr);
    EXPECT_EQ(pool.find_resolution_lineage(gl, 1), outer);
    pool.pop_frame();
    EXPECT_EQ(pool.find_resolution_lineage(gl, 1), nullptr);
}

TEST_F(PnsLineagePoolTest, PinningALineageNeverMadeBreaksTheInvariant) {
    const resolution_lineage stranger{.parent = nullptr, .idx = 9};
    EXPECT_THROW(pool.pin_resolution_lineage(&stranger), std::out_of_range);
}

TEST_F(PnsLineagePoolTest, PoppingTheBaseFrameBreaksTheInvariant) {
    EXPECT_THROW(pool.pop_frame(), std::logic_error);
}
