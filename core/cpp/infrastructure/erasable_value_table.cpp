#include "infrastructure/erasable_value_table.hpp"

erasable_value_table::erasable_value_table()
    : values_() {}

double erasable_value_table::get_value(const mcts_tree_node_id& node) const {
    const auto it = values_.find(node);
    if (it == values_.end())
        return 0;
    return it->second;
}

void erasable_value_table::set_value(const mcts_tree_node_id& node, double value) {
    values_[node] = value;
}

void erasable_value_table::erase_value(mcts_tree_node_id node) {
    values_.erase(node);
}
