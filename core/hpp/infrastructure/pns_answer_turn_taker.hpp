#ifndef PNS_ANSWER_TURN_TAKER_HPP
#define PNS_ANSWER_TURN_TAKER_HPP

#include <cstddef>
#include <optional>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_tabling_ids.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "debug_assert.hpp"

// Takes a tabled goal's turn. A frame is pushed before anything else, so that what the goal finds in its table is
// forgotten when the turn is retracted and read afresh when it is taken again. The goal is then called. If no answer
// is left it is in conflict and nothing is returned. Otherwise one is chosen and activated, the path advances through
// it, and the turn is recorded. The answers the table does not hold yet are always one of the recorded options, so a
// turn on a table is always a decision to conflict analysis; it is counted as one only if two or more answers were
// left.
template<typename IPushFrame, typename ICallGoal, typename IFindOptions, typename IDetectConflict,
         typename IChooseOption, typename IActivateCandidate, typename IAdvance,
         typename IMakeResolutionLineage, typename IIncrementDecisionCount, typename IGetSolverFrameDepth,
         typename IGetDecisionCount, typename IRecordTurn>
struct pns_answer_turn_taker {
    pns_answer_turn_taker(IPushFrame& push_frame,
                          ICallGoal& call_goal,
                          IFindOptions& find_options,
                          IDetectConflict& detect_conflict,
                          IChooseOption& choose_option,
                          IActivateCandidate& activate_candidate,
                          IAdvance& advance,
                          IMakeResolutionLineage& make_resolution_lineage,
                          IIncrementDecisionCount& increment_decision_count,
                          const IGetSolverFrameDepth& get_solver_frame_depth,
                          const IGetDecisionCount& get_decision_count,
                          IRecordTurn& record_turn);
    std::optional<const resolution_lineage*> take_turn(const goal_lineage* gl);

private:
    IPushFrame& push_frame_;
    ICallGoal& call_goal_;
    IFindOptions& find_options_;
    IDetectConflict& detect_conflict_;
    IChooseOption& choose_option_;
    IActivateCandidate& activate_candidate_;
    IAdvance& advance_;
    IMakeResolutionLineage& make_resolution_lineage_;
    IIncrementDecisionCount& increment_decision_count_;
    const IGetSolverFrameDepth& get_solver_frame_depth_;
    const IGetDecisionCount& get_decision_count_;
    IRecordTurn& record_turn_;
};

#define PNS_ANSWER_TURN_TAKER_TEMPLATE \
    template<typename IPushFrame, typename ICallGoal, typename IFindOptions, typename IDetectConflict, \
             typename IChooseOption, typename IActivateCandidate, typename IAdvance, \
             typename IMakeResolutionLineage, typename IIncrementDecisionCount, typename IGetSolverFrameDepth, \
             typename IGetDecisionCount, typename IRecordTurn>
#define PNS_ANSWER_TURN_TAKER \
    pns_answer_turn_taker<IPushFrame, ICallGoal, IFindOptions, IDetectConflict, IChooseOption, IActivateCandidate, \
                          IAdvance, IMakeResolutionLineage, IIncrementDecisionCount, IGetSolverFrameDepth, \
                          IGetDecisionCount, IRecordTurn>

PNS_ANSWER_TURN_TAKER_TEMPLATE
PNS_ANSWER_TURN_TAKER::pns_answer_turn_taker(IPushFrame& push_frame,
                                             ICallGoal& call_goal,
                                             IFindOptions& find_options,
                                             IDetectConflict& detect_conflict,
                                             IChooseOption& choose_option,
                                             IActivateCandidate& activate_candidate,
                                             IAdvance& advance,
                                             IMakeResolutionLineage& make_resolution_lineage,
                                             IIncrementDecisionCount& increment_decision_count,
                                             const IGetSolverFrameDepth& get_solver_frame_depth,
                                             const IGetDecisionCount& get_decision_count,
                                             IRecordTurn& record_turn)
    : push_frame_(push_frame)
    , call_goal_(call_goal)
    , find_options_(find_options)
    , detect_conflict_(detect_conflict)
    , choose_option_(choose_option)
    , activate_candidate_(activate_candidate)
    , advance_(advance)
    , make_resolution_lineage_(make_resolution_lineage)
    , increment_decision_count_(increment_decision_count)
    , get_solver_frame_depth_(get_solver_frame_depth)
    , get_decision_count_(get_decision_count)
    , record_turn_(record_turn) {}

PNS_ANSWER_TURN_TAKER_TEMPLATE
std::optional<const resolution_lineage*> PNS_ANSWER_TURN_TAKER::take_turn(const goal_lineage* gl) {
    push_frame_.push_frame();
    call_goal_.call_goal(gl);
    std::vector<const resolution_lineage*> options = find_options_.find_options(gl);
    if (options.empty()) {
        const bool conflict = detect_conflict_.detect(gl);
        DEBUG_ASSERT(conflict);
        return std::nullopt;
    }
    const resolution_lineage* chosen = choose_option_.choose_option(options);
    activate_candidate_.activate(chosen);
    const pns_path* node = advance_.advance(chosen);
    if (options.size() >= 2)
        increment_decision_count_.increment();
    options.push_back(make_resolution_lineage_.make_resolution_lineage(gl, k_awaited_rule_id));
    record_turn_.record_turn(node, pns_turn_record{
        .options = options,
        .turn_count = get_solver_frame_depth_.solver_frame_depth() - 1,
        .decision_count = get_decision_count_.count()});
    return chosen;
}

#undef PNS_ANSWER_TURN_TAKER
#undef PNS_ANSWER_TURN_TAKER_TEMPLATE

#endif
