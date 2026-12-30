#ifndef DBUCT_PNS_BERKELIUM_RUNTIME_HPP
#define DBUCT_PNS_BERKELIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_berkelium_manifest.hpp"
#include "infrastructure/functor_names.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/guide_definition.hpp"
#include "value_objects/lemma.hpp"

// Berkelium's session API. next() runs one episode; after it, solved() says whether the goals were solved and
// normalize() reads the bindings. frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's
// visit-proportional grant coefficient (grant = 1 + k * visits; larger camps longer). names are the functors' names,
// for the guide. They must outlive the runtime, and so must the library the guide came from. A run without a guide
// takes silent_guide's definition.
struct dbuct_pns_berkelium_runtime {
    static constexpr double k_default_grant_k = 0.1;

    dbuct_pns_berkelium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        const functor_names& names,
        const guide_definition& guide);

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
