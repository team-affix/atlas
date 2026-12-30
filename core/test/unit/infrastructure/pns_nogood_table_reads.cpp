#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_nogood_table_reads.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct PnsNogoodTableReadsTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    pns_nogood_table_reads reads;
};

}

TEST_F(PnsNogoodTableReadsTest, ANogoodThatRestsOnNoTableHasNoReads) {
    EXPECT_THAT(reads.get_table_reads(&node), IsEmpty());
}

TEST_F(PnsNogoodTableReadsTest, SettingANogoodsReadsAgainReplacesThem) {
    const pns_table_read later{.call = &call, .answer_count = 3};
    reads.set_table_reads(&node, {pns_table_read{.call = &other_call, .answer_count = 1}});
    reads.set_table_reads(&node, {later});
    EXPECT_THAT(reads.get_table_reads(&node), ElementsAre(later));
    EXPECT_THAT(reads.get_table_reads(&other_node), IsEmpty());
}
