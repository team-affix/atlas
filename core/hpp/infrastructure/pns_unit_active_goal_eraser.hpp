#ifndef PNS_UNIT_ACTIVE_GOAL_ERASER_HPP
#define PNS_UNIT_ACTIVE_GOAL_ERASER_HPP

#include "value_objects/lineage.hpp"

// Erases a goal from the active goals, and then from the unit goals if it is one, so that no goal stays a unit goal
// once it is resolved.
template<typename IEraseActiveGoal, typename IEraseUnitGoal>
struct pns_unit_active_goal_eraser {
    pns_unit_active_goal_eraser(IEraseActiveGoal& erase_active_goal, IEraseUnitGoal& erase_unit_goal);
    void erase_active_goal(const goal_lineage* gl);

private:
    IEraseActiveGoal& erase_active_goal_;
    IEraseUnitGoal& erase_unit_goal_;
};

#define PNS_UNIT_ACTIVE_GOAL_ERASER_TEMPLATE template<typename IEraseActiveGoal, typename IEraseUnitGoal>
#define PNS_UNIT_ACTIVE_GOAL_ERASER          pns_unit_active_goal_eraser<IEraseActiveGoal, IEraseUnitGoal>

PNS_UNIT_ACTIVE_GOAL_ERASER_TEMPLATE
PNS_UNIT_ACTIVE_GOAL_ERASER::pns_unit_active_goal_eraser(IEraseActiveGoal& erase_active_goal,
                                                         IEraseUnitGoal& erase_unit_goal)
    : erase_active_goal_(erase_active_goal)
    , erase_unit_goal_(erase_unit_goal) {}

PNS_UNIT_ACTIVE_GOAL_ERASER_TEMPLATE
void PNS_UNIT_ACTIVE_GOAL_ERASER::erase_active_goal(const goal_lineage* gl) {
    erase_active_goal_.erase_active_goal(gl);
    erase_unit_goal_.try_erase(gl);
}

#undef PNS_UNIT_ACTIVE_GOAL_ERASER
#undef PNS_UNIT_ACTIVE_GOAL_ERASER_TEMPLATE

#endif
