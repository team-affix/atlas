#ifndef DBUCT_PNS_TURN_TREE_NODES_HPP
#define DBUCT_PNS_TURN_TREE_NODES_HPP

#include <unordered_map>
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Remembers the DBUCT tree node each turn's path node was reached at. A turn taken during a rollout reaches no tree
// node and records none. Erasing a path that holds no tree node does nothing.
struct dbuct_pns_turn_tree_nodes {
    dbuct_pns_turn_tree_nodes();
    void record_tree_node(const pns_path* turn, mcts_tree_node_id tree_node);
    const mcts_tree_node_id* find_tree_node(const pns_path* turn) const;
    void erase_tree_node(const pns_path* turn);

private:
    using map_t = std::unordered_map<const pns_path*, mcts_tree_node_id>;

    map_t tree_nodes_;
};

#endif
