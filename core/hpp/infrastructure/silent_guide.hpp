#ifndef SILENT_GUIDE_HPP
#define SILENT_GUIDE_HPP

#include <optional>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/solver_view.hpp"

// The guide of a run without one: it leaves every choice to the solver.
struct silent_guide {
    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view);
    std::optional<rule_id> try_choose_candidate(const solver_view& view, const goal_lineage* gl,
                                                const std::vector<rule_id>& candidates);
};

#endif
