#ifndef PNS_PAGED_PATH_RECORD_HPP
#define PNS_PAGED_PATH_RECORD_HPP

#include <compare>
#include "value_objects/mcts_tree_node_id.hpp"
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_path.hpp"

// Everything kept for one path node in paged storage: the node itself (first, so a pointer to the node is a pointer to
// its record), its first child and next sibling, the goal chosen there (a null goal when none is stored), and the tree
// node its turn reached (k_no_tree_node when none is recorded). It takes 64 bytes.
struct pns_paged_path_record {
    pns_path path;
    const pns_path* first_child;
    const pns_path* next_sibling;
    pns_goal_choice choice;
    mcts_tree_node_id tree_node;
    static constexpr mcts_tree_node_id k_no_tree_node = static_cast<mcts_tree_node_id>(-1);
    auto operator<=>(const pns_paged_path_record&) const = default;
};

#endif
