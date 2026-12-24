#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/coroutine.hpp"
#include "infrastructure/pns_nogood_filter.hpp"
#include "value_objects/pns_nogood_child.hpp"

using ::testing::InSequence;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockFindNogoodChildren {
    MOCK_METHOD((coroutine<pns_nogood_child, void>), find_nogood_children, (const goal_lineage*));
};

struct MockRemoveHead {
    MOCK_METHOD(void, remove_head, (const resolution_lineage*));
};

struct MockDeactivateCandidate {
    MOCK_METHOD(void, deactivate, (const resolution_lineage*));
};

struct MockAddNogoodElimination {
    MOCK_METHOD(void, add_nogood_elimination, (const goal_lineage*, const pns_path*));
};

coroutine<pns_nogood_child, void> no_nogood_children() {
    co_return;
}

coroutine<pns_nogood_child, void> two_nogood_children(pns_nogood_child first, pns_nogood_child second) {
    co_yield first;
    co_yield second;
}

struct PnsNogoodFilterTest : public ::testing::Test {
    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage option_0{.parent = &goal, .idx = 0};
    resolution_lineage option_2{.parent = &goal, .idx = 2};
    pns_path current{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path child_0{.parent = &current, .resolution = &option_0, .depth = 2};
    pns_path child_2{.parent = &current, .resolution = &option_2, .depth = 2};

    StrictMock<MockFindNogoodChildren> finder;
    StrictMock<MockRemoveHead> heads;
    StrictMock<MockDeactivateCandidate> deactivator;
    StrictMock<MockAddNogoodElimination> eliminations;
    pns_nogood_filter<StrictMock<MockFindNogoodChildren>, StrictMock<MockRemoveHead>,
                      StrictMock<MockDeactivateCandidate>, StrictMock<MockAddNogoodElimination>>
        filter{finder, heads, deactivator, eliminations};
};

}

TEST_F(PnsNogoodFilterTest, EachYieldedChildIsEliminatedAndItsNogoodRecordedBeforeTheNext) {
    EXPECT_CALL(finder, find_nogood_children(&goal))
        .WillOnce(Return(two_nogood_children({.resolution = &option_0, .node = &child_0},
                                             {.resolution = &option_2, .node = &child_2})));
    InSequence sequence;
    EXPECT_CALL(heads, remove_head(&option_0));
    EXPECT_CALL(deactivator, deactivate(&option_0));
    EXPECT_CALL(eliminations, add_nogood_elimination(&goal, &child_0));
    EXPECT_CALL(heads, remove_head(&option_2));
    EXPECT_CALL(deactivator, deactivate(&option_2));
    EXPECT_CALL(eliminations, add_nogood_elimination(&goal, &child_2));
    filter.filter_nogoods(&goal);
}

TEST_F(PnsNogoodFilterTest, NoYieldedChildEliminatesNothing) {
    EXPECT_CALL(finder, find_nogood_children(&goal)).WillOnce(Return(no_nogood_children()));
    filter.filter_nogoods(&goal);
}
