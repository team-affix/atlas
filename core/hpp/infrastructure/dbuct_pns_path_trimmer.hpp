#ifndef DBUCT_PNS_PATH_TRIMMER_HPP
#define DBUCT_PNS_PATH_TRIMMER_HPP

#include <cstddef>
#include <vector>
#include "value_objects/pns_path.hpp"
#include "debug_assert.hpp"

// Erases every path node strictly below a nogood, with everything kept for each: its goal choice, its nogood, its
// turn's DBUCT tree node and the node itself. Then detaches the nogood's children. The nogood itself is kept. Returns
// how many path nodes it erased. Each node is reached through its parent's child links, so the work is one step per
// erased node.
template<typename IFindFirstChild, typename IFindNextSibling, typename IEraseGoalChoice, typename IEraseNogood,
         typename IEraseTreeNode, typename IErasePath, typename IDetachChildren>
struct dbuct_pns_path_trimmer {
    dbuct_pns_path_trimmer(const IFindFirstChild& find_first_child,
                           const IFindNextSibling& find_next_sibling,
                           IEraseGoalChoice& erase_goal_choice,
                           IEraseNogood& erase_nogood,
                           IEraseTreeNode& erase_tree_node,
                           IErasePath& erase_path,
                           IDetachChildren& detach_children);
    size_t trim_paths_below(const pns_path* nogood);

private:
    const IFindFirstChild& find_first_child_;
    const IFindNextSibling& find_next_sibling_;
    IEraseGoalChoice& erase_goal_choice_;
    IEraseNogood& erase_nogood_;
    IEraseTreeNode& erase_tree_node_;
    IErasePath& erase_path_;
    IDetachChildren& detach_children_;
    std::vector<const pns_path*> pending_;
};

#define DBUCT_PNS_PATH_TRIMMER_TEMPLATE \
    template<typename IFindFirstChild, typename IFindNextSibling, typename IEraseGoalChoice, typename IEraseNogood, \
             typename IEraseTreeNode, typename IErasePath, typename IDetachChildren>
#define DBUCT_PNS_PATH_TRIMMER \
    dbuct_pns_path_trimmer<IFindFirstChild, IFindNextSibling, IEraseGoalChoice, IEraseNogood, IEraseTreeNode, \
                           IErasePath, IDetachChildren>

DBUCT_PNS_PATH_TRIMMER_TEMPLATE
DBUCT_PNS_PATH_TRIMMER::dbuct_pns_path_trimmer(const IFindFirstChild& find_first_child,
                                               const IFindNextSibling& find_next_sibling,
                                               IEraseGoalChoice& erase_goal_choice,
                                               IEraseNogood& erase_nogood,
                                               IEraseTreeNode& erase_tree_node,
                                               IErasePath& erase_path,
                                               IDetachChildren& detach_children)
    : find_first_child_(find_first_child)
    , find_next_sibling_(find_next_sibling)
    , erase_goal_choice_(erase_goal_choice)
    , erase_nogood_(erase_nogood)
    , erase_tree_node_(erase_tree_node)
    , erase_path_(erase_path)
    , detach_children_(detach_children)
    , pending_() {}

DBUCT_PNS_PATH_TRIMMER_TEMPLATE
size_t DBUCT_PNS_PATH_TRIMMER::trim_paths_below(const pns_path* nogood) {
    DEBUG_ASSERT(nogood != nullptr);
    DEBUG_ASSERT(pending_.empty());
    size_t erased = 0;
    pending_.push_back(nogood);
    while (!pending_.empty()) {
        const pns_path* path = pending_.back();
        pending_.pop_back();
        for (const pns_path* child = find_first_child_.find_first_child(path); child != nullptr;
             child = find_next_sibling_.find_next_sibling(child))
            pending_.push_back(child);
        if (path == nogood)
            continue;
        erase_goal_choice_.erase_goal_choice(path);
        erase_nogood_.erase_nogood(path);
        erase_tree_node_.erase_tree_node(path);
        erase_path_.erase_path(path);
        ++erased;
    }
    detach_children_.detach_children(nogood);
    return erased;
}

#undef DBUCT_PNS_PATH_TRIMMER
#undef DBUCT_PNS_PATH_TRIMMER_TEMPLATE

#endif
