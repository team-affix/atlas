#include <stdexcept>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_failed_alternatives_finder.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

namespace {

struct MockFindTurn {
    MOCK_METHOD(const pns_turn_record*, find_turn, (const pns_path*), (const));
};

struct MockFindPath {
    MOCK_METHOD(const pns_path*, find_path, (const pns_path*, const resolution_lineage*), (const));
};

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

// `decision` took option a at its turn below `earlier`; b and c were its other options.
struct PnsFailedAlternativesFinderTest : public ::testing::Test {
    PnsFailedAlternativesFinderTest() {
        ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(&turn));
        ON_CALL(paths, find_path(_, _)).WillByDefault(Return(nullptr));
        ON_CALL(paths, find_path(&earlier, &option_b)).WillByDefault(Return(&alternative_b));
        ON_CALL(paths, find_path(&earlier, &option_c)).WillByDefault(Return(&alternative_c));
        ON_CALL(nogoods, find_nogood(_)).WillByDefault(Return(nullptr));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage option_a{.parent = &goal, .idx = 0};
    resolution_lineage option_b{.parent = &goal, .idx = 1};
    resolution_lineage option_c{.parent = &goal, .idx = 2};
    pns_path root_decision{.parent = nullptr, .resolution = nullptr};
    pns_path earlier{.parent = &root_decision, .resolution = nullptr};
    pns_path decision{.parent = &earlier, .resolution = &option_a};
    pns_path alternative_b{.parent = &earlier, .resolution = &option_b};
    pns_path alternative_c{.parent = &earlier, .resolution = &option_c};
    pns_turn_record turn{.options = {&option_a, &option_b, &option_c}, .turn_count = 2, .decision_count = 2};
    pns_conflict_set b_failed = pns_conflict_set::of({&alternative_b, &root_decision});
    pns_conflict_set c_failed = pns_conflict_set::of({&alternative_c, &earlier});

    NiceMock<MockFindTurn> turns;
    NiceMock<MockFindPath> paths;
    NiceMock<MockFindNogood> nogoods;
    pns_failed_alternatives_finder<NiceMock<MockFindTurn>, NiceMock<MockFindPath>, NiceMock<MockFindNogood>>
        finder{turns, paths, nogoods};
};

}

TEST_F(PnsFailedAlternativesFinderTest, WhenEveryOtherOptionFailedTheirSetsAreMergedLessTheirOwnNodes) {
    ON_CALL(nogoods, find_nogood(&alternative_b)).WillByDefault(Return(&b_failed));
    ON_CALL(nogoods, find_nogood(&alternative_c)).WillByDefault(Return(&c_failed));
    const std::optional<pns_conflict_set> merged = finder.find_failed_alternatives(&decision);
    ASSERT_TRUE(merged.has_value());
    EXPECT_EQ(merged.value().decisions, pns_conflict_set::of({&root_decision, &earlier}).decisions);
}

TEST_F(PnsFailedAlternativesFinderTest, AnOptionThatIsNoNogoodIsStillOpen) {
    ON_CALL(nogoods, find_nogood(&alternative_b)).WillByDefault(Return(&b_failed));
    EXPECT_FALSE(finder.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsFailedAlternativesFinderTest, AnOptionNeverTakenIsStillOpen) {
    ON_CALL(paths, find_path(&earlier, &option_c)).WillByDefault(Return(nullptr));
    ON_CALL(nogoods, find_nogood(&alternative_b)).WillByDefault(Return(&b_failed));
    EXPECT_FALSE(finder.find_failed_alternatives(&decision).has_value());
}

TEST_F(PnsFailedAlternativesFinderTest, ANodeThatIsNoTurnBreaksTheInvariant) {
    ON_CALL(turns, find_turn(&decision)).WillByDefault(Return(nullptr));
    EXPECT_THROW(finder.find_failed_alternatives(&decision), std::logic_error);
}
