#ifndef DBUCT_PNS_PLUTONIUM_RUNTIME_HPP
#define DBUCT_PNS_PLUTONIUM_RUNTIME_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include "infrastructure/db.hpp"
#include "infrastructure/dbuct_pns_plutonium_manifest.hpp"
#include "infrastructure/initial_goal_exprs.hpp"
#include "value_objects/dbuct_pns_trim_totals.hpp"
#include "value_objects/lemma.hpp"

// Plutonium's session API, the same as Uranium's. next() runs one episode; after it, solved() says whether the
// goals were solved and normalize() reads the bindings. trim_totals() says what trimming has erased so far.
// frontier_budget is how many new path nodes one episode may make. grant_k is DBUCT's visit-proportional grant
// coefficient (grant = 1 + k * visits; larger camps longer). memory_budget_bytes is the resident memory above which
// the least recently touched chunks of the file-backed stores are paged out; the file is made in cache_directory.
struct dbuct_pns_plutonium_runtime {
    static constexpr double k_default_grant_k = 0.1;

    dbuct_pns_plutonium_runtime(
        db& database,
        initial_goal_exprs& goals,
        uint32_t initial_frame_offset,
        size_t frontier_budget,
        uint32_t random_seed,
        double exploration_constant,
        double grant_k,
        size_t memory_budget_bytes,
        const std::string& cache_directory);

    bool next();
    bool solved() const;
    const expr* normalize(framed_expr fe);
    lemma derive_decision_lemma() const;
    lemma derive_resolution_lemma() const;
    size_t resolution_depth() const;
    size_t decision_depth() const;
    dbuct_pns_trim_totals trim_totals() const;

private:
    dbuct_pns_plutonium_manifest manifest_;
};

#endif
