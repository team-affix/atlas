#include <gtest/gtest.h>
#include "infrastructure/pns_path_cursor.hpp"

namespace {

struct PnsPathCursorTest : public ::testing::Test {
    pns_path root_child{.parent = nullptr, .resolution = nullptr};
    pns_path grandchild{.parent = &root_child, .resolution = nullptr};
    pns_path_cursor cursor{};
};

}

TEST_F(PnsPathCursorTest, ACursorStartsAtTheRoot) {
    EXPECT_EQ(cursor.current(), nullptr);
}

TEST_F(PnsPathCursorTest, MovingSetsTheCurrentNode) {
    cursor.move_to(&root_child);
    EXPECT_EQ(cursor.current(), &root_child);
}

TEST_F(PnsPathCursorTest, PoppingAFrameReturnsToWhereItWasPushed) {
    cursor.move_to(&root_child);
    cursor.push_frame();
    cursor.move_to(&grandchild);
    cursor.pop_frame();
    EXPECT_EQ(cursor.current(), &root_child);
}

TEST_F(PnsPathCursorTest, NestedFramesPopInReverse) {
    cursor.push_frame();
    cursor.move_to(&root_child);
    cursor.push_frame();
    cursor.move_to(&grandchild);
    cursor.pop_frame();
    EXPECT_EQ(cursor.current(), &root_child);
    cursor.pop_frame();
    EXPECT_EQ(cursor.current(), nullptr);
}

TEST_F(PnsPathCursorTest, PoppingWithoutAPushedFrameBreaksTheInvariant) {
    EXPECT_THROW(cursor.pop_frame(), std::logic_error);
}
