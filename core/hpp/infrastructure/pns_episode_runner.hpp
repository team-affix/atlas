#ifndef PNS_EPISODE_RUNNER_HPP
#define PNS_EPISODE_RUNNER_HPP

#include <optional>
#include "value_objects/elimination_result.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/sim_termination.hpp"

// Runs one episode from wherever the search stands, until the goals are solved, a goal is in conflict, or the
// budget for new territory is spent before a resolution. At each step the injected chooser names the goal to resolve
// and whether it is a unit goal: a unit goal is resolved through its one candidate, any other goal takes its turn.
// Each resolution advances the path and records its reasons, then
// unification eliminates candidates, and the resolution activates its subgoals.
template<typename IResetBudget,
         typename IDetectSolution,
         typename ICheckBudgetSpent,
         typename IChooseGoal,
         typename IGetUnitResolution,
         typename IAdvance,
         typename ITakeTurn,
         typename IGetCurrentPath,
         typename IRecordResolution,
         typename IConstrain,
         typename IRoute,
         typename IDetectConflict,
         typename IDetectUnitGoal,
         typename IPushUnitGoal,
         typename IResolve>
struct pns_episode_runner {
    pns_episode_runner(IResetBudget& reset_budget,
                       IDetectSolution& detect_solution,
                       ICheckBudgetSpent& check_budget_spent,
                       IChooseGoal& choose_goal,
                       IGetUnitResolution& get_unit_resolution,
                       IAdvance& advance,
                       ITakeTurn& take_turn,
                       IGetCurrentPath& get_current_path,
                       IRecordResolution& record_resolution,
                       IConstrain& constrain,
                       IRoute& route,
                       IDetectConflict& detect_conflict,
                       IDetectUnitGoal& detect_unit_goal,
                       IPushUnitGoal& push_unit_goal,
                       IResolve& resolve);
    sim_termination run();

private:
    IResetBudget& reset_budget_;
    IDetectSolution& detect_solution_;
    ICheckBudgetSpent& check_budget_spent_;
    IChooseGoal& choose_goal_;
    IGetUnitResolution& get_unit_resolution_;
    IAdvance& advance_;
    ITakeTurn& take_turn_;
    IGetCurrentPath& get_current_path_;
    IRecordResolution& record_resolution_;
    IConstrain& constrain_;
    IRoute& route_;
    IDetectConflict& detect_conflict_;
    IDetectUnitGoal& detect_unit_goal_;
    IPushUnitGoal& push_unit_goal_;
    IResolve& resolve_;
};

#define PNS_EPISODE_RUNNER_TEMPLATE \
    template<typename IResetBudget, typename IDetectSolution, typename ICheckBudgetSpent, typename IChooseGoal, \
             typename IGetUnitResolution, typename IAdvance, typename ITakeTurn, typename IGetCurrentPath, \
             typename IRecordResolution, typename IConstrain, typename IRoute, typename IDetectConflict, \
             typename IDetectUnitGoal, typename IPushUnitGoal, typename IResolve>
#define PNS_EPISODE_RUNNER \
    pns_episode_runner<IResetBudget, IDetectSolution, ICheckBudgetSpent, IChooseGoal, IGetUnitResolution, \
                       IAdvance, ITakeTurn, IGetCurrentPath, IRecordResolution, IConstrain, IRoute, \
                       IDetectConflict, IDetectUnitGoal, IPushUnitGoal, IResolve>

PNS_EPISODE_RUNNER_TEMPLATE
PNS_EPISODE_RUNNER::pns_episode_runner(IResetBudget& reset_budget,
                                           IDetectSolution& detect_solution,
                                           ICheckBudgetSpent& check_budget_spent,
                                           IChooseGoal& choose_goal,
                                           IGetUnitResolution& get_unit_resolution,
                                           IAdvance& advance,
                                           ITakeTurn& take_turn,
                                           IGetCurrentPath& get_current_path,
                                           IRecordResolution& record_resolution,
                                           IConstrain& constrain,
                                           IRoute& route,
                                           IDetectConflict& detect_conflict,
                                           IDetectUnitGoal& detect_unit_goal,
                                           IPushUnitGoal& push_unit_goal,
                                           IResolve& resolve)
    : reset_budget_(reset_budget)
    , detect_solution_(detect_solution)
    , check_budget_spent_(check_budget_spent)
    , choose_goal_(choose_goal)
    , get_unit_resolution_(get_unit_resolution)
    , advance_(advance)
    , take_turn_(take_turn)
    , get_current_path_(get_current_path)
    , record_resolution_(record_resolution)
    , constrain_(constrain)
    , route_(route)
    , detect_conflict_(detect_conflict)
    , detect_unit_goal_(detect_unit_goal)
    , push_unit_goal_(push_unit_goal)
    , resolve_(resolve) {}

PNS_EPISODE_RUNNER_TEMPLATE
sim_termination PNS_EPISODE_RUNNER::run() {
    reset_budget_.reset();
    while (true) {
        if (detect_solution_.detect())
            return sim_termination::solved;
        if (check_budget_spent_.is_spent())
            return sim_termination::depth_exceeded;

        const resolution_lineage* rl = nullptr;
        const pns_goal_choice choice = choose_goal_.choose_goal();
        if (choice.unit) {
            rl = get_unit_resolution_.get(choice.goal);
            advance_.advance(rl);
        } else {
            const std::optional<const resolution_lineage*> turn = take_turn_.take_turn(choice.goal);
            if (!turn.has_value())
                return sim_termination::conflicted;
            rl = turn.value();
        }
        record_resolution_.record_resolution(rl, get_current_path_.current());

        auto eliminations = constrain_.constrain(rl);
        while (!eliminations.done()) {
            eliminations.resume();
            if (!eliminations.has_yield())
                continue;
            const resolution_lineage* eliminated = eliminations.consume_yield();
            if (route_.route(eliminated) != elimination_result::eliminated)
                continue;
            const goal_lineage* gl = eliminated->parent;
            if (detect_conflict_.detect(gl))
                return sim_termination::conflicted;
            if (detect_unit_goal_.detect(gl))
                push_unit_goal_.push(gl);
        }
        if (!resolve_.resolve(rl))
            return sim_termination::conflicted;
    }
}

#undef PNS_EPISODE_RUNNER
#undef PNS_EPISODE_RUNNER_TEMPLATE

#endif
