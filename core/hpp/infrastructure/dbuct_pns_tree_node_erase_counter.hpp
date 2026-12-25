#ifndef DBUCT_PNS_TREE_NODE_ERASE_COUNTER_HPP
#define DBUCT_PNS_TREE_NODE_ERASE_COUNTER_HPP

#include "value_objects/mcts_tree_node_id.hpp"

// Erases a DBUCT tree node's visits, then counts the node. Fills the tree trimmer's erase-visits slot, called once
// per erased tree node.
template<typename IEraseVisits, typename ICountTreeNode>
struct dbuct_pns_tree_node_erase_counter {
    dbuct_pns_tree_node_erase_counter(IEraseVisits& erase_visits, ICountTreeNode& count_tree_node);
    void erase_visits(mcts_tree_node_id node);

private:
    IEraseVisits& erase_visits_;
    ICountTreeNode& count_tree_node_;
};

#define DBUCT_PNS_TREE_NODE_ERASE_COUNTER_TEMPLATE template<typename IEraseVisits, typename ICountTreeNode>
#define DBUCT_PNS_TREE_NODE_ERASE_COUNTER          dbuct_pns_tree_node_erase_counter<IEraseVisits, ICountTreeNode>

DBUCT_PNS_TREE_NODE_ERASE_COUNTER_TEMPLATE
DBUCT_PNS_TREE_NODE_ERASE_COUNTER::dbuct_pns_tree_node_erase_counter(IEraseVisits& erase_visits,
                                                                     ICountTreeNode& count_tree_node)
    : erase_visits_(erase_visits)
    , count_tree_node_(count_tree_node) {}

DBUCT_PNS_TREE_NODE_ERASE_COUNTER_TEMPLATE
void DBUCT_PNS_TREE_NODE_ERASE_COUNTER::erase_visits(mcts_tree_node_id node) {
    erase_visits_.erase_visits(node);
    count_tree_node_.count_tree_node();
}

#undef DBUCT_PNS_TREE_NODE_ERASE_COUNTER
#undef DBUCT_PNS_TREE_NODE_ERASE_COUNTER_TEMPLATE

#endif
