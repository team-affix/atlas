#ifndef PNS_TURN_TAKER_HPP
#define PNS_TURN_TAKER_HPP

#include <optional>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"

// Takes the oldest goal's turn. Its candidates whose child path is a nogood are eliminated first; if none is left
// the goal is in conflict and nothing is returned. Otherwise a frame is pushed, one of the options left is chosen,
// the path advances through it, and the turn is recorded: a decision if two or more options were left. The solver
// frame depth counts a base frame plus one frame per turn.
template<typename IFindOldestGoal, typename IFilterNogoods, typename IDetectConflict, typename IPushFrame,
         typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IChooseOption,
         typename IAdvance, typename IIncrementDecisionCount, typename IGetSolverFrameDepth,
         typename IGetDecisionCount, typename IRecordTurn>
struct pns_turn_taker {
    pns_turn_taker(IFindOldestGoal& find_oldest_goal,
                   IFilterNogoods& filter_nogoods,
                   IDetectConflict& detect_conflict,
                   IPushFrame& push_frame,
                   IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                   IMakeResolutionLineage& make_resolution_lineage,
                   IChooseOption& choose_option,
                   IAdvance& advance,
                   IIncrementDecisionCount& increment_decision_count,
                   IGetSolverFrameDepth& get_solver_frame_depth,
                   IGetDecisionCount& get_decision_count,
                   IRecordTurn& record_turn);
    std::optional<const resolution_lineage*> take_turn();

private:
    IFindOldestGoal& find_oldest_goal_;
    IFilterNogoods& filter_nogoods_;
    IDetectConflict& detect_conflict_;
    IPushFrame& push_frame_;
    IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IChooseOption& choose_option_;
    IAdvance& advance_;
    IIncrementDecisionCount& increment_decision_count_;
    IGetSolverFrameDepth& get_solver_frame_depth_;
    IGetDecisionCount& get_decision_count_;
    IRecordTurn& record_turn_;
};

#define PNS_TURN_TAKER_TEMPLATE                                                                                \
    template<typename IFindOldestGoal, typename IFilterNogoods, typename IDetectConflict, typename IPushFrame, \
             typename IGetGoalCandidateRuleIds, typename IMakeResolutionLineage, typename IChooseOption,      \
             typename IAdvance, typename IIncrementDecisionCount, typename IGetSolverFrameDepth,              \
             typename IGetDecisionCount, typename IRecordTurn>
#define PNS_TURN_TAKER                                                                                       \
    pns_turn_taker<IFindOldestGoal, IFilterNogoods, IDetectConflict, IPushFrame, IGetGoalCandidateRuleIds, \
                   IMakeResolutionLineage, IChooseOption, IAdvance, IIncrementDecisionCount,              \
                   IGetSolverFrameDepth, IGetDecisionCount, IRecordTurn>

PNS_TURN_TAKER_TEMPLATE
PNS_TURN_TAKER::pns_turn_taker(IFindOldestGoal& find_oldest_goal,
                               IFilterNogoods& filter_nogoods,
                               IDetectConflict& detect_conflict,
                               IPushFrame& push_frame,
                               IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                               IMakeResolutionLineage& make_resolution_lineage,
                               IChooseOption& choose_option,
                               IAdvance& advance,
                               IIncrementDecisionCount& increment_decision_count,
                               IGetSolverFrameDepth& get_solver_frame_depth,
                               IGetDecisionCount& get_decision_count,
                               IRecordTurn& record_turn)
    : find_oldest_goal_(find_oldest_goal)
    , filter_nogoods_(filter_nogoods)
    , detect_conflict_(detect_conflict)
    , push_frame_(push_frame)
    , get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , make_resolution_lineage_(make_resolution_lineage)
    , choose_option_(choose_option)
    , advance_(advance)
    , increment_decision_count_(increment_decision_count)
    , get_solver_frame_depth_(get_solver_frame_depth)
    , get_decision_count_(get_decision_count)
    , record_turn_(record_turn) {}

PNS_TURN_TAKER_TEMPLATE
std::optional<const resolution_lineage*> PNS_TURN_TAKER::take_turn() {
    const goal_lineage* gl = find_oldest_goal_.find_oldest();
    filter_nogoods_.filter_nogoods(gl);
    if (detect_conflict_.detect(gl))
        return std::nullopt;
    push_frame_.push_frame();

    std::vector<const resolution_lineage*> options;
    auto candidate_it = get_goal_candidate_rule_ids_.get(gl).iterate();
    while (!candidate_it.done()) {
        candidate_it.resume();
        if (!candidate_it.has_yield())
            continue;
        options.push_back(make_resolution_lineage_.make_resolution_lineage(gl, candidate_it.consume_yield()));
    }

    const resolution_lineage* chosen = choose_option_.choose_option(options);
    const pns_path* node = advance_.advance(chosen);
    const bool decision = options.size() >= 2;
    if (decision)
        increment_decision_count_.increment();
    record_turn_.record_turn(node, pns_turn_record{
        .options = options,
        .turn_count = get_solver_frame_depth_.solver_frame_depth() - 1,
        .decision_count = get_decision_count_.count()});
    return chosen;
}

#undef PNS_TURN_TAKER
#undef PNS_TURN_TAKER_TEMPLATE

#endif
