#include "infrastructure/trimmable_tree_walker.hpp"

trimmable_tree_walker::trimmable_tree_walker()
    : edges_()
    , next_id_(0)
    , no_children_() {}

mcts_tree_node_id trimmable_tree_walker::walk(mcts_tree_node_id node, const mcts_choice& choice) {
    map_t& children = edges_[node];
    const auto it = children.find(choice);
    if (it != children.end())
        return it->second;
    const mcts_tree_node_id child = ++next_id_;
    children.emplace(choice, child);
    return child;
}

const std::unordered_map<mcts_choice, mcts_tree_node_id, mcts_choice_hash>& trimmable_tree_walker::list_children(
    mcts_tree_node_id node) const {
    const auto it = edges_.find(node);
    if (it == edges_.end())
        return no_children_;
    return it->second;
}

void trimmable_tree_walker::erase_children(mcts_tree_node_id node) {
    edges_.erase(node);
}
