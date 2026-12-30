#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_turn_visits.hpp"
#include "value_objects/pns_path.hpp"

namespace {

struct PnsTurnVisitsTest : public ::testing::Test {
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    pns_turn_visits visits;
};

}

TEST_F(PnsTurnVisitsTest, VisitsAreCountedPerPath) {
    visits.add_visit(&node);
    visits.add_visit(&node);
    EXPECT_EQ(visits.get_visit_count(&node), 2u);
    EXPECT_EQ(visits.get_visit_count(&other_node), 0u);
}

TEST_F(PnsTurnVisitsTest, TheEmptyPathHasItsOwnCount) {
    visits.add_visit(nullptr);
    EXPECT_EQ(visits.get_visit_count(nullptr), 1u);
}
