#ifndef DBUCT_PNS_BERKELIUM_RUNTIME_HPP
#define DBUCT_PNS_BERKELIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_berkelium_manifest.hpp"
#include "infrastructure/function_store.hpp"
#include "infrastructure/guide_store.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/lemma.hpp"
#include "value_objects/pns_goal_chooser_weights.hpp"

// Berkelium's session API. next() runs one episode; after it, solved() says whether the goals were solved and
// normalize() reads the bindings. frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's
// visit-proportional grant coefficient (grant = 1 + k * visits; larger camps longer). goal_chooser_weights say how
// often the goal resolved next is the oldest unit goal, the guides' goal, the heuristic's goal, or any active goal at
// random, in proportion to each other; a way with no goal to give is passed over. guides_in_order say which goals to
// take first, the first guide foremost. functions are what the guides' guards call. Both must outlive the runtime.
// Without guides the models are Gallium's, but the goals are not taken in Gallium's order.
struct dbuct_pns_berkelium_runtime {
    static constexpr double k_default_grant_k = 0.1;
    static constexpr pns_goal_chooser_weights k_default_goal_chooser_weights{
        .unit = 0.80, .guided = 0.15, .heuristic = 0.04, .random = 0.01};

    dbuct_pns_berkelium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        pns_goal_chooser_weights goal_chooser_weights,
        const guide_store& guides_in_order,
        const function_store& functions);

    bool next();
    bool solved() const;
    const expr* normalize(framed_expr fe);
    lemma derive_decision_lemma() const;
    lemma derive_resolution_lemma() const;
    size_t resolution_depth() const;
    size_t decision_depth() const;

private:
    dbuct_pns_berkelium_manifest manifest_;
};

#endif
