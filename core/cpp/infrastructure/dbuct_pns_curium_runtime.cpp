#include "infrastructure/dbuct_pns_curium_runtime.hpp"
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {

bool is_task_choice(const resolution_lineage* rl) {
    return rl->parent->parent == nullptr;
}

}

dbuct_pns_curium_runtime::dbuct_pns_curium_runtime(
    db& database,
    initial_goal_exprs& goals,
    uint32_t initial_frame_offset,
    size_t frontier_budget,
    uint32_t random_seed,
    double exploration_constant,
    double grant_k,
    std::unordered_set<uint32_t> tabled_functors)
    : manifest_(database, goals, initial_frame_offset, frontier_budget, random_seed, exploration_constant, grant_k,
                std::move(tabled_functors)) {}

bool dbuct_pns_curium_runtime::next() {
    return manifest_.driver_.next();
}

bool dbuct_pns_curium_runtime::solved() const {
    if (!manifest_.driver_.solved())
        return false;
    return manifest_.query_solution_detector_.is_query_solution();
}

const expr* dbuct_pns_curium_runtime::normalize(framed_expr fe) {
    std::unordered_map<uint32_t, uint32_t> translation;
    return manifest_.normalizer_.normalize(fe, 0, translation);
}

lemma dbuct_pns_curium_runtime::derive_decision_lemma() const {
    std::unordered_set<const resolution_lineage*> decisions;
    for (const pns_path* node : manifest_.path_decisions_collector_.collect_decisions().decisions) {
        if (is_task_choice(node->resolution))
            continue;
        decisions.insert(node->resolution);
    }
    return lemma(decisions);
}

lemma dbuct_pns_curium_runtime::derive_resolution_lemma() const {
    std::unordered_set<const resolution_lineage*> resolutions =
        manifest_.path_resolutions_collector_.collect_resolutions();
    std::erase_if(resolutions, is_task_choice);
    return lemma(resolutions);
}

size_t dbuct_pns_curium_runtime::resolution_depth() const {
    const size_t resolution_count = manifest_.resolution_nodes_.resolution_count();
    if (resolution_count == 0)
        return 0;
    return resolution_count - 1;
}

size_t dbuct_pns_curium_runtime::decision_depth() const {
    return manifest_.decision_counter_.count();
}
