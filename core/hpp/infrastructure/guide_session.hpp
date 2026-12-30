#ifndef GUIDE_SESSION_HPP
#define GUIDE_SESSION_HPP

#include <optional>
#include <vector>
#include "value_objects/guide_definition.hpp"

// One run's guide: holds the state the guide keeps for itself, from construction to destruction, and passes it along
// with each question.
struct guide_session {
    guide_session(const guide_definition& definition);
    guide_session(const guide_session&) = delete;
    ~guide_session();
    std::optional<const goal_lineage*> try_choose_goal(const solver_view& view);
    std::optional<rule_id> try_choose_candidate(const solver_view& view, const goal_lineage* gl,
                                                const std::vector<rule_id>& candidates);

private:
    const guide_definition definition_;
    void* guide_;
};

#endif
