#ifndef DBUCT_PNS_CURIUM_RUNTIME_HPP
#define DBUCT_PNS_CURIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_curium_manifest.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/lemma.hpp"

// Curium's session API: Gallium's, plus the functors to table. next() runs one episode, for the query or for a table;
// after it, solved() says whether the query was solved and normalize() reads the bindings. The lemmas and depths leave
// out the step that picks the episode's task.
struct dbuct_pns_curium_runtime {
    static constexpr double k_default_grant_k = 0.1;

    dbuct_pns_curium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        std::unordered_set<uint32_t> tabled_functors);

    bool next();
    bool solved() const;
    const expr* normalize(framed_expr fe);
    lemma derive_decision_lemma() const;
    lemma derive_resolution_lemma() const;
    size_t resolution_depth() const;
    size_t decision_depth() const;

private:
    dbuct_pns_curium_manifest manifest_;
};

#endif
