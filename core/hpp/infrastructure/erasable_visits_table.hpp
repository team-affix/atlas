#ifndef ERASABLE_VISITS_TABLE_HPP
#define ERASABLE_VISITS_TABLE_HPP

#include <cstddef>
#include <unordered_map>
#include "value_objects/mcts_tree_node_id.hpp"

// Counts each MCTS tree node's visits like monte_carlo::visits_table, and also lets a node's count be erased. A node
// never visited, or erased, has 0 visits.
struct erasable_visits_table {
    erasable_visits_table();
    size_t get_visits(const mcts_tree_node_id& node) const;
    void set_visits(const mcts_tree_node_id& node, size_t visits);
    void erase_visits(mcts_tree_node_id node);

private:
    std::unordered_map<mcts_tree_node_id, size_t> visits_;
};

#endif
