#include <optional>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_tasks.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"

namespace {

struct PnsTableTasksTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_table_tasks tasks;
};

}

TEST_F(PnsTableTasksTest, ACallWithoutATaskHasNone) {
    EXPECT_FALSE(tasks.find_task(&call).has_value());
}

TEST_F(PnsTableTasksTest, ATaskIsFoundByItsCallAndItsCallByTheTask) {
    tasks.insert_task(&call, 4);
    tasks.insert_task(&other_call, 5);
    EXPECT_EQ(tasks.find_task(&call), std::optional<rule_id>{4});
    EXPECT_EQ(tasks.get_call(4), &call);
    EXPECT_EQ(tasks.get_call(5), &other_call);
}
