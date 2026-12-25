#ifndef PNS_ACTIVE_UNIT_GOAL_POPPER_HPP
#define PNS_ACTIVE_UNIT_GOAL_POPPER_HPP

#include <optional>
#include "value_objects/lineage.hpp"

// Pops the next pending unit goal that is still active. A unit goal can be resolved while it is still pending, when a
// cached goal choice names it, so goals no longer active are popped and passed over.
template<typename IPopUnitGoal, typename IIsActiveGoal>
struct pns_active_unit_goal_popper {
    pns_active_unit_goal_popper(IPopUnitGoal& pop_unit_goal, const IIsActiveGoal& is_active_goal);
    std::optional<const goal_lineage*> pop();

private:
    IPopUnitGoal& pop_unit_goal_;
    const IIsActiveGoal& is_active_goal_;
};

#define PNS_ACTIVE_UNIT_GOAL_POPPER_TEMPLATE template<typename IPopUnitGoal, typename IIsActiveGoal>
#define PNS_ACTIVE_UNIT_GOAL_POPPER          pns_active_unit_goal_popper<IPopUnitGoal, IIsActiveGoal>

PNS_ACTIVE_UNIT_GOAL_POPPER_TEMPLATE
PNS_ACTIVE_UNIT_GOAL_POPPER::pns_active_unit_goal_popper(IPopUnitGoal& pop_unit_goal,
                                                         const IIsActiveGoal& is_active_goal)
    : pop_unit_goal_(pop_unit_goal)
    , is_active_goal_(is_active_goal) {}

PNS_ACTIVE_UNIT_GOAL_POPPER_TEMPLATE
std::optional<const goal_lineage*> PNS_ACTIVE_UNIT_GOAL_POPPER::pop() {
    while (true) {
        const std::optional<const goal_lineage*> unit_goal = pop_unit_goal_.pop();
        if (!unit_goal.has_value())
            return std::nullopt;
        if (!is_active_goal_.is_active_goal(unit_goal.value()))
            continue;
        return unit_goal;
    }
}

#undef PNS_ACTIVE_UNIT_GOAL_POPPER
#undef PNS_ACTIVE_UNIT_GOAL_POPPER_TEMPLATE

#endif
