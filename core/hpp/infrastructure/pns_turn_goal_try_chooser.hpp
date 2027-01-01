#ifndef PNS_TURN_GOAL_TRY_CHOOSER_HPP
#define PNS_TURN_GOAL_TRY_CHOOSER_HPP

#include <optional>
#include "value_objects/pns_goal_choice.hpp"

// Chooses the goal the injected turn chooser picks, to take the next turn. It always chooses one.
template<typename IChooseTurnGoal>
struct pns_turn_goal_try_chooser {
    pns_turn_goal_try_chooser(const IChooseTurnGoal& choose_turn_goal);
    std::optional<pns_goal_choice> try_choose_goal();

private:
    const IChooseTurnGoal& choose_turn_goal_;
};

#define PNS_TURN_GOAL_TRY_CHOOSER_TEMPLATE template<typename IChooseTurnGoal>
#define PNS_TURN_GOAL_TRY_CHOOSER          pns_turn_goal_try_chooser<IChooseTurnGoal>

PNS_TURN_GOAL_TRY_CHOOSER_TEMPLATE
PNS_TURN_GOAL_TRY_CHOOSER::pns_turn_goal_try_chooser(const IChooseTurnGoal& choose_turn_goal)
    : choose_turn_goal_(choose_turn_goal) {}

PNS_TURN_GOAL_TRY_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_TURN_GOAL_TRY_CHOOSER::try_choose_goal() {
    return pns_goal_choice{.goal = choose_turn_goal_.choose_goal(), .unit = false};
}

#undef PNS_TURN_GOAL_TRY_CHOOSER
#undef PNS_TURN_GOAL_TRY_CHOOSER_TEMPLATE

#endif
