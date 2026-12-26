#include "infrastructure/dbuct_pns_turn_tree_nodes.hpp"

dbuct_pns_turn_tree_nodes::dbuct_pns_turn_tree_nodes()
    : tree_nodes_() {}

void dbuct_pns_turn_tree_nodes::record_tree_node(const pns_path* turn, mcts_tree_node_id tree_node) {
    DEBUG_ASSERT(turn != nullptr);
    const auto [it, inserted] = tree_nodes_.insert({turn, tree_node});
    DEBUG_ASSERT(inserted || it->second == tree_node);
}

const mcts_tree_node_id* dbuct_pns_turn_tree_nodes::find_tree_node(const pns_path* turn) const {
    const auto it = tree_nodes_.find(turn);
    if (it == tree_nodes_.end())
        return nullptr;
    return &it->second;
}

void dbuct_pns_turn_tree_nodes::erase_tree_node(const pns_path* turn) {
    tree_nodes_.erase(turn);
}
