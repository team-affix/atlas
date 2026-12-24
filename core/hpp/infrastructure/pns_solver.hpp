#ifndef PNS_SOLVER_HPP
#define PNS_SOLVER_HPP

#include <cstddef>
#include <limits>
#include <optional>
#include "infrastructure/coroutine.hpp"
#include "value_objects/pns_conflict_set.hpp"
#include "value_objects/pns_path.hpp"
#include "value_objects/pns_turn_record.hpp"
#include "value_objects/sim_termination.hpp"

// The episode loop of a prefix-nogood solver. It activates the initial goals once, then runs episodes and yields how
// each ended. After a conflict it learns from the decisions the conflicting goal depends on; after a solution, from
// every decision on the path, so the same model is never reached again. It then retracts the decision learning
// returned, keeping the turns before it. An episode that spends its budget learns nothing and retracts only as far
// as the chooser does. The loop ends when learning finds the goals refuted.
template<typename IActivateInitialGoals,
         typename IRunEpisode,
         typename ICollectDecisions,
         typename IFindConflictGoal,
         typename IFindConflictSet,
         typename ILearnNogoods,
         typename IFindTurn,
         typename IGetSolutionReward,
         typename IGetConflictReward,
         typename IGetExhaustionReward,
         typename IRetract>
struct pns_solver {
    pns_solver(IActivateInitialGoals& activate_initial_goals,
               IRunEpisode& run_episode,
               ICollectDecisions& collect_decisions,
               IFindConflictGoal& find_conflict_goal,
               IFindConflictSet& find_conflict_set,
               ILearnNogoods& learn_nogoods,
               IFindTurn& find_turn,
               IGetSolutionReward& get_solution_reward,
               IGetConflictReward& get_conflict_reward,
               IGetExhaustionReward& get_exhaustion_reward,
               IRetract& retract);
    coroutine<sim_termination, void> solve();

private:
    IActivateInitialGoals& activate_initial_goals_;
    IRunEpisode& run_episode_;
    ICollectDecisions& collect_decisions_;
    IFindConflictGoal& find_conflict_goal_;
    IFindConflictSet& find_conflict_set_;
    ILearnNogoods& learn_nogoods_;
    IFindTurn& find_turn_;
    IGetSolutionReward& get_solution_reward_;
    IGetConflictReward& get_conflict_reward_;
    IGetExhaustionReward& get_exhaustion_reward_;
    IRetract& retract_;
};

#define PNS_SOLVER_TEMPLATE \
    template<typename IActivateInitialGoals, typename IRunEpisode, typename ICollectDecisions, \
             typename IFindConflictGoal, typename IFindConflictSet, typename ILearnNogoods, typename IFindTurn, \
             typename IGetSolutionReward, typename IGetConflictReward, typename IGetExhaustionReward, \
             typename IRetract>
#define PNS_SOLVER \
    pns_solver<IActivateInitialGoals, IRunEpisode, ICollectDecisions, IFindConflictGoal, IFindConflictSet, \
               ILearnNogoods, IFindTurn, IGetSolutionReward, IGetConflictReward, IGetExhaustionReward, IRetract>

PNS_SOLVER_TEMPLATE
PNS_SOLVER::pns_solver(IActivateInitialGoals& activate_initial_goals,
                           IRunEpisode& run_episode,
                           ICollectDecisions& collect_decisions,
                           IFindConflictGoal& find_conflict_goal,
                           IFindConflictSet& find_conflict_set,
                           ILearnNogoods& learn_nogoods,
                           IFindTurn& find_turn,
                           IGetSolutionReward& get_solution_reward,
                           IGetConflictReward& get_conflict_reward,
                           IGetExhaustionReward& get_exhaustion_reward,
                           IRetract& retract)
    : activate_initial_goals_(activate_initial_goals)
    , run_episode_(run_episode)
    , collect_decisions_(collect_decisions)
    , find_conflict_goal_(find_conflict_goal)
    , find_conflict_set_(find_conflict_set)
    , learn_nogoods_(learn_nogoods)
    , find_turn_(find_turn)
    , get_solution_reward_(get_solution_reward)
    , get_conflict_reward_(get_conflict_reward)
    , get_exhaustion_reward_(get_exhaustion_reward)
    , retract_(retract) {}

PNS_SOLVER_TEMPLATE
coroutine<sim_termination, void> PNS_SOLVER::solve() {
    if (!activate_initial_goals_.activate_initial_goals_and_candidates()) {
        co_yield sim_termination::conflicted;
        co_return;
    }

    const size_t no_turn_limit = std::numeric_limits<size_t>::max();
    while (true) {
        const sim_termination termination = run_episode_.run();
        co_yield termination;

        if (termination == sim_termination::depth_exceeded) {
            retract_.retract(get_exhaustion_reward_.exhaustion_reward(), no_turn_limit);
            continue;
        }

        const bool solved = termination == sim_termination::solved;
        const pns_conflict_set conflict_set = solved
            ? collect_decisions_.collect_decisions()
            : find_conflict_set_.find_conflict_set(find_conflict_goal_.find_conflict_goal());
        const std::optional<const pns_path*> retracted = learn_nogoods_.learn(conflict_set);
        if (!retracted.has_value())
            co_return;

        const double reward = solved
            ? get_solution_reward_.solution_reward()
            : get_conflict_reward_.conflict_reward(retracted.value());
        const pns_turn_record* retracted_turn = find_turn_.find_turn(retracted.value());
        retract_.retract(reward, retracted_turn->turn_count - 1);
    }
}

#undef PNS_SOLVER
#undef PNS_SOLVER_TEMPLATE

#endif
