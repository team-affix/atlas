#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_current_nogood_finder.hpp"
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_table_read.hpp"

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

namespace {

struct MockFindNogood {
    MOCK_METHOD(const pns_conflict_set*, find_nogood, (const pns_path*), (const));
};

struct MockGetTableReads {
    MOCK_METHOD(const std::vector<pns_table_read>&, get_table_reads, (const pns_path*), (const));
};

struct MockGetAnswers {
    MOCK_METHOD(const std::vector<rule_id>&, get_answers, (const expr*), (const));
};

struct PnsCurrentNogoodFinderTest : public ::testing::Test {
    PnsCurrentNogoodFinderTest() {
        ON_CALL(store, find_nogood(&node)).WillByDefault(Return(&reasons));
        ON_CALL(nogood_reads, get_table_reads(&node)).WillByDefault(ReturnRef(node_reads));
        ON_CALL(answers, get_answers(&call)).WillByDefault(ReturnRef(one));
        ON_CALL(answers, get_answers(&other_call)).WillByDefault(ReturnRef(none));
    }

    pns_path node{.parent = nullptr, .resolution = nullptr, .depth = 1};
    pns_path other_node{.parent = &node, .resolution = nullptr, .depth = 2};

    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    std::vector<pns_table_read> node_reads{{.call = &call, .answer_count = 1}, {.call = &other_call, .answer_count = 0}};
    std::vector<pns_table_read> no_reads;
    pns_conflict_set reasons;
    std::vector<rule_id> none;
    std::vector<rule_id> one{5};

    NiceMock<MockFindNogood> store;
    NiceMock<MockGetTableReads> nogood_reads;
    NiceMock<MockGetAnswers> answers;
    pns_current_nogood_finder<NiceMock<MockFindNogood>, NiceMock<MockGetTableReads>, NiceMock<MockGetAnswers>>
        sut{store, nogood_reads, answers};
};

}

TEST_F(PnsCurrentNogoodFinderTest, APathThatIsNoNogoodIsNotFound) {
    EXPECT_EQ(sut.find_nogood(&other_node), nullptr);
}

TEST_F(PnsCurrentNogoodFinderTest, ANogoodStandsWhileItsTablesHaveNotGrown) {
    EXPECT_EQ(sut.find_nogood(&node), &reasons);
}

TEST_F(PnsCurrentNogoodFinderTest, ANogoodIsPassedOverOnceAnyOfItsTablesHasGrown) {
    ON_CALL(answers, get_answers(&other_call)).WillByDefault(ReturnRef(one));
    EXPECT_EQ(sut.find_nogood(&node), nullptr);
}

TEST_F(PnsCurrentNogoodFinderTest, ANogoodThatRestsOnNoTableAlwaysStands) {
    ON_CALL(nogood_reads, get_table_reads(&node)).WillByDefault(ReturnRef(no_reads));
    EXPECT_EQ(sut.find_nogood(&node), &reasons);
}
