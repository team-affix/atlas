#ifndef PNS_ACTIVE_UNIT_GOAL_PEEKER_HPP
#define PNS_ACTIVE_UNIT_GOAL_PEEKER_HPP

#include <optional>
#include "value_objects/lineage.hpp"

// Gives the oldest pending unit goal that is still active, and leaves it pending. Pending unit goals that are no
// longer active, having been resolved some other way, are taken out on the way to it.
template<typename IPeekUnitGoal, typename IPopUnitGoal, typename IIsActiveGoal>
struct pns_active_unit_goal_peeker {
    pns_active_unit_goal_peeker(const IPeekUnitGoal& peek_unit_goal, IPopUnitGoal& pop_unit_goal,
                                const IIsActiveGoal& is_active_goal);
    std::optional<const goal_lineage*> peek();

private:
    const IPeekUnitGoal& peek_unit_goal_;
    IPopUnitGoal& pop_unit_goal_;
    const IIsActiveGoal& is_active_goal_;
};

#define PNS_ACTIVE_UNIT_GOAL_PEEKER_TEMPLATE \
    template<typename IPeekUnitGoal, typename IPopUnitGoal, typename IIsActiveGoal>
#define PNS_ACTIVE_UNIT_GOAL_PEEKER pns_active_unit_goal_peeker<IPeekUnitGoal, IPopUnitGoal, IIsActiveGoal>

PNS_ACTIVE_UNIT_GOAL_PEEKER_TEMPLATE
PNS_ACTIVE_UNIT_GOAL_PEEKER::pns_active_unit_goal_peeker(const IPeekUnitGoal& peek_unit_goal,
                                                         IPopUnitGoal& pop_unit_goal,
                                                         const IIsActiveGoal& is_active_goal)
    : peek_unit_goal_(peek_unit_goal)
    , pop_unit_goal_(pop_unit_goal)
    , is_active_goal_(is_active_goal) {}

PNS_ACTIVE_UNIT_GOAL_PEEKER_TEMPLATE
std::optional<const goal_lineage*> PNS_ACTIVE_UNIT_GOAL_PEEKER::peek() {
    while (true) {
        const std::optional<const goal_lineage*> oldest = peek_unit_goal_.peek();
        if (!oldest.has_value())
            return std::nullopt;
        if (is_active_goal_.is_active_goal(oldest.value()))
            return oldest;
        pop_unit_goal_.pop();
    }
}

#undef PNS_ACTIVE_UNIT_GOAL_PEEKER
#undef PNS_ACTIVE_UNIT_GOAL_PEEKER_TEMPLATE

#endif
