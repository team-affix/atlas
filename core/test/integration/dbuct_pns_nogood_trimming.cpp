#include <gtest/gtest.h>
#include "infrastructure/dbuct_pns_nogood_trim_counter.hpp"
#include "infrastructure/dbuct_pns_nogood_trimmer.hpp"
#include "infrastructure/dbuct_pns_path_erase_counter.hpp"
#include "infrastructure/dbuct_pns_path_trimmer.hpp"
#include "infrastructure/dbuct_pns_tree_trimmer.hpp"
#include "infrastructure/dbuct_pns_tree_node_erase_counter.hpp"
#include "infrastructure/dbuct_pns_trim_tally.hpp"
#include "infrastructure/dbuct_pns_turn_tree_nodes.hpp"
#include "infrastructure/erasable_value_table.hpp"
#include "infrastructure/erasable_visits_table.hpp"
#include "infrastructure/pns_erasable_goal_choice_cache.hpp"
#include "infrastructure/pns_erasable_nogood_store.hpp"
#include "infrastructure/pns_linked_path_pool.hpp"
#include "infrastructure/trimmable_tree_walker.hpp"

namespace {

using path_counter_t = dbuct_pns_path_erase_counter<pns_linked_path_pool, dbuct_pns_trim_tally>;
using tree_counter_t = dbuct_pns_tree_node_erase_counter<erasable_visits_table, dbuct_pns_trim_tally>;
using path_trimmer_t = dbuct_pns_path_trimmer<pns_linked_path_pool, pns_linked_path_pool,
                                              pns_erasable_goal_choice_cache, pns_erasable_nogood_store,
                                              dbuct_pns_turn_tree_nodes, path_counter_t, pns_linked_path_pool>;
using tree_trimmer_t = dbuct_pns_tree_trimmer<dbuct_pns_turn_tree_nodes, trimmable_tree_walker, tree_counter_t,
                                              erasable_value_table, trimmable_tree_walker>;
using nogood_trimmer_t = dbuct_pns_nogood_trimmer<path_trimmer_t, tree_trimmer_t>;
using trim_counter_t = dbuct_pns_nogood_trim_counter<nogood_trimmer_t, dbuct_pns_trim_tally>;

// Paths: root -> decision -> {nogood -> {below -> deep}, sibling}. Each turn path node reached a DBUCT tree node along
// the same choices, and each holds a goal choice, visits and a value; deep and sibling also hold nogoods.
struct DbuctPnsNogoodTrimmingIntegrationTest : public ::testing::Test {
    DbuctPnsNogoodTrimmingIntegrationTest() {
        decision = pool.intern_path(nullptr, &resolutions[0]);
        nogood = pool.intern_path(decision, &resolutions[1]);
        sibling = pool.intern_path(decision, &resolutions[2]);
        below = pool.intern_path(nogood, &resolutions[3]);
        deep = pool.intern_path(below, &resolutions[4]);
        decision_node = walker.walk(0, rule_id{0});
        nogood_node = walker.walk(decision_node, rule_id{1});
        sibling_node = walker.walk(decision_node, rule_id{2});
        below_node = walker.walk(nogood_node, rule_id{3});
        deep_node = walker.walk(below_node, rule_id{4});
        const std::pair<const pns_path*, mcts_tree_node_id> turns[] = {
            {decision, decision_node}, {nogood, nogood_node}, {sibling, sibling_node}, {below, below_node},
            {deep, deep_node}};
        for (const auto& [path, node] : turns) {
            choices.store_goal_choice(path, pns_goal_choice{.goal = &goal, .unit = false});
            tree_nodes.record_tree_node(path, node);
            visits.set_visits(node, 1);
            values.set_value(node, -1.0);
        }
        nogoods.insert_nogood(nogood, pns_conflict_set::of({decision}));
        nogoods.insert_nogood(sibling, pns_conflict_set::of({decision}));
        nogoods.insert_nogood(deep, pns_conflict_set::of({decision, below}));
    }

    goal_lineage goal{.parent = nullptr, .idx = 0};
    resolution_lineage resolutions[5] = {{.parent = &goal, .idx = 0}, {.parent = &goal, .idx = 1},
                                         {.parent = &goal, .idx = 2}, {.parent = &goal, .idx = 3},
                                         {.parent = &goal, .idx = 4}};
    pns_linked_path_pool pool{};
    pns_erasable_goal_choice_cache choices{};
    pns_erasable_nogood_store nogoods{};
    dbuct_pns_turn_tree_nodes tree_nodes{};
    trimmable_tree_walker walker{};
    erasable_visits_table visits{};
    erasable_value_table values{};
    dbuct_pns_trim_tally tally{};
    path_counter_t path_counter{pool, tally};
    tree_counter_t tree_counter{visits, tally};
    path_trimmer_t path_trimmer{pool, pool, choices, nogoods, tree_nodes, path_counter, pool};
    tree_trimmer_t tree_trimmer{tree_nodes, walker, tree_counter, values, walker};
    nogood_trimmer_t nogood_trimmer{path_trimmer, tree_trimmer};
    trim_counter_t trimmer{nogood_trimmer, tally};
    const pns_path* decision;
    const pns_path* nogood;
    const pns_path* sibling;
    const pns_path* below;
    const pns_path* deep;
    mcts_tree_node_id decision_node;
    mcts_tree_node_id nogood_node;
    mcts_tree_node_id sibling_node;
    mcts_tree_node_id below_node;
    mcts_tree_node_id deep_node;
};

}

TEST_F(DbuctPnsNogoodTrimmingIntegrationTest, EverythingBelowTheNogoodIsGoneFromEveryStore) {
    trimmer.trim_below(nogood);
    EXPECT_EQ(pool.find_path(nogood, &resolutions[3]), nullptr);
    EXPECT_EQ(pool.find_first_child(nogood), nullptr);
    EXPECT_EQ(nogoods.find_nogood(deep), nullptr);
    EXPECT_TRUE(walker.list_children(nogood_node).empty());
    EXPECT_TRUE(walker.list_children(below_node).empty());
    EXPECT_EQ(visits.get_visits(below_node), 0u);
    EXPECT_EQ(visits.get_visits(deep_node), 0u);
    EXPECT_EQ(values.get_value(deep_node), 0.0);
}

TEST_F(DbuctPnsNogoodTrimmingIntegrationTest, TheNogoodItselfAndEverythingBesideItAreKept) {
    trimmer.trim_below(nogood);
    EXPECT_EQ(pool.find_path(decision, &resolutions[1]), nogood);
    EXPECT_EQ(pool.find_path(decision, &resolutions[2]), sibling);
    ASSERT_NE(nogoods.find_nogood(nogood), nullptr);
    EXPECT_NE(nogoods.find_nogood(sibling), nullptr);
    EXPECT_NE(choices.find_goal_choice(nogood), nullptr);
    EXPECT_NE(choices.find_goal_choice(sibling), nullptr);
    ASSERT_NE(tree_nodes.find_tree_node(nogood), nullptr);
    EXPECT_EQ(*tree_nodes.find_tree_node(nogood), nogood_node);
    EXPECT_EQ(visits.get_visits(nogood_node), 1u);
    EXPECT_EQ(visits.get_visits(sibling_node), 1u);
    EXPECT_EQ(walker.list_children(decision_node).size(), 2u);
}

TEST_F(DbuctPnsNogoodTrimmingIntegrationTest, CountersInTheTrimmersSlotsTallyTheNogoodAndTheErasedNodes) {
    trimmer.trim_below(nogood);
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 1, .path_nodes = 2, .tree_nodes = 2}));
}

TEST_F(DbuctPnsNogoodTrimmingIntegrationTest, TrimmingBelowAnAncestorLaterErasesTheEarlierNogood) {
    trimmer.trim_below(nogood);
    trimmer.trim_below(decision);
    EXPECT_EQ(nogoods.find_nogood(nogood), nullptr);
    EXPECT_EQ(nogoods.find_nogood(sibling), nullptr);
    EXPECT_EQ(pool.find_path(decision, &resolutions[1]), nullptr);
    EXPECT_EQ(tally.trim_totals(), (dbuct_pns_trim_totals{.nogoods = 2, .path_nodes = 4, .tree_nodes = 4}));
}
