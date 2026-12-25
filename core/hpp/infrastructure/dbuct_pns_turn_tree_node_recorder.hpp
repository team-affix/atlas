#ifndef DBUCT_PNS_TURN_TREE_NODE_RECORDER_HPP
#define DBUCT_PNS_TURN_TREE_NODE_RECORDER_HPP

#include <optional>
#include <utility>
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"

// Records a turn, then the DBUCT tree node its choice reached: the node DBUCT last walked to while choosing. A turn
// chosen during a rollout walks nowhere and records no tree node.
template<typename IRecordTurn, typename ITakeLastWalk, typename IRecordTreeNode>
struct dbuct_pns_turn_tree_node_recorder {
    dbuct_pns_turn_tree_node_recorder(IRecordTurn& record_turn,
                                      ITakeLastWalk& take_last_walk,
                                      IRecordTreeNode& record_tree_node);
    void record_turn(const pns_path* node, pns_turn_record record);

private:
    IRecordTurn& record_turn_;
    ITakeLastWalk& take_last_walk_;
    IRecordTreeNode& record_tree_node_;
};

#define DBUCT_PNS_TURN_TREE_NODE_RECORDER_TEMPLATE \
    template<typename IRecordTurn, typename ITakeLastWalk, typename IRecordTreeNode>
#define DBUCT_PNS_TURN_TREE_NODE_RECORDER \
    dbuct_pns_turn_tree_node_recorder<IRecordTurn, ITakeLastWalk, IRecordTreeNode>

DBUCT_PNS_TURN_TREE_NODE_RECORDER_TEMPLATE
DBUCT_PNS_TURN_TREE_NODE_RECORDER::dbuct_pns_turn_tree_node_recorder(IRecordTurn& record_turn,
                                                                     ITakeLastWalk& take_last_walk,
                                                                     IRecordTreeNode& record_tree_node)
    : record_turn_(record_turn)
    , take_last_walk_(take_last_walk)
    , record_tree_node_(record_tree_node) {}

DBUCT_PNS_TURN_TREE_NODE_RECORDER_TEMPLATE
void DBUCT_PNS_TURN_TREE_NODE_RECORDER::record_turn(const pns_path* node, pns_turn_record record) {
    record_turn_.record_turn(node, std::move(record));
    const std::optional<mcts_tree_node_id> tree_node = take_last_walk_.take_last_walk();
    if (!tree_node.has_value())
        return;
    record_tree_node_.record_tree_node(node, tree_node.value());
}

#undef DBUCT_PNS_TURN_TREE_NODE_RECORDER
#undef DBUCT_PNS_TURN_TREE_NODE_RECORDER_TEMPLATE

#endif
