#include <map>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <gtest/gtest.h>
#include "infrastructure/tabled_functor_finder.hpp"

namespace {

struct TabledFunctorFinderTest : public ::testing::Test {
    std::map<std::string, uint32_t> functor_ids{{"path", 2}, {"edge", 3}};
    tabled_functor_finder finder;
};

}

TEST_F(TabledFunctorFinderTest, NothingIsTabledUnlessAskedFor) {
    EXPECT_TRUE(finder.find_tabled_functors({}, false, functor_ids).empty());
}

TEST_F(TabledFunctorFinderTest, NamedFunctorsAreTabled) {
    EXPECT_EQ(finder.find_tabled_functors({"path"}, false, functor_ids), (std::unordered_set<uint32_t>{2}));
}

TEST_F(TabledFunctorFinderTest, TablingAllTablesEveryFunctorOfTheProgram) {
    EXPECT_EQ(finder.find_tabled_functors({}, true, functor_ids), (std::unordered_set<uint32_t>{2, 3}));
}

TEST_F(TabledFunctorFinderTest, ANameTheProgramDoesNotUseThrows) {
    EXPECT_THROW(finder.find_tabled_functors({"pth"}, false, functor_ids), std::runtime_error);
}
