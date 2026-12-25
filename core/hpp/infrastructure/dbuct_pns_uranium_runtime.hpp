#ifndef DBUCT_PNS_URANIUM_RUNTIME_HPP
#define DBUCT_PNS_URANIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_uranium_manifest.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/dbuct_pns_trim_totals.hpp"
#include "value_objects/lemma.hpp"

// Uranium's session API, Gallium's plus trim_totals(). next() runs one episode; after it, solved() says whether the
// goals were solved and normalize() reads the bindings. trim_totals() says what trimming has erased so far.
// frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's visit-proportional grant
// coefficient (grant = 1 + k * visits; larger camps longer).
struct dbuct_pns_uranium_runtime {
    static constexpr double k_default_grant_k = 0.1;

    dbuct_pns_uranium_runtime(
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
    dbuct_pns_trim_totals trim_totals() const;

private:
    dbuct_pns_uranium_manifest manifest_;
};

#endif
