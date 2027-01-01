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

// Berkelium's session API. next() runs one episode; after it, solved() says whether the goals were solved and
// normalize() reads the bindings. frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's
// visit-proportional grant coefficient (grant = 1 + k * visits; larger camps longer). usual_goal_probability is how
// often the goal resolved next is the usual one (a pending unit goal, else the guides' and the heuristic's goal); the
// rest of the time it is any active goal at random, so that no goal waits forever. guides_in_order say which goals
// to take first, the first guide foremost; with none, this is Gallium. functions are what the guides' guards call.
// Both must outlive the runtime.
struct dbuct_pns_berkelium_runtime {
    static constexpr double k_default_grant_k = 0.1;
    static constexpr double k_default_usual_goal_probability = 0.8;

    dbuct_pns_berkelium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        double usual_goal_probability,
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
