#ifndef TRIMMABLE_TREE_WALKER_HPP
#define TRIMMABLE_TREE_WALKER_HPP

#include <cstddef>
#include <unordered_map>
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_choice_hash.hpp"
#include "value_objects/mcts_tree_node_id.hpp"

// Walks the MCTS tree like tree_walker, handing a new id to each child the first time it is walked to, and also lets
// a node's children be listed and erased. A node never walked from, or whose children were erased, lists none. A child
// walked to again after its parent's children were erased gets a new id.
struct trimmable_tree_walker {
    trimmable_tree_walker();

    mcts_tree_node_id walk(mcts_tree_node_id node, const mcts_choice& choice);
    const std::unordered_map<mcts_choice, mcts_tree_node_id, mcts_choice_hash>& list_children(
        mcts_tree_node_id node) const;
    void erase_children(mcts_tree_node_id node);

private:
    using map_t = std::unordered_map<mcts_choice, mcts_tree_node_id, mcts_choice_hash>;

    std::unordered_map<mcts_tree_node_id, map_t> edges_;
    mcts_tree_node_id next_id_;
    map_t no_children_;
};

#endif
