#include <unordered_map>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_tree_trimmer.hpp"
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_choice_hash.hpp"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;

namespace {

using children_t = std::unordered_map<mcts_choice, mcts_tree_node_id, mcts_choice_hash>;

struct MockFindTreeNode {
    MOCK_METHOD(const mcts_tree_node_id*, find_tree_node, (const pns_path*), (const));
};

struct MockListChildren {
    MOCK_METHOD(const children_t&, list_children, (mcts_tree_node_id), (const));
};

struct MockEraseVisits {
    MOCK_METHOD(void, erase_visits, (mcts_tree_node_id));
};

struct MockEraseValue {
    MOCK_METHOD(void, erase_value, (mcts_tree_node_id));
};

struct MockEraseChildren {
    MOCK_METHOD(void, erase_children, (mcts_tree_node_id));
};

// The nogood's turn reached tree node 10, whose children are 11 and 12; 11 has a child 13.
struct DbuctPnsTreeTrimmerTest : public ::testing::Test {
    DbuctPnsTreeTrimmerTest() {
        ON_CALL(find_tree_node, find_tree_node(&nogood)).WillByDefault(Return(&nogood_node));
        ON_CALL(list_children, list_children(_)).WillByDefault(ReturnRef(no_children));
        ON_CALL(list_children, list_children(10)).WillByDefault(ReturnRef(nogood_children));
        ON_CALL(list_children, list_children(11)).WillByDefault(ReturnRef(first_children));
    }

    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 1};
    const mcts_tree_node_id nogood_node = 10;
    children_t nogood_children{{rule_id{1}, 11}, {rule_id{2}, 12}};
    children_t first_children{{rule_id{3}, 13}};
    children_t no_children{};

    NiceMock<MockFindTreeNode> find_tree_node;
    NiceMock<MockListChildren> list_children;
    NiceMock<MockEraseVisits> erase_visits;
    NiceMock<MockEraseValue> erase_value;
    NiceMock<MockEraseChildren> erase_children;
    dbuct_pns_tree_trimmer<NiceMock<MockFindTreeNode>, NiceMock<MockListChildren>, NiceMock<MockEraseVisits>,
                           NiceMock<MockEraseValue>, NiceMock<MockEraseChildren>>
        trimmer{find_tree_node, list_children, erase_visits, erase_value, erase_children};
};

}

TEST_F(DbuctPnsTreeTrimmerTest, ANogoodWhoseTurnReachedNoTreeNodeErasesNothing) {
    StrictMock<MockEraseVisits> strict_visits;
    StrictMock<MockEraseValue> strict_value;
    StrictMock<MockEraseChildren> strict_children;
    dbuct_pns_tree_trimmer<NiceMock<MockFindTreeNode>, NiceMock<MockListChildren>, StrictMock<MockEraseVisits>,
                           StrictMock<MockEraseValue>, StrictMock<MockEraseChildren>>
        strict_trimmer{find_tree_node, list_children, strict_visits, strict_value, strict_children};
    EXPECT_CALL(find_tree_node, find_tree_node(&nogood)).WillOnce(Return(nullptr));
    EXPECT_EQ(strict_trimmer.trim_tree_below(&nogood), 0u);
}

TEST_F(DbuctPnsTreeTrimmerTest, EveryTreeNodeBelowTheNogoodsNodeLosesItsVisitsValueAndChildren) {
    EXPECT_CALL(erase_children, erase_children(10));
    for (const mcts_tree_node_id node : {11, 12, 13}) {
        EXPECT_CALL(erase_visits, erase_visits(node));
        EXPECT_CALL(erase_value, erase_value(node));
        EXPECT_CALL(erase_children, erase_children(node));
    }
    EXPECT_EQ(trimmer.trim_tree_below(&nogood), 3u);
}

TEST_F(DbuctPnsTreeTrimmerTest, TheNogoodsTreeNodeKeepsItsVisitsAndValueAndLosesItsChildren) {
    EXPECT_CALL(erase_visits, erase_visits(_)).Times(AnyNumber());
    EXPECT_CALL(erase_value, erase_value(_)).Times(AnyNumber());
    EXPECT_CALL(erase_children, erase_children(_)).Times(AnyNumber());
    EXPECT_CALL(erase_visits, erase_visits(10)).Times(0);
    EXPECT_CALL(erase_value, erase_value(10)).Times(0);
    EXPECT_CALL(erase_children, erase_children(10));
    trimmer.trim_tree_below(&nogood);
}
