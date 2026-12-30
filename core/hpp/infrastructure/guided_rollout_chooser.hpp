#ifndef GUIDED_ROLLOUT_CHOOSER_HPP
#define GUIDED_ROLLOUT_CHOOSER_HPP

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/mcts_choice.hpp"
#include "debug_assert.hpp"

// Chooses the candidate that resolves the current goal during a rollout: the guide's candidate, or the injected
// rollout's if the guide leaves it. A prefix-nogood solver asks its tree only about rules, so the goal they are for is
// the one already chosen at the current path. Throws if the guide's candidate was not offered.
template<typename ITryChooseCandidate, typename IMakeSolverView, typename IGetCurrentPath, typename IFindGoalChoice,
         typename IRolloutChoose>
struct guided_rollout_chooser {
    guided_rollout_chooser(ITryChooseCandidate& try_choose_candidate,
                           const IMakeSolverView& make_solver_view,
                           const IGetCurrentPath& get_current_path,
                           const IFindGoalChoice& find_goal_choice,
                           IRolloutChoose& rollout_choose);
    mcts_choice rollout_choose(const std::vector<mcts_choice>& get_choice_count,
                               const std::vector<mcts_choice>& get_choice_at);

private:
    ITryChooseCandidate& try_choose_candidate_;
    const IMakeSolverView& make_solver_view_;
    const IGetCurrentPath& get_current_path_;
    const IFindGoalChoice& find_goal_choice_;
    IRolloutChoose& rollout_choose_;
};

#define GUIDED_ROLLOUT_CHOOSER_TEMPLATE \
    template<typename ITryChooseCandidate, typename IMakeSolverView, typename IGetCurrentPath, \
             typename IFindGoalChoice, typename IRolloutChoose>
#define GUIDED_ROLLOUT_CHOOSER \
    guided_rollout_chooser<ITryChooseCandidate, IMakeSolverView, IGetCurrentPath, IFindGoalChoice, IRolloutChoose>

GUIDED_ROLLOUT_CHOOSER_TEMPLATE
GUIDED_ROLLOUT_CHOOSER::guided_rollout_chooser(ITryChooseCandidate& try_choose_candidate,
                                               const IMakeSolverView& make_solver_view,
                                               const IGetCurrentPath& get_current_path,
                                               const IFindGoalChoice& find_goal_choice,
                                               IRolloutChoose& rollout_choose)
    : try_choose_candidate_(try_choose_candidate)
    , make_solver_view_(make_solver_view)
    , get_current_path_(get_current_path)
    , find_goal_choice_(find_goal_choice)
    , rollout_choose_(rollout_choose) {}

GUIDED_ROLLOUT_CHOOSER_TEMPLATE
mcts_choice GUIDED_ROLLOUT_CHOOSER::rollout_choose(const std::vector<mcts_choice>& get_choice_count,
                                                   const std::vector<mcts_choice>& get_choice_at) {
    const auto* goal_choice = find_goal_choice_.find_goal_choice(get_current_path_.current());
    DEBUG_ASSERT(goal_choice != nullptr);
    std::vector<rule_id> candidates;
    candidates.reserve(get_choice_count.size());
    for (const mcts_choice& choice : get_choice_at)
        candidates.push_back(std::get<rule_id>(choice));

    const std::optional<rule_id> guided =
        try_choose_candidate_.try_choose_candidate(make_solver_view_.make(), goal_choice->goal, candidates);
    if (!guided.has_value())
        return rollout_choose_.rollout_choose(get_choice_count, get_choice_at);
    if (std::find(candidates.begin(), candidates.end(), guided.value()) == candidates.end())
        throw std::runtime_error("the guide chose candidate " + std::to_string(guided.value())
                                 + ", which it was not offered");
    return guided.value();
}

#undef GUIDED_ROLLOUT_CHOOSER
#undef GUIDED_ROLLOUT_CHOOSER_TEMPLATE

#endif
