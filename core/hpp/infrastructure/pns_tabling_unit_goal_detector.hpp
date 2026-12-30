#ifndef PNS_TABLING_UNIT_GOAL_DETECTOR_HPP
#define PNS_TABLING_UNIT_GOAL_DETECTOR_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"

// Detects the goals to resolve through their one candidate instead of taking a turn. A tabled goal is one only if
// that candidate is a fact: matching a fact cannot recurse, while any other rule must go through the goal's table, or
// a goal that calls itself would never be answered from it.
template<typename IDetectUnitGoal, typename IIsTabledGoal, typename IGetGoalCandidateRuleIds, typename IGetRule>
struct pns_tabling_unit_goal_detector {
    pns_tabling_unit_goal_detector(IDetectUnitGoal& detect_unit_goal,
                                   const IIsTabledGoal& is_tabled_goal,
                                   const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                                   const IGetRule& get_rule);
    bool detect(const goal_lineage* gl);

private:
    IDetectUnitGoal& detect_unit_goal_;
    const IIsTabledGoal& is_tabled_goal_;
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    const IGetRule& get_rule_;
};

#define PNS_TABLING_UNIT_GOAL_DETECTOR_TEMPLATE \
    template<typename IDetectUnitGoal, typename IIsTabledGoal, typename IGetGoalCandidateRuleIds, typename IGetRule>
#define PNS_TABLING_UNIT_GOAL_DETECTOR \
    pns_tabling_unit_goal_detector<IDetectUnitGoal, IIsTabledGoal, IGetGoalCandidateRuleIds, IGetRule>

PNS_TABLING_UNIT_GOAL_DETECTOR_TEMPLATE
PNS_TABLING_UNIT_GOAL_DETECTOR::pns_tabling_unit_goal_detector(
    IDetectUnitGoal& detect_unit_goal,
    const IIsTabledGoal& is_tabled_goal,
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
    const IGetRule& get_rule)
    : detect_unit_goal_(detect_unit_goal)
    , is_tabled_goal_(is_tabled_goal)
    , get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , get_rule_(get_rule) {}

PNS_TABLING_UNIT_GOAL_DETECTOR_TEMPLATE
bool PNS_TABLING_UNIT_GOAL_DETECTOR::detect(const goal_lineage* gl) {
    if (!detect_unit_goal_.detect(gl))
        return false;
    if (!is_tabled_goal_.is_tabled(gl))
        return true;
    const bool root_goal = gl->parent == nullptr;
    if (root_goal)
        return false;
    const rule* candidate = get_rule_.get_rule(get_goal_candidate_rule_ids_.get(gl).front());
    return candidate->body.empty();
}

#undef PNS_TABLING_UNIT_GOAL_DETECTOR
#undef PNS_TABLING_UNIT_GOAL_DETECTOR_TEMPLATE

#endif
