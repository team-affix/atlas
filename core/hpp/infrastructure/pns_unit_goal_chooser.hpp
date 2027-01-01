#ifndef PNS_UNIT_GOAL_CHOOSER_HPP
#define PNS_UNIT_GOAL_CHOOSER_HPP

#include <optional>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the pending unit goal the injected peeker gives, resolved as a unit goal. Chooses nothing when it gives
// none.
template<typename IPeekUnitGoal>
struct pns_unit_goal_chooser {
    pns_unit_goal_chooser(IPeekUnitGoal& peek_unit_goal);
    std::optional<pns_goal_choice> choose_goal();

private:
    IPeekUnitGoal& peek_unit_goal_;
};

#define PNS_UNIT_GOAL_CHOOSER_TEMPLATE template<typename IPeekUnitGoal>
#define PNS_UNIT_GOAL_CHOOSER          pns_unit_goal_chooser<IPeekUnitGoal>

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
PNS_UNIT_GOAL_CHOOSER::pns_unit_goal_chooser(IPeekUnitGoal& peek_unit_goal)
    : peek_unit_goal_(peek_unit_goal) {}

PNS_UNIT_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_UNIT_GOAL_CHOOSER::choose_goal() {
    const std::optional<const goal_lineage*> unit_goal = peek_unit_goal_.peek();
    if (!unit_goal.has_value())
        return std::nullopt;
    return pns_goal_choice{.goal = unit_goal.value(), .unit = true};
}

#undef PNS_UNIT_GOAL_CHOOSER
#undef PNS_UNIT_GOAL_CHOOSER_TEMPLATE

#endif
