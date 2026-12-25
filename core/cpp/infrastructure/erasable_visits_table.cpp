#include "infrastructure/erasable_visits_table.hpp"

erasable_visits_table::erasable_visits_table()
    : visits_() {}

size_t erasable_visits_table::get_visits(const mcts_tree_node_id& node) const {
    const auto it = visits_.find(node);
    if (it == visits_.end())
        return 0;
    return it->second;
}

void erasable_visits_table::set_visits(const mcts_tree_node_id& node, size_t visits) {
    visits_[node] = visits;
}

void erasable_visits_table::erase_visits(mcts_tree_node_id node) {
    visits_.erase(node);
}
