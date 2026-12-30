// A guide library that loads: it leaves every choice to the solver.

#include "infrastructure/guide_definition_maker.hpp"

struct silent_library_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view&) { return std::nullopt; }
    std::optional<rule_id> try_choose_candidate(const solver_view&, const goal_lineage*, const std::vector<rule_id>&) {
        return std::nullopt;
    }
};

ATLAS_GUIDE(silent_library_guide)
