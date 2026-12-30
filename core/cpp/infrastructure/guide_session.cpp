#include "infrastructure/guide_session.hpp"

guide_session::guide_session(const guide_definition& definition)
    : definition_(definition)
    , guide_(definition_.create()) {}

guide_session::~guide_session() {
    definition_.destroy(guide_);
}

std::optional<const goal_lineage*> guide_session::try_choose_goal(const solver_view& view) {
    return definition_.try_choose_goal(guide_, view);
}

std::optional<rule_id> guide_session::try_choose_candidate(const solver_view& view, const goal_lineage* gl,
                                                           const std::vector<rule_id>& candidates) {
    return definition_.try_choose_candidate(guide_, view, gl, candidates);
}
