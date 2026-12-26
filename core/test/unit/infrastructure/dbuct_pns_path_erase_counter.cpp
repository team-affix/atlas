#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_path_erase_counter.hpp"

using ::testing::InSequence;
using ::testing::StrictMock;

namespace {

struct MockErasePath {
    MOCK_METHOD(void, erase_path, (const pns_path*));
};

struct MockCountPathNode {
    MOCK_METHOD(void, count_path_node, ());
};

struct DbuctPnsPathEraseCounterTest : public ::testing::Test {
    pns_path path{.parent = nullptr, .resolution = nullptr, .depth = 1};
    StrictMock<MockErasePath> erase_path;
    StrictMock<MockCountPathNode> count_path_node;
    dbuct_pns_path_erase_counter<StrictMock<MockErasePath>, StrictMock<MockCountPathNode>> counter{erase_path, count_path_node};
};

}

TEST_F(DbuctPnsPathEraseCounterTest, ErasesThePathNodeThenCountsIt) {
    InSequence order;
    EXPECT_CALL(erase_path, erase_path(&path));
    EXPECT_CALL(count_path_node, count_path_node());
    counter.erase_path(&path);
}
