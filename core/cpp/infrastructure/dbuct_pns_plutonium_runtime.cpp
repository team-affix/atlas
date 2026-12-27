#include "infrastructure/dbuct_pns_plutonium_runtime.hpp"
#include <unordered_map>
#include <unordered_set>

dbuct_pns_plutonium_runtime::dbuct_pns_plutonium_runtime(
    db& database,
    initial_goal_exprs& goals,
    uint32_t initial_frame_offset,
    size_t frontier_budget,
    uint32_t random_seed,
    double exploration_constant,
    double grant_k,
    size_t memory_budget_bytes,
    const std::string& cache_directory)
    : manifest_(database, goals, initial_frame_offset, frontier_budget, random_seed, exploration_constant, grant_k,
                memory_budget_bytes, cache_directory) {}

bool dbuct_pns_plutonium_runtime::next() {
    return manifest_.driver_.next();
}

bool dbuct_pns_plutonium_runtime::solved() const {
    return manifest_.driver_.solved();
}

const expr* dbuct_pns_plutonium_runtime::normalize(framed_expr fe) {
    std::unordered_map<uint32_t, uint32_t> translation;
    return manifest_.normalizer_.normalize(fe, 0, translation);
}

lemma dbuct_pns_plutonium_runtime::derive_decision_lemma() const {
    std::unordered_set<const resolution_lineage*> decisions;
    for (const pns_path* node : manifest_.path_decisions_collector_.collect_decisions().decisions)
        decisions.insert(node->resolution);
    return lemma(decisions);
}

lemma dbuct_pns_plutonium_runtime::derive_resolution_lemma() const {
    return lemma(manifest_.path_resolutions_collector_.collect_resolutions());
}

size_t dbuct_pns_plutonium_runtime::resolution_depth() const {
    return manifest_.resolution_nodes_.resolution_count();
}

size_t dbuct_pns_plutonium_runtime::decision_depth() const {
    return manifest_.decision_counter_.count();
}

dbuct_pns_trim_totals dbuct_pns_plutonium_runtime::trim_totals() const {
    return manifest_.trim_tally_.trim_totals();
}
