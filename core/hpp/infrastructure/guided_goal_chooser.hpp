#ifndef GUIDED_GOAL_CHOOSER_HPP
#define GUIDED_GOAL_CHOOSER_HPP

#include <optional>
#include <stdexcept>
#include "value_objects/lineage.hpp"

// Chooses the goal that takes the next turn: the guide's goal, or the injected chooser's if the guide leaves it.
// Throws if the guide's goal is not active.
template<typename ITryChooseGoal, typename IMakeSolverView, typename IIsActiveGoal, typename IChooseGoal>
struct guided_goal_chooser {
    guided_goal_chooser(ITryChooseGoal& try_choose_goal,
                        const IMakeSolverView& make_solver_view,
                        const IIsActiveGoal& is_active_goal,
                        const IChooseGoal& choose_goal);
    const goal_lineage* choose_goal() const;

private:
    ITryChooseGoal& try_choose_goal_;
    const IMakeSolverView& make_solver_view_;
    const IIsActiveGoal& is_active_goal_;
    const IChooseGoal& choose_goal_;
};

#define GUIDED_GOAL_CHOOSER_TEMPLATE \
    template<typename ITryChooseGoal, typename IMakeSolverView, typename IIsActiveGoal, typename IChooseGoal>
#define GUIDED_GOAL_CHOOSER guided_goal_chooser<ITryChooseGoal, IMakeSolverView, IIsActiveGoal, IChooseGoal>

GUIDED_GOAL_CHOOSER_TEMPLATE
GUIDED_GOAL_CHOOSER::guided_goal_chooser(ITryChooseGoal& try_choose_goal,
                                         const IMakeSolverView& make_solver_view,
                                         const IIsActiveGoal& is_active_goal,
                                         const IChooseGoal& choose_goal)
    : try_choose_goal_(try_choose_goal)
    , make_solver_view_(make_solver_view)
    , is_active_goal_(is_active_goal)
    , choose_goal_(choose_goal) {}

GUIDED_GOAL_CHOOSER_TEMPLATE
const goal_lineage* GUIDED_GOAL_CHOOSER::choose_goal() const {
    const std::optional<const goal_lineage*> guided = try_choose_goal_.try_choose_goal(make_solver_view_.make());
    if (!guided.has_value())
        return choose_goal_.choose_goal();
    if (!is_active_goal_.is_active_goal(guided.value()))
        throw std::runtime_error("the guide chose a goal that is not active");
    return guided.value();
}

#undef GUIDED_GOAL_CHOOSER
#undef GUIDED_GOAL_CHOOSER_TEMPLATE

#endif
