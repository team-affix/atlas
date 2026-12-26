#ifndef ERASABLE_VALUE_TABLE_HPP
#define ERASABLE_VALUE_TABLE_HPP

#include <unordered_map>
#include "value_objects/mcts_tree_node_id.hpp"

// Holds each MCTS tree node's value like monte_carlo::value_table, and also lets a node's value be erased. A node
// never valued, or erased, has value 0.
struct erasable_value_table {
    erasable_value_table();
    double get_value(const mcts_tree_node_id& node) const;
    void set_value(const mcts_tree_node_id& node, double value);
    void erase_value(mcts_tree_node_id node);

private:
    std::unordered_map<mcts_tree_node_id, double> values_;
};

#endif
