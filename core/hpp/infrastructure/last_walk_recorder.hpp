#ifndef LAST_WALK_RECORDER_HPP
#define LAST_WALK_RECORDER_HPP

#include <optional>
#include "value_objects/mcts_choice.hpp"
#include "value_objects/mcts_tree_node_id.hpp"

// Walks the MCTS tree through the injected walker and remembers the node the latest walk reached, until it is taken.
template<typename IWalk>
struct last_walk_recorder {
    last_walk_recorder(IWalk& walk);
    mcts_tree_node_id walk(mcts_tree_node_id node, const mcts_choice& choice);
    std::optional<mcts_tree_node_id> take_last_walk();

private:
    IWalk& walk_;
    std::optional<mcts_tree_node_id> last_walk_;
};

#define LAST_WALK_RECORDER_TEMPLATE template<typename IWalk>
#define LAST_WALK_RECORDER          last_walk_recorder<IWalk>

LAST_WALK_RECORDER_TEMPLATE
LAST_WALK_RECORDER::last_walk_recorder(IWalk& walk)
    : walk_(walk)
    , last_walk_(std::nullopt) {}

LAST_WALK_RECORDER_TEMPLATE
mcts_tree_node_id LAST_WALK_RECORDER::walk(mcts_tree_node_id node, const mcts_choice& choice) {
    const mcts_tree_node_id reached = walk_.walk(node, choice);
    last_walk_ = reached;
    return reached;
}

LAST_WALK_RECORDER_TEMPLATE
std::optional<mcts_tree_node_id> LAST_WALK_RECORDER::take_last_walk() {
    const std::optional<mcts_tree_node_id> taken = last_walk_;
    last_walk_ = std::nullopt;
    return taken;
}

#undef LAST_WALK_RECORDER
#undef LAST_WALK_RECORDER_TEMPLATE

#endif
