#ifndef PNS_UNIT_GOAL_TRY_CHOOSER_HPP
#define PNS_UNIT_GOAL_TRY_CHOOSER_HPP

#include <optional>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the oldest pending unit goal, resolved as a unit goal. Chooses nothing when no unit goal is pending.
template<typename IPopUnitGoal>
struct pns_unit_goal_try_chooser {
    pns_unit_goal_try_chooser(IPopUnitGoal& pop_unit_goal);
    std::optional<pns_goal_choice> try_choose_goal();

private:
    IPopUnitGoal& pop_unit_goal_;
};

#define PNS_UNIT_GOAL_TRY_CHOOSER_TEMPLATE template<typename IPopUnitGoal>
#define PNS_UNIT_GOAL_TRY_CHOOSER          pns_unit_goal_try_chooser<IPopUnitGoal>

PNS_UNIT_GOAL_TRY_CHOOSER_TEMPLATE
PNS_UNIT_GOAL_TRY_CHOOSER::pns_unit_goal_try_chooser(IPopUnitGoal& pop_unit_goal)
    : pop_unit_goal_(pop_unit_goal) {}

PNS_UNIT_GOAL_TRY_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_UNIT_GOAL_TRY_CHOOSER::try_choose_goal() {
    const std::optional<const goal_lineage*> unit_goal = pop_unit_goal_.pop();
    if (!unit_goal.has_value())
        return std::nullopt;
    return pns_goal_choice{.goal = unit_goal.value(), .unit = true};
}

#undef PNS_UNIT_GOAL_TRY_CHOOSER
#undef PNS_UNIT_GOAL_TRY_CHOOSER_TEMPLATE

#endif
