// import_guides_from_file: end-to-end file → guides. Names are shared with the database read before it.

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <stdexcept>
#include "parser_fixture.hpp"
#include "infrastructure/guide_store.hpp"
#include "parser/hpp/import_guides_from_file.hpp"

using ::testing::ElementsAre;

namespace {

struct ImportGuidesFromFileTest : ParserCoreFixture {
    void import(const char* path) {
        import_guides_from_file(path, *pool, *pool, imported, functor_map, next_functor_id);
    }

    guide_store imported;
};

}

TEST_F(ImportGuidesFromFileTest, FilesAddUpInTheOrderTheyAreRead) {
    functor_map = {{"add", 10}, {"suc", 11}, {"mul", 12}};
    next_functor_id = 13;
    import("parser/fixtures/first.guide");
    import("parser/fixtures/second.guide");

    const expr* x = pool->make_var(0);
    const expr* y = pool->make_var(1);
    const expr* z = pool->make_var(2);
    const expr* add_suc = pool->make_functor(10, {pool->make_functor(11, {x}), y, z});
    const expr* add_with = pool->make_functor(10, {x, y, pool->make_var(3)});
    const expr* mul = pool->make_functor(12, {x, y, z});
    EXPECT_THAT(imported.list_guides(),
                ElementsAre(guide{.goal = add_suc, .companions = {add_with}, .guard = {}, .var_count = 4},
                            guide{.goal = mul, .companions = {}, .guard = {}, .var_count = 3}));
    EXPECT_EQ(next_functor_id, 13) << "no new functors were read";
}

TEST_F(ImportGuidesFromFileTest, AMissingFileThrows) {
    EXPECT_THROW(import("parser/fixtures/missing.guide"), std::runtime_error);
}

TEST_F(ImportGuidesFromFileTest, ARuleIsNotAGuide) {
    EXPECT_THROW(import("parser/fixtures/rules.chc"), std::runtime_error);
}
