#ifndef PNS_LINEAGE_POOL_HPP
#define PNS_LINEAGE_POOL_HPP

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "value_objects/goal_lineage_hash.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/resolution_lineage_hash.hpp"

// Interns goal and resolution lineages, so equal lineages share one pointer. Goal lineages are kept for the whole run.
// Popping a frame forgets the resolution lineages first made since it was pushed, unless they were pinned.
// find_resolution_lineage looks a resolution lineage up without interning it.
struct pns_lineage_pool {
    pns_lineage_pool();
    const goal_lineage* make_goal_lineage(const resolution_lineage* parent, subgoal_id idx);
    const resolution_lineage* make_resolution_lineage(const goal_lineage* parent, rule_id idx);
    const resolution_lineage* find_resolution_lineage(const goal_lineage* parent, rule_id idx) const;
    void pin_resolution_lineage(const resolution_lineage* lineage);

    void push_frame();
    void pop_frame();

private:
    using goal_set_t = std::unordered_set<goal_lineage, goal_lineage_hash>;
    using resolution_map_t = std::unordered_map<resolution_lineage, bool, resolution_lineage_hash>;

    goal_set_t goal_lineages_;
    resolution_map_t resolution_lineages_;
    std::vector<const resolution_lineage*> made_resolution_lineages_;
    std::vector<size_t> frame_starts_;
};

#endif
