#ifndef PNS_OLDEST_UNIT_GOAL_FINDER_HPP
#define PNS_OLDEST_UNIT_GOAL_FINDER_HPP

#include <optional>
#include "value_objects/lineage.hpp"

// Finds the oldest pending unit goal that is still active, and leaves it pending. Pending unit goals that are no
// longer active, having been resolved some other way, are taken out on the way to it.
template<typename IFindOldestUnitGoal, typename IPopUnitGoal, typename IIsActiveGoal>
struct pns_oldest_unit_goal_finder {
    pns_oldest_unit_goal_finder(const IFindOldestUnitGoal& find_oldest_unit_goal, IPopUnitGoal& pop_unit_goal,
                                const IIsActiveGoal& is_active_goal);
    std::optional<const goal_lineage*> find_unit_goal();

private:
    const IFindOldestUnitGoal& find_oldest_unit_goal_;
    IPopUnitGoal& pop_unit_goal_;
    const IIsActiveGoal& is_active_goal_;
};

#define PNS_OLDEST_UNIT_GOAL_FINDER_TEMPLATE \
    template<typename IFindOldestUnitGoal, typename IPopUnitGoal, typename IIsActiveGoal>
#define PNS_OLDEST_UNIT_GOAL_FINDER pns_oldest_unit_goal_finder<IFindOldestUnitGoal, IPopUnitGoal, IIsActiveGoal>

PNS_OLDEST_UNIT_GOAL_FINDER_TEMPLATE
PNS_OLDEST_UNIT_GOAL_FINDER::pns_oldest_unit_goal_finder(const IFindOldestUnitGoal& find_oldest_unit_goal,
                                                         IPopUnitGoal& pop_unit_goal,
                                                         const IIsActiveGoal& is_active_goal)
    : find_oldest_unit_goal_(find_oldest_unit_goal)
    , pop_unit_goal_(pop_unit_goal)
    , is_active_goal_(is_active_goal) {}

PNS_OLDEST_UNIT_GOAL_FINDER_TEMPLATE
std::optional<const goal_lineage*> PNS_OLDEST_UNIT_GOAL_FINDER::find_unit_goal() {
    while (true) {
        const std::optional<const goal_lineage*> oldest = find_oldest_unit_goal_.find_oldest();
        if (!oldest.has_value())
            return std::nullopt;
        if (is_active_goal_.is_active_goal(oldest.value()))
            return oldest;
        pop_unit_goal_.pop();
    }
}

#undef PNS_OLDEST_UNIT_GOAL_FINDER
#undef PNS_OLDEST_UNIT_GOAL_FINDER_TEMPLATE

#endif
