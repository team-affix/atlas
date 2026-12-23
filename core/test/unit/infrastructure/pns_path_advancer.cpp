#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_path_advancer.hpp"

using ::testing::_;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockFindPath {
    MOCK_METHOD(const pns_path*, find_path, (const pns_path*, const resolution_lineage*), (const));
};

struct MockInternPath {
    MOCK_METHOD(const pns_path*, intern_path, (const pns_path*, const resolution_lineage*));
};

struct MockSpendBudget {
    MOCK_METHOD(void, spend, ());
};

struct MockMoveToPath {
    MOCK_METHOD(void, move_to, (const pns_path*));
};

struct PnsPathAdvancerTest : public ::testing::Test {
    PnsPathAdvancerTest() {
        ON_CALL(cursor, current()).WillByDefault(Return(&current));
    }
    resolution_lineage step{.parent = nullptr, .idx = 2};
    pns_path current{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path child{.parent = &current, .resolution = &step, .depth = 2};
    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockFindPath> paths;
    StrictMock<MockInternPath> pool;
    StrictMock<MockSpendBudget> budget;
    StrictMock<MockMoveToPath> mover;
    pns_path_advancer<NiceMock<MockGetCurrentPath>, NiceMock<MockFindPath>, StrictMock<MockInternPath>,
                      StrictMock<MockSpendBudget>, StrictMock<MockMoveToPath>>
        advancer{cursor, paths, pool, budget, mover};
};

}

TEST_F(PnsPathAdvancerTest, AKnownChildPathIsMovedToWithoutCharge) {
    ON_CALL(paths, find_path(&current, &step)).WillByDefault(Return(&child));
    EXPECT_CALL(mover, move_to(&child));
    EXPECT_EQ(advancer.advance(&step), &child);
}

TEST_F(PnsPathAdvancerTest, ANewChildPathIsInternedChargedAndMovedTo) {
    ON_CALL(paths, find_path(&current, &step)).WillByDefault(Return(nullptr));
    InSequence order;
    EXPECT_CALL(pool, intern_path(&current, &step)).WillOnce(Return(&child));
    EXPECT_CALL(budget, spend());
    EXPECT_CALL(mover, move_to(&child));
    EXPECT_EQ(advancer.advance(&step), &child);
}
