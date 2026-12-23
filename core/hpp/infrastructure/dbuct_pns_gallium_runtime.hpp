#ifndef DBUCT_PNS_GALLIUM_RUNTIME_HPP
#define DBUCT_PNS_GALLIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_gallium_manifest.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/lemma.hpp"

// Gallium's session API. next() runs one episode; after it, solved() says whether the goals were solved and
// normalize() reads the bindings. frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's
// visit-proportional grant coefficient (grant = 1 + k * visits; larger camps longer).
struct dbuct_pns_gallium_runtime {
    static constexpr double k_default_grant_k = 0.1;

    dbuct_pns_gallium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k);

    bool next();
    bool solved() const;
    const expr* normalize(framed_expr fe);
    lemma derive_decision_lemma() const;
    lemma derive_resolution_lemma() const;
    size_t resolution_depth() const;
    size_t decision_depth() const;

private:
    dbuct_pns_gallium_manifest manifest_;
};

#endif
