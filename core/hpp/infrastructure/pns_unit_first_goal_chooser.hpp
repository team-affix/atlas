#ifndef PNS_UNIT_FIRST_GOAL_CHOOSER_HPP
#define PNS_UNIT_FIRST_GOAL_CHOOSER_HPP

#include <optional>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the goal to resolve next: a pending unit goal if there is one, resolved as a unit goal; otherwise the goal
// the injected turn chooser picks, which takes its turn.
template<typename IPopUnitGoal, typename IChooseTurnGoal>
struct pns_unit_first_goal_chooser {
    pns_unit_first_goal_chooser(IPopUnitGoal& pop_unit_goal, const IChooseTurnGoal& choose_turn_goal);
    pns_goal_choice choose_goal();

private:
    IPopUnitGoal& pop_unit_goal_;
    const IChooseTurnGoal& choose_turn_goal_;
};

#define PNS_UNIT_FIRST_GOAL_CHOOSER_TEMPLATE template<typename IPopUnitGoal, typename IChooseTurnGoal>
#define PNS_UNIT_FIRST_GOAL_CHOOSER          pns_unit_first_goal_chooser<IPopUnitGoal, IChooseTurnGoal>

PNS_UNIT_FIRST_GOAL_CHOOSER_TEMPLATE
PNS_UNIT_FIRST_GOAL_CHOOSER::pns_unit_first_goal_chooser(IPopUnitGoal& pop_unit_goal,
                                                         const IChooseTurnGoal& choose_turn_goal)
    : pop_unit_goal_(pop_unit_goal)
    , choose_turn_goal_(choose_turn_goal) {}

PNS_UNIT_FIRST_GOAL_CHOOSER_TEMPLATE
pns_goal_choice PNS_UNIT_FIRST_GOAL_CHOOSER::choose_goal() {
    const std::optional<const goal_lineage*> unit_goal = pop_unit_goal_.pop();
    if (unit_goal.has_value())
        return pns_goal_choice{.goal = unit_goal.value(), .unit = true};
    return pns_goal_choice{.goal = choose_turn_goal_.choose_goal(), .unit = false};
}

#undef PNS_UNIT_FIRST_GOAL_CHOOSER
#undef PNS_UNIT_FIRST_GOAL_CHOOSER_TEMPLATE

#endif
