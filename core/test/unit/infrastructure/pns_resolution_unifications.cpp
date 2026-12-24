#include <stdexcept>
#include <gtest/gtest.h>
#include "infrastructure/pns_resolution_unifications.hpp"
#include "value_objects/expr.hpp"

namespace {

struct PnsResolutionUnificationsTest : public ::testing::Test {
    expr goal_expr{expr::var{0}};
    expr head_expr{expr::functor{1, {}}};
    pns_path first{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path second{.parent = &first, .resolution = nullptr, .depth = 2};
    pns_resolution_unification first_unification{.goal = {&goal_expr, 0}, .head = {&head_expr, 2}};
    pns_resolution_unification second_unification{.goal = {&goal_expr, 3}, .head = {&head_expr, 5}};
    pns_resolution_unifications unifications{};
};

}

TEST_F(PnsResolutionUnificationsTest, ARecordedUnificationIsFound) {
    unifications.record_unification(&first, first_unification);
    EXPECT_EQ(unifications.find_unification(&first), first_unification);
}

TEST_F(PnsResolutionUnificationsTest, PoppingAFrameForgetsTheUnificationsRecordedSinceItWasPushed) {
    unifications.record_unification(&first, first_unification);
    unifications.push_frame();
    unifications.record_unification(&second, second_unification);
    unifications.pop_frame();
    EXPECT_EQ(unifications.find_unification(&first), first_unification);
    EXPECT_THROW(unifications.find_unification(&second), std::out_of_range);
}

TEST_F(PnsResolutionUnificationsTest, RecordingANodeTwiceBreaksTheInvariant) {
    unifications.record_unification(&first, first_unification);
    EXPECT_THROW(unifications.record_unification(&first, second_unification), std::logic_error);
}
