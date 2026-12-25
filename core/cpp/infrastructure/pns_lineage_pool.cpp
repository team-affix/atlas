#include "infrastructure/pns_lineage_pool.hpp"
#include "debug_assert.hpp"

pns_lineage_pool::pns_lineage_pool()
    : goal_lineages_()
    , resolution_lineages_()
    , made_resolution_lineages_()
    , frame_starts_() {}

const goal_lineage* pns_lineage_pool::make_goal_lineage(const resolution_lineage* parent, subgoal_id idx) {
    return &*goal_lineages_.insert(goal_lineage{parent, idx}).first;
}

const resolution_lineage* pns_lineage_pool::make_resolution_lineage(const goal_lineage* parent, rule_id idx) {
    const auto [it, made] = resolution_lineages_.emplace(resolution_lineage{parent, idx}, false);
    if (made)
        made_resolution_lineages_.push_back(&it->first);
    return &it->first;
}

const resolution_lineage* pns_lineage_pool::find_resolution_lineage(const goal_lineage* parent, rule_id idx) const {
    const auto it = resolution_lineages_.find(resolution_lineage{parent, idx});
    if (it == resolution_lineages_.end())
        return nullptr;
    return &it->first;
}

void pns_lineage_pool::pin_resolution_lineage(const resolution_lineage* lineage) {
    resolution_lineages_.at(*lineage) = true;
}

void pns_lineage_pool::push_frame() {
    frame_starts_.push_back(made_resolution_lineages_.size());
}

void pns_lineage_pool::pop_frame() {
    DEBUG_ASSERT(!frame_starts_.empty());
    const size_t frame_start = frame_starts_.back();
    while (made_resolution_lineages_.size() > frame_start) {
        const auto it = resolution_lineages_.find(*made_resolution_lineages_.back());
        made_resolution_lineages_.pop_back();
        if (it->second)
            continue;
        resolution_lineages_.erase(it);
    }
    frame_starts_.pop_back();
}
