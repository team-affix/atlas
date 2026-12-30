#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "infrastructure/pns_known_answers.hpp"
#include "value_objects/expr.hpp"

namespace {

struct PnsKnownAnswersTest : public ::testing::Test {
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    expr answer{expr::functor{.id = 3, .args = {}}};
    pns_known_answers known;
};

}

TEST_F(PnsKnownAnswersTest, AnAnswerIsUnknownUntilInserted) {
    EXPECT_FALSE(known.is_known_answer(&call, &answer));
    known.insert_known_answer(&call, &answer);
    EXPECT_TRUE(known.is_known_answer(&call, &answer));
}

TEST_F(PnsKnownAnswersTest, AnAnswerIsKnownToItsOwnTableOnly) {
    known.insert_known_answer(&call, &answer);
    EXPECT_FALSE(known.is_known_answer(&other_call, &answer));
}
