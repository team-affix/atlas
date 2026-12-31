// import_functions_from_file: end-to-end file → function lines. Names are shared with the database read before it.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdexcept>
#include "parser_fixture.hpp"
#include "infrastructure/function_store.hpp"
#include "parser/hpp/import_functions_from_file.hpp"

using ::testing::ElementsAre;

namespace {

struct ImportFunctionsFromFileTest : ParserCoreFixture {
    void import(const char* path) {
        import_functions_from_file(path, *pool, *pool, imported, functor_map, next_functor_id);
    }

    function_store imported;
};

}

TEST_F(ImportFunctionsFromFileTest, FilesAddUpInTheOrderTheyAreRead) {
    functor_map = {{"zero", 10}, {"suc", 11}};
    next_functor_id = 12;
    import("parser/fixtures/first.fn");
    import("parser/fixtures/second.fn");

    const uint32_t less = functor_map.at("less");
    const uint32_t known = functor_map.at("known");
    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    const expr* zero = pool->make_functor(10, {});
    const expr* below = pool->make_functor(less, {zero, pool->make_functor(11, {x})});
    const expr* step = pool->make_functor(less, {pool->make_functor(11, {x}), pool->make_functor(11, {y})});
    const expr* is_variable = pool->make_functor(k_is_variable_functor_id, {x});
    const expr* yes = pool->make_functor(functor_map.at("yes"), {});
    const expr* r = pool->make_var(2);
    const expr* smaller = pool->make_functor(less, {x, y});
    EXPECT_THAT(imported.list_cases(less, 2),
                ElementsAre(function_case{.head = below, .guard = {}, .steps = {}, .result = yes, .var_count = 1},
                            function_case{.head = step, .guard = {},
                                          .steps = {pool->make_functor(k_call_functor_id, {r, smaller})},
                                          .result = r, .var_count = 3},
                            function_case{.head = pool->make_functor(less, {x, y}), .guard = {}, .steps = {},
                                          .result = pool->make_functor(functor_map.at("no"), {}), .var_count = 2}))
        << "the case of the second file comes after those of the first";
    EXPECT_THAT(imported.list_cases(known, 1),
                ElementsAre(function_case{.head = pool->make_functor(known, {x}),
                                          .guard = {pool->make_functor(k_not_functor_id, {is_variable})},
                                          .steps = {}, .result = yes, .var_count = 1}));
    EXPECT_EQ(next_functor_id, 16) << "less, yes, known and no are the only new functors";
}

TEST_F(ImportFunctionsFromFileTest, AMissingFileThrows) {
    EXPECT_THROW(import("parser/fixtures/missing.fn"), std::runtime_error);
}

TEST_F(ImportFunctionsFromFileTest, ARuleIsNotAFunction) {
    EXPECT_THROW(import("parser/fixtures/rules.chc"), std::runtime_error);
}
