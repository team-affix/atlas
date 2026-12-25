#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/dbuct_pns_path_trimmer.hpp"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindFirstChild {
    MOCK_METHOD(const pns_path*, find_first_child, (const pns_path*), (const));
};

struct MockFindNextSibling {
    MOCK_METHOD(const pns_path*, find_next_sibling, (const pns_path*), (const));
};

struct MockEraseGoalChoice {
    MOCK_METHOD(void, erase_goal_choice, (const pns_path*));
};

struct MockEraseNogood {
    MOCK_METHOD(void, erase_nogood, (const pns_path*));
};

struct MockEraseTreeNode {
    MOCK_METHOD(void, erase_tree_node, (const pns_path*));
};

struct MockErasePath {
    MOCK_METHOD(void, erase_path, (const pns_path*));
};

struct MockDetachChildren {
    MOCK_METHOD(void, detach_children, (const pns_path*));
};

// The nogood has children first and second; first has a child grandchild.
struct DbuctPnsPathTrimmerTest : public ::testing::Test {
    DbuctPnsPathTrimmerTest() {
        ON_CALL(find_first_child, find_first_child(_)).WillByDefault(Return(nullptr));
        ON_CALL(find_next_sibling, find_next_sibling(_)).WillByDefault(Return(nullptr));
    }

    void allow_every_call() {
        EXPECT_CALL(find_first_child, find_first_child(_)).Times(AnyNumber());
        EXPECT_CALL(erase_goal_choice, erase_goal_choice(_)).Times(AnyNumber());
        EXPECT_CALL(erase_nogood, erase_nogood(_)).Times(AnyNumber());
        EXPECT_CALL(erase_tree_node, erase_tree_node(_)).Times(AnyNumber());
        EXPECT_CALL(erase_path, erase_path(_)).Times(AnyNumber());
    }

    void link_tree() {
        ON_CALL(find_first_child, find_first_child(&nogood)).WillByDefault(Return(&first));
        ON_CALL(find_next_sibling, find_next_sibling(&first)).WillByDefault(Return(&second));
        ON_CALL(find_first_child, find_first_child(&first)).WillByDefault(Return(&grandchild));
    }

    pns_path nogood{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path first{.parent = &nogood, .resolution = nullptr, .depth = 2};
    pns_path second{.parent = &nogood, .resolution = nullptr, .depth = 2};
    pns_path grandchild{.parent = &first, .resolution = nullptr, .depth = 3};

    NiceMock<MockFindFirstChild> find_first_child;
    NiceMock<MockFindNextSibling> find_next_sibling;
    NiceMock<MockEraseGoalChoice> erase_goal_choice;
    NiceMock<MockEraseNogood> erase_nogood;
    NiceMock<MockEraseTreeNode> erase_tree_node;
    NiceMock<MockErasePath> erase_path;
    NiceMock<MockDetachChildren> detach_children;
    dbuct_pns_path_trimmer<NiceMock<MockFindFirstChild>, NiceMock<MockFindNextSibling>,
                           NiceMock<MockEraseGoalChoice>, NiceMock<MockEraseNogood>, NiceMock<MockEraseTreeNode>,
                           NiceMock<MockErasePath>, NiceMock<MockDetachChildren>>
        trimmer{find_first_child, find_next_sibling, erase_goal_choice, erase_nogood, erase_tree_node, erase_path,
                detach_children};
};

}

TEST_F(DbuctPnsPathTrimmerTest, ANogoodWithNoChildrenErasesNothingAndIsDetached) {
    EXPECT_CALL(erase_path, erase_path(_)).Times(0);
    EXPECT_CALL(detach_children, detach_children(&nogood));
    EXPECT_EQ(trimmer.trim_paths_below(&nogood), 0u);
}

TEST_F(DbuctPnsPathTrimmerTest, EveryNodeStrictlyBelowTheNogoodIsErasedOnce) {
    link_tree();
    EXPECT_CALL(erase_path, erase_path(&first));
    EXPECT_CALL(erase_path, erase_path(&second));
    EXPECT_CALL(erase_path, erase_path(&grandchild));
    EXPECT_CALL(erase_path, erase_path(&nogood)).Times(0);
    EXPECT_EQ(trimmer.trim_paths_below(&nogood), 3u);
}

TEST_F(DbuctPnsPathTrimmerTest, TheNogoodKeepsWhatIsKeptForItAndLosesItsChildren) {
    link_tree();
    allow_every_call();
    EXPECT_CALL(erase_goal_choice, erase_goal_choice(&nogood)).Times(0);
    EXPECT_CALL(erase_nogood, erase_nogood(&nogood)).Times(0);
    EXPECT_CALL(erase_tree_node, erase_tree_node(&nogood)).Times(0);
    EXPECT_CALL(detach_children, detach_children(&nogood));
    trimmer.trim_paths_below(&nogood);
}

TEST_F(DbuctPnsPathTrimmerTest, AnErasedNodesChoiceNogoodAndTreeNodeGoBeforeTheNodeItself) {
    ON_CALL(find_first_child, find_first_child(&nogood)).WillByDefault(Return(&first));
    InSequence order;
    EXPECT_CALL(erase_goal_choice, erase_goal_choice(&first));
    EXPECT_CALL(erase_nogood, erase_nogood(&first));
    EXPECT_CALL(erase_tree_node, erase_tree_node(&first));
    EXPECT_CALL(erase_path, erase_path(&first));
    EXPECT_CALL(detach_children, detach_children(&nogood));
    trimmer.trim_paths_below(&nogood);
}

TEST_F(DbuctPnsPathTrimmerTest, ANodesChildrenAreReadBeforeItIsErased) {
    link_tree();
    allow_every_call();
    InSequence order;
    EXPECT_CALL(find_first_child, find_first_child(&first)).WillOnce(Return(&grandchild));
    EXPECT_CALL(erase_path, erase_path(&first));
    trimmer.trim_paths_below(&nogood);
}
