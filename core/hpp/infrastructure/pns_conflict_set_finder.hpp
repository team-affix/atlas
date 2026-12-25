#ifndef PNS_CONFLICT_SET_FINDER_HPP
#define PNS_CONFLICT_SET_FINDER_HPP

#include <cstdint>
#include <unordered_set>
#include <utility>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"

// Walks back from a goal left without candidates to the decisions that caused it. A goal's reasons are the node that
// created it, the owners of the shared bindings its clashes read, and the conflict sets of the nogoods that eliminated
// its candidates, less each nogood's own node. A node's reasons are the owners of the shared bindings its own
// unification read; beyond those, a decision is kept, and any other node (a unit propagation or a turn a nogood left
// with one option) is expanded through its goal. Each goal and node is visited once. The visited marks and work lists
// are kept between searches and cleared at the start of each, so a search reuses their memory.
template<typename IFindResolutionNode, typename IGetClashes, typename IExplainClash, typename IExplainResolution,
         typename IFindBindingOwner, typename IGetNogoodEliminations, typename IFindNogood, typename IFindTurn>
struct pns_conflict_set_finder {
    pns_conflict_set_finder(IFindResolutionNode& find_resolution_node,
                            IGetClashes& get_clashes,
                            IExplainClash& explain_clash,
                            IExplainResolution& explain_resolution,
                            IFindBindingOwner& find_binding_owner,
                            IGetNogoodEliminations& get_nogood_eliminations,
                            IFindNogood& find_nogood,
                            IFindTurn& find_turn);
    pns_conflict_set find_conflict_set(const goal_lineage* exhausted_goal);

private:
    IFindResolutionNode& find_resolution_node_;
    IGetClashes& get_clashes_;
    IExplainClash& explain_clash_;
    IExplainResolution& explain_resolution_;
    IFindBindingOwner& find_binding_owner_;
    IGetNogoodEliminations& get_nogood_eliminations_;
    IFindNogood& find_nogood_;
    IFindTurn& find_turn_;
    std::unordered_set<const goal_lineage*> visited_goals_;
    std::unordered_set<const pns_path*> visited_nodes_;
    std::vector<const goal_lineage*> pending_goals_;
    std::vector<const pns_path*> pending_nodes_;
};

#define PNS_CONFLICT_SET_FINDER_TEMPLATE                                                                         \
    template<typename IFindResolutionNode, typename IGetClashes, typename IExplainClash,                       \
             typename IExplainResolution, typename IFindBindingOwner, typename IGetNogoodEliminations,         \
             typename IFindNogood, typename IFindTurn>
#define PNS_CONFLICT_SET_FINDER                                                                                 \
    pns_conflict_set_finder<IFindResolutionNode, IGetClashes, IExplainClash, IExplainResolution,               \
                            IFindBindingOwner, IGetNogoodEliminations, IFindNogood, IFindTurn>

PNS_CONFLICT_SET_FINDER_TEMPLATE
PNS_CONFLICT_SET_FINDER::pns_conflict_set_finder(IFindResolutionNode& find_resolution_node,
                                                 IGetClashes& get_clashes,
                                                 IExplainClash& explain_clash,
                                                 IExplainResolution& explain_resolution,
                                                 IFindBindingOwner& find_binding_owner,
                                                 IGetNogoodEliminations& get_nogood_eliminations,
                                                 IFindNogood& find_nogood,
                                                 IFindTurn& find_turn)
    : find_resolution_node_(find_resolution_node)
    , get_clashes_(get_clashes)
    , explain_clash_(explain_clash)
    , explain_resolution_(explain_resolution)
    , find_binding_owner_(find_binding_owner)
    , get_nogood_eliminations_(get_nogood_eliminations)
    , find_nogood_(find_nogood)
    , find_turn_(find_turn)
    , visited_goals_()
    , visited_nodes_()
    , pending_goals_()
    , pending_nodes_() {}

PNS_CONFLICT_SET_FINDER_TEMPLATE
pns_conflict_set PNS_CONFLICT_SET_FINDER::find_conflict_set(const goal_lineage* exhausted_goal) {
    std::vector<const pns_path*> decisions;
    visited_goals_.clear();
    visited_nodes_.clear();
    pending_goals_.clear();
    pending_nodes_.clear();
    pending_goals_.push_back(exhausted_goal);

    while (!pending_goals_.empty() || !pending_nodes_.empty()) {
        if (!pending_nodes_.empty()) {
            const pns_path* node = pending_nodes_.back();
            pending_nodes_.pop_back();
            if (node == nullptr || !visited_nodes_.insert(node).second)
                continue;
            for (const uint32_t global_key : explain_resolution_.explain_resolution(node))
                pending_nodes_.push_back(find_binding_owner_.find_owner(global_key));
            const pns_turn_record* turn = find_turn_.find_turn(node);
            const bool decision = turn != nullptr && turn->options.size() >= 2;
            if (decision) {
                decisions.push_back(node);
                continue;
            }
            pending_goals_.push_back(node->resolution->parent);
            continue;
        }

        const goal_lineage* goal = pending_goals_.back();
        pending_goals_.pop_back();
        if (!visited_goals_.insert(goal).second)
            continue;
        if (goal->parent != nullptr)
            pending_nodes_.push_back(find_resolution_node_.find_node(goal->parent));
        for (const pns_clash& clash : get_clashes_.get_clashes(goal)) {
            for (const uint32_t global_key : explain_clash_.explain(clash))
                pending_nodes_.push_back(find_binding_owner_.find_owner(global_key));
        }
        for (const pns_path* nogood : get_nogood_eliminations_.get_nogood_eliminations(goal)) {
            for (const pns_path* decision : find_nogood_.find_nogood(nogood)->decisions) {
                if (decision == nogood)
                    continue;
                pending_nodes_.push_back(decision);
            }
        }
    }
    return pns_conflict_set::of(std::move(decisions));
}

#undef PNS_CONFLICT_SET_FINDER
#undef PNS_CONFLICT_SET_FINDER_TEMPLATE

#endif
