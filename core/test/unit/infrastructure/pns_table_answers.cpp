#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_table_answers.hpp"
#include "value_objects/expr.hpp"

using ::testing::ElementsAre;
using ::testing::IsEmpty;

namespace {

struct PnsTableAnswersTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    pns_table_answers answers;
};

}

TEST_F(PnsTableAnswersTest, ATableWithoutAnswersIsEmpty) {
    EXPECT_THAT(answers.get_answers(&call), IsEmpty());
}

TEST_F(PnsTableAnswersTest, AnswersAreListedOldestFirst) {
    answers.insert_answer(&call, 7);
    answers.insert_answer(&call, 3);
    EXPECT_THAT(answers.get_answers(&call), ElementsAre(7, 3));
}

TEST_F(PnsTableAnswersTest, TablesDoNotShareAnswers) {
    answers.insert_answer(&call, 7);
    EXPECT_THAT(answers.get_answers(&other_call), IsEmpty());
}
