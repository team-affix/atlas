#include "infrastructure/silent_guide.hpp"

std::optional<const goal_lineage*> silent_guide::try_choose_goal(const solver_view&) {
    return std::nullopt;
}

std::optional<rule_id> silent_guide::try_choose_candidate(const solver_view&, const goal_lineage*,
                                                          const std::vector<rule_id>&) {
    return std::nullopt;
}
