// Integration: the unit goal age index kept in step with the real active goals by pns_unit_active_goal_eraser.
//
// The contract checked here: a goal that is resolved, and so erased from the active goals, is no unit goal any more,
// whichever way it was resolved; the index never holds a goal that is not active; and when the frames of both are
// popped together, both are as they were.

#include <cstddef>
#include <cstdint>
#include <random>
#include <set>
#include <tuple>
#include <vector>
#include <gtest/gtest.h>
#include "infrastructure/pns_active_goals.hpp"
#include "infrastructure/pns_unit_active_goal_eraser.hpp"
#include "infrastructure/pns_unit_goal_age_index.hpp"

namespace {

using goals_t = std::vector<const goal_lineage*>;

struct UnitGoalSlice {
    UnitGoalSlice()
        : eraser(active_goals, index) {
        push_frame();
    }

    void push_frame() {
        active_goals.push_frame();
        index.push_frame();
    }

    void pop_frame() {
        index.pop_frame();
        active_goals.pop_frame();
    }

    goals_t held() {
        goals_t in_order;
        index.push_frame();
        while (index.oldest().has_value()) {
            in_order.push_back(index.oldest().value());
            index.try_erase(index.oldest().value());
        }
        index.pop_frame();
        return in_order;
    }

    pns_active_goals active_goals;
    pns_unit_goal_age_index index;
    pns_unit_active_goal_eraser<pns_active_goals, pns_unit_goal_age_index> eraser;
};

struct PnsUnitGoalAgeIndexIntegrationTest : public ::testing::Test {
    void activate(size_t number) { slice.active_goals.insert_active_goal(&gl[number]); }
    void make_unit(size_t number) { slice.index.push(&gl[number]); }
    void resolve(size_t number) { slice.eraser.erase_active_goal(&gl[number]); }

    goals_t goals(std::vector<size_t> numbers) {
        goals_t named;
        for (const size_t number : numbers)
            named.push_back(&gl[number]);
        return named;
    }

    UnitGoalSlice slice;
    goal_lineage gl[6]{{nullptr, 0}, {nullptr, 1}, {nullptr, 2}, {nullptr, 3}, {nullptr, 4}, {nullptr, 5}};
};

}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, AResolvedUnitGoalIsNeitherActiveNorAUnitGoal) {
    activate(0);
    make_unit(0);
    resolve(0);
    EXPECT_FALSE(slice.active_goals.is_active_goal(&gl[0]));
    EXPECT_FALSE(slice.index.oldest().has_value());
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, ResolvingAGoalThatIsNoUnitGoalLeavesTheUnitGoalsAsTheyWere) {
    activate(0);
    activate(1);
    activate(2);
    make_unit(0);
    make_unit(2);
    resolve(1);
    EXPECT_FALSE(slice.active_goals.is_active_goal(&gl[1]));
    EXPECT_EQ(slice.held(), goals({0, 2}));
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, ResolvingTheOldestUnitGoalMakesTheNextOldestTheOldest) {
    for (size_t number = 0; number < 3; ++number) {
        activate(number);
        make_unit(number);
    }
    resolve(0);
    EXPECT_EQ(slice.index.oldest(), &gl[1]);
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, ResolvingAUnitGoalThatIsNotTheOldestLeavesTheOldest) {
    for (size_t number = 0; number < 3; ++number) {
        activate(number);
        make_unit(number);
    }
    resolve(1);
    EXPECT_EQ(slice.held(), goals({0, 2}));
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, APoppedFrameGivesBackAResolvedUnitGoalToBoth) {
    activate(0);
    activate(1);
    make_unit(0);
    make_unit(1);
    slice.push_frame();
    resolve(0);
    slice.pop_frame();
    EXPECT_TRUE(slice.active_goals.is_active_goal(&gl[0]));
    EXPECT_EQ(slice.held(), goals({0, 1}));
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, APoppedFrameTakesBackAGoalThatBecameActiveAndUnitInIt) {
    activate(0);
    make_unit(0);
    slice.push_frame();
    activate(1);
    make_unit(1);
    slice.pop_frame();
    EXPECT_FALSE(slice.active_goals.is_active_goal(&gl[1]));
    EXPECT_EQ(slice.held(), goals({0}));
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, AGoalThatBecameUnitAndWasResolvedInOneFrameIsActiveAndNoUnitGoalAfterIt) {
    activate(0);
    slice.push_frame();
    make_unit(0);
    resolve(0);
    slice.pop_frame();
    EXPECT_TRUE(slice.active_goals.is_active_goal(&gl[0]));
    EXPECT_FALSE(slice.index.oldest().has_value());
}

TEST_F(PnsUnitGoalAgeIndexIntegrationTest, AnEpisodeOfResolutionsIsUndoneWholeAndCanBeRunAgain) {
    for (size_t number = 0; number < 4; ++number)
        activate(number);
    make_unit(1);
    make_unit(3);
    for (size_t episode = 0; episode < 3; ++episode) {
        slice.push_frame();
        resolve(1);
        activate(4);
        make_unit(4);
        resolve(0);
        make_unit(2);
        EXPECT_EQ(slice.held(), goals({3, 4, 2}));
        resolve(3);
        resolve(4);
        resolve(2);
        EXPECT_FALSE(slice.index.oldest().has_value());
        EXPECT_TRUE(slice.active_goals.empty());
        slice.pop_frame();
        EXPECT_EQ(slice.held(), goals({1, 3}));
        EXPECT_EQ(slice.active_goals.list_active_goals().size(), 4);
    }
}

namespace {

// Random lives of goals: a goal becomes active, may become a unit goal while it is active, and is resolved. Frames of
// both stores are pushed and popped together. A plain model runs beside them.
struct PnsUnitGoalAgeIndexLifeTest : public ::testing::TestWithParam<std::tuple<uint32_t, uint32_t>> {
    static constexpr size_t k_step_count = 400;
    static constexpr size_t k_goal_count = 14;

    struct model_state {
        std::set<const goal_lineage*> active;
        goals_t units;
    };

    PnsUnitGoalAgeIndexLifeTest() {
        for (size_t number = 0; number < k_goal_count; ++number)
            pool.push_back(goal_lineage{nullptr, number});
    }

    void erase_unit_in_model(const goal_lineage* goal) {
        for (size_t place = 0; place < model.units.size(); ++place) {
            if (model.units[place] != goal)
                continue;
            model.units.erase(model.units.begin() + static_cast<std::ptrdiff_t>(place));
            return;
        }
    }

    bool unit_in_model(const goal_lineage* goal) {
        for (const goal_lineage* unit : model.units)
            if (unit == goal)
                return true;
        return false;
    }

    UnitGoalSlice slice;
    std::vector<goal_lineage> pool;
    model_state model;
    std::vector<model_state> model_frames;
};

}

TEST_P(PnsUnitGoalAgeIndexLifeTest, NoUnitGoalIsEverInactiveAndBothStoresAgreeWithAPlainModel) {
    std::mt19937 engine{std::get<0>(GetParam())};
    const uint32_t frame_share = std::get<1>(GetParam());
    for (size_t step = 0; step < k_step_count; ++step) {
        const uint32_t draw = std::uniform_int_distribution<uint32_t>(0, 99)(engine);
        const goal_lineage* goal = &pool[std::uniform_int_distribution<size_t>(0, k_goal_count - 1)(engine)];
        const bool active = model.active.contains(goal);
        const bool frame_step = draw < frame_share;
        const bool pushes_frame = frame_step && (draw % 2 == 0 || model_frames.empty());
        const bool pops_frame = frame_step && !pushes_frame;
        const bool activates = !frame_step && !active;
        const bool becomes_unit = !frame_step && active && draw % 3 != 0;
        const bool resolved = !frame_step && active && !becomes_unit;
        if (pushes_frame) {
            slice.push_frame();
            model_frames.push_back(model);
        }
        if (pops_frame) {
            slice.pop_frame();
            model = model_frames.back();
            model_frames.pop_back();
        }
        if (activates) {
            slice.active_goals.insert_active_goal(goal);
            model.active.insert(goal);
        }
        if (becomes_unit) {
            slice.index.push(goal);
            if (!unit_in_model(goal))
                model.units.push_back(goal);
        }
        if (resolved) {
            slice.eraser.erase_active_goal(goal);
            model.active.erase(goal);
            erase_unit_in_model(goal);
        }
        const goals_t held = slice.held();
        ASSERT_EQ(held, model.units) << "step " << step;
        ASSERT_EQ(slice.active_goals.list_active_goals(), model.active) << "step " << step;
        for (const goal_lineage* unit : held)
            ASSERT_TRUE(slice.active_goals.is_active_goal(unit)) << "step " << step;
    }
}

INSTANTIATE_TEST_SUITE_P(SeedsAndFrameShares, PnsUnitGoalAgeIndexLifeTest,
                         ::testing::Combine(::testing::Range(uint32_t{0}, uint32_t{40}),
                                            ::testing::Values(uint32_t{5}, uint32_t{20}, uint32_t{45})));
