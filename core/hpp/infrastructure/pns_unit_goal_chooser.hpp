#ifndef PNS_UNIT_GOAL_CHOOSER_HPP
#define PNS_UNIT_GOAL_CHOOSER_HPP

#include <optional>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the pending unit goal the injected finder finds, resolved as a unit goal. Chooses nothing when it finds
// none.
template<typename IFindUnitGoal>
struct pns_unit_goal_chooser {
    pns_unit_goal_chooser(IFindUnitGoal& find_unit_goal);
    std::optional<pns_goal_choice> choose_goal();

private:
    IFindUnitGoal& find_unit_goal_;
};

#define PNS_UNIT_GOAL_CHOOSER_TEMPLATE template<typename IFindUnitGoal>
#define PNS_UNIT_GOAL_CHOOSER          pns_unit_goal_chooser<IFindUnitGoal>

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
PNS_UNIT_GOAL_CHOOSER::pns_unit_goal_chooser(IFindUnitGoal& find_unit_goal)
    : find_unit_goal_(find_unit_goal) {}

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_UNIT_GOAL_CHOOSER::choose_goal() {
    const std::optional<const goal_lineage*> unit_goal = find_unit_goal_.find_unit_goal();
    if (!unit_goal.has_value())
        return std::nullopt;
    return pns_goal_choice{.goal = unit_goal.value(), .unit = true};
}

#undef PNS_UNIT_GOAL_CHOOSER
#undef PNS_UNIT_GOAL_CHOOSER_TEMPLATE

#endif
