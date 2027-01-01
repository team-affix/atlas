// Integration: when the query is complete, over the real lineage and path pools, table stores and nogood stores.

#include <gtest/gtest.h>
#include "infrastructure/initial_goal_exprs.hpp"
#include "infrastructure/pns_current_nogood_finder.hpp"
#include "infrastructure/pns_lineage_pool.hpp"
#include "infrastructure/pns_nogood_table_reads.hpp"
#include "infrastructure/pns_path_pool.hpp"
#include "infrastructure/pns_query_completion_detector.hpp"
#include "infrastructure/pns_replaceable_nogood_store.hpp"
#include "infrastructure/pns_table_answers.hpp"
#include "infrastructure/pns_table_tasks.hpp"

namespace {

struct PnsQueryCompletionIntegrationTest : public ::testing::Test {
    static constexpr rule_id k_query = 20;
    static constexpr rule_id k_task = 21;
    static constexpr rule_id k_other_task = 22;

    using current_t = pns_current_nogood_finder<pns_replaceable_nogood_store, pns_nogood_table_reads,
                                                pns_table_answers>;

    PnsQueryCompletionIntegrationTest() {
        root_goals.push(&root);
        tasks.insert_task(&root, k_query);
        tasks.insert_task(&call, k_task);
        tasks.insert_task(&other_call, k_other_task);
        root_goal = lineages.make_goal_lineage(nullptr, 0);
    }

    // Records that a task failed after reading the given tables as they are now.
    void fail(rule_id task, const std::vector<const expr*>& calls) {
        const resolution_lineage* lineage = lineages.make_resolution_lineage(root_goal, task);
        const pns_path* node = paths.intern_path(nullptr, lineage);
        std::vector<pns_table_read> reads;
        for (const expr* read : calls)
            reads.push_back(pns_table_read{.call = read, .answer_count = answers.get_answers(read).size()});
        store.insert_nogood(node, pns_conflict_set::of({node}));
        nogood_reads.set_table_reads(node, reads);
    }

    expr root{expr::functor{.id = 0, .args = {}}};
    expr call{expr::functor{.id = 1, .args = {}}};
    expr other_call{expr::functor{.id = 2, .args = {}}};
    initial_goal_exprs root_goals;
    pns_table_tasks tasks;
    pns_lineage_pool lineages;
    pns_path_pool paths;
    pns_replaceable_nogood_store store;
    pns_nogood_table_reads nogood_reads;
    pns_table_answers answers;
    current_t current{store, nogood_reads, answers};
    pns_query_completion_detector<pns_table_tasks, pns_lineage_pool, pns_path_pool, current_t, pns_nogood_table_reads,
                                  initial_goal_exprs>
        detector{tasks, lineages, paths, current, nogood_reads, root_goals};
    const goal_lineage* root_goal;
};

}

TEST_F(PnsQueryCompletionIntegrationTest, TheQueryWaitsUntilEveryTableItRestsOnHasFailed) {
    EXPECT_FALSE(detector.is_complete(root_goal));
    fail(k_query, {&call});
    EXPECT_FALSE(detector.is_complete(root_goal));
    fail(k_task, {});
    EXPECT_TRUE(detector.is_complete(root_goal));
}

TEST_F(PnsQueryCompletionIntegrationTest, TablesThatReadEachOtherCompleteTogether) {
    fail(k_query, {&call});
    fail(k_task, {&call, &other_call});
    EXPECT_FALSE(detector.is_complete(root_goal));
    fail(k_other_task, {&call});
    EXPECT_TRUE(detector.is_complete(root_goal));
}

TEST_F(PnsQueryCompletionIntegrationTest, ANewAnswerAnywhereInTheSetReopensTheQuery) {
    fail(k_query, {&call});
    fail(k_task, {&other_call});
    fail(k_other_task, {&call});
    ASSERT_TRUE(detector.is_complete(root_goal));
    answers.insert_answer(&other_call, 30);
    EXPECT_FALSE(detector.is_complete(root_goal));
    fail(k_task, {&other_call});
    EXPECT_TRUE(detector.is_complete(root_goal));
}

TEST_F(PnsQueryCompletionIntegrationTest, AnOpenTableTheQueryDoesNotRestOnDoesNotHoldItUp) {
    fail(k_query, {});
    EXPECT_TRUE(detector.is_complete(root_goal));
}
