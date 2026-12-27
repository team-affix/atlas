#ifndef PAGED_MCTS_TREE_RECORD_HPP
#define PAGED_MCTS_TREE_RECORD_HPP

#include <compare>
#include <cstddef>
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_tree_node_id.hpp"

// Everything kept for one MCTS tree node in paged storage: its visits and value, its first child and next sibling
// (0 when there is none), and the choice that leads to it from its parent.
struct paged_mcts_tree_record {
    size_t visits;
    double value;
    mcts_tree_node_id first_child;
    mcts_tree_node_id next_sibling;
    mcts_choice choice;
    auto operator<=>(const paged_mcts_tree_record&) const = default;
};

#endif
