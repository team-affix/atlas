#ifndef PNS_TURN_GOAL_CHOOSER_HPP
#define PNS_TURN_GOAL_CHOOSER_HPP

#include <optional>
#include "value_objects/pns_goal_choice.hpp"

// Chooses the goal the injected turn chooser picks, to take the next turn. It always chooses one.
template<typename IChooseTurnGoal>
struct pns_turn_goal_chooser {
    pns_turn_goal_chooser(const IChooseTurnGoal& choose_turn_goal);
    std::optional<pns_goal_choice> choose_goal();

private:
    const IChooseTurnGoal& choose_turn_goal_;
};

#define PNS_TURN_GOAL_CHOOSER_TEMPLATE template<typename IChooseTurnGoal>
#define PNS_TURN_GOAL_CHOOSER          pns_turn_goal_chooser<IChooseTurnGoal>

PNS_TURN_GOAL_CHOOSER_TEMPLATE
PNS_TURN_GOAL_CHOOSER::pns_turn_goal_chooser(const IChooseTurnGoal& choose_turn_goal)
    : choose_turn_goal_(choose_turn_goal) {}

PNS_TURN_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_TURN_GOAL_CHOOSER::choose_goal() {
    return pns_goal_choice{.goal = choose_turn_goal_.choose_goal(), .unit = false};
}

#undef PNS_TURN_GOAL_CHOOSER
#undef PNS_TURN_GOAL_CHOOSER_TEMPLATE

#endif
