#ifndef DBUCT_PNS_TREE_TRIMMER_HPP
#define DBUCT_PNS_TREE_TRIMMER_HPP

#include <cstddef>
#include <vector>
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Erases every DBUCT tree node strictly below the tree node a nogood's turn reached, with everything kept for each:
// its visits, its value and its children. Then erases that node's children. The node itself is kept. A nogood whose
// turn reached no tree node, during a rollout, has nothing below it in the tree. Returns how many tree nodes it erased.
// Each node is reached through its parent's children, so the work is one step per erased node.
template<typename IFindTreeNode, typename IListChildren, typename IEraseVisits, typename IEraseValue,
         typename IEraseChildren>
struct dbuct_pns_tree_trimmer {
    dbuct_pns_tree_trimmer(const IFindTreeNode& find_tree_node,
                           const IListChildren& list_children,
                           IEraseVisits& erase_visits,
                           IEraseValue& erase_value,
                           IEraseChildren& erase_children);
    size_t trim_tree_below(const pns_path* nogood);

private:
    const IFindTreeNode& find_tree_node_;
    const IListChildren& list_children_;
    IEraseVisits& erase_visits_;
    IEraseValue& erase_value_;
    IEraseChildren& erase_children_;
    std::vector<mcts_tree_node_id> pending_;
};

#define DBUCT_PNS_TREE_TRIMMER_TEMPLATE \
    template<typename IFindTreeNode, typename IListChildren, typename IEraseVisits, typename IEraseValue, \
             typename IEraseChildren>
#define DBUCT_PNS_TREE_TRIMMER \
    dbuct_pns_tree_trimmer<IFindTreeNode, IListChildren, IEraseVisits, IEraseValue, IEraseChildren>

DBUCT_PNS_TREE_TRIMMER_TEMPLATE
DBUCT_PNS_TREE_TRIMMER::dbuct_pns_tree_trimmer(const IFindTreeNode& find_tree_node,
                                               const IListChildren& list_children,
                                               IEraseVisits& erase_visits,
                                               IEraseValue& erase_value,
                                               IEraseChildren& erase_children)
    : find_tree_node_(find_tree_node)
    , list_children_(list_children)
    , erase_visits_(erase_visits)
    , erase_value_(erase_value)
    , erase_children_(erase_children)
    , pending_() {}

DBUCT_PNS_TREE_TRIMMER_TEMPLATE
size_t DBUCT_PNS_TREE_TRIMMER::trim_tree_below(const pns_path* nogood) {
    DEBUG_ASSERT(pending_.empty());
    const mcts_tree_node_id* found = find_tree_node_.find_tree_node(nogood);
    if (found == nullptr)
        return 0;
    const mcts_tree_node_id nogood_node = *found;
    size_t erased = 0;
    pending_.push_back(nogood_node);
    while (!pending_.empty()) {
        const mcts_tree_node_id node = pending_.back();
        pending_.pop_back();
        for (const auto& [choice, child] : list_children_.list_children(node))
            pending_.push_back(child);
        if (node == nogood_node)
            continue;
        erase_visits_.erase_visits(node);
        erase_value_.erase_value(node);
        erase_children_.erase_children(node);
        ++erased;
    }
    erase_children_.erase_children(nogood_node);
    return erased;
}

#undef DBUCT_PNS_TREE_TRIMMER
#undef DBUCT_PNS_TREE_TRIMMER_TEMPLATE

#endif
