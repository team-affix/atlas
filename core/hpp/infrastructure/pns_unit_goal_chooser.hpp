#ifndef PNS_UNIT_GOAL_CHOOSER_HPP
#define PNS_UNIT_GOAL_CHOOSER_HPP

#include <optional>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the oldest unit goal, resolved as a unit goal. Chooses nothing when there is no unit goal.
template<typename IFindOldestUnitGoal>
struct pns_unit_goal_chooser {
    pns_unit_goal_chooser(IFindOldestUnitGoal& find_oldest_unit_goal);
    std::optional<pns_goal_choice> choose_goal();

private:
    IFindOldestUnitGoal& find_oldest_unit_goal_;
};

#define PNS_UNIT_GOAL_CHOOSER_TEMPLATE template<typename IFindOldestUnitGoal>
#define PNS_UNIT_GOAL_CHOOSER          pns_unit_goal_chooser<IFindOldestUnitGoal>

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
PNS_UNIT_GOAL_CHOOSER::pns_unit_goal_chooser(IFindOldestUnitGoal& find_oldest_unit_goal)
    : find_oldest_unit_goal_(find_oldest_unit_goal) {}

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_UNIT_GOAL_CHOOSER::choose_goal() {
    const std::optional<const goal_lineage*> unit_goal = find_oldest_unit_goal_.oldest();
    if (!unit_goal.has_value())
        return std::nullopt;
    return pns_goal_choice{.goal = unit_goal.value(), .unit = true};
}

#undef PNS_UNIT_GOAL_CHOOSER
#undef PNS_UNIT_GOAL_CHOOSER_TEMPLATE

#endif
