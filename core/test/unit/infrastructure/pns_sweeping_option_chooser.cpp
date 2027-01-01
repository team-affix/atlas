#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_sweeping_option_chooser.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

using ::testing::ElementsAre;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

namespace {

struct MockGetCurrentPath {
    MOCK_METHOD(const pns_path*, current, (), (const));
};

struct MockGetVisitCount {
    MOCK_METHOD(size_t, get_visit_count, (const pns_path*), (const));
};

struct MockAddVisit {
    MOCK_METHOD(void, add_visit, (const pns_path*));
};

struct MockChooseOption {
    MOCK_METHOD(const resolution_lineage*, choose_option, (const std::vector<const resolution_lineage*>&));
};

struct PnsSweepingOptionChooserTest : public ::testing::Test {
    PnsSweepingOptionChooserTest() {
        ON_CALL(cursor, current()).WillByDefault(Return(&node));
    }

    goal_lineage root_goal{.parent = nullptr, .idx = 0};
    resolution_lineage task{.parent = &root_goal, .idx = 9};
    goal_lineage task_goal{.parent = &task, .idx = 0};
    resolution_lineage step{.parent = &task_goal, .idx = 1};
    goal_lineage goal{.parent = &step, .idx = 0};
    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};
    resolution_lineage option_0{.parent = &goal, .idx = 0};
    resolution_lineage option_1{.parent = &goal, .idx = 1};
    resolution_lineage option_2{.parent = &goal, .idx = 2};
    std::vector<const resolution_lineage*> options{&option_0, &option_1, &option_2};

    NiceMock<MockGetCurrentPath> cursor;
    NiceMock<MockGetVisitCount> visits;
    StrictMock<MockAddVisit> counter;
    StrictMock<MockChooseOption> chooser;
    pns_sweeping_option_chooser<NiceMock<MockGetCurrentPath>, NiceMock<MockGetVisitCount>,
                                StrictMock<MockAddVisit>, StrictMock<MockChooseOption>>
        sut{cursor, visits, counter, chooser};
};

}

TEST_F(PnsSweepingOptionChooserTest, AnEvenVisitIsCountedAndOffersEveryOption) {
    ON_CALL(visits, get_visit_count(&node)).WillByDefault(Return(6));
    EXPECT_CALL(counter, add_visit(&node));
    EXPECT_CALL(chooser, choose_option(options)).WillOnce(Return(&option_2));
    EXPECT_EQ(sut.choose_option(options), &option_2);
}

TEST_F(PnsSweepingOptionChooserTest, OddVisitsSweepFromTheOldestOptionInEverLongerSweeps) {
    const std::vector<const resolution_lineage*> swept{&option_0, &option_0, &option_1, &option_0, &option_1, &option_2,
                                                       &option_0, &option_1, &option_2, &option_0};
    for (size_t sweep_visit = 0; sweep_visit < swept.size(); ++sweep_visit) {
        EXPECT_CALL(visits, get_visit_count(&node)).WillOnce(Return(2 * sweep_visit + 1));
        EXPECT_CALL(counter, add_visit(&node));
        EXPECT_CALL(chooser, choose_option(ElementsAre(swept[sweep_visit]))).WillOnce(Return(swept[sweep_visit]));
        EXPECT_EQ(sut.choose_option(options), swept[sweep_visit]);
    }
}
