#ifndef PNS_GUIDED_GOAL_TRY_CHOOSER_HPP
#define PNS_GUIDED_GOAL_TRY_CHOOSER_HPP

#include <optional>
#include "value_objects/pns_goal_choice.hpp"

// Chooses the goal the guides name to take the next turn: of the goals the guides match, the one the injected turn
// chooser picks. Chooses nothing, and does not ask the turn chooser, when the guides match no goal.
template<typename IMatchGuides, typename IChooseTurnGoal>
struct pns_guided_goal_try_chooser {
    pns_guided_goal_try_chooser(IMatchGuides& match_guides, const IChooseTurnGoal& choose_turn_goal);
    std::optional<pns_goal_choice> try_choose_goal();

private:
    IMatchGuides& match_guides_;
    const IChooseTurnGoal& choose_turn_goal_;
};

#define PNS_GUIDED_GOAL_TRY_CHOOSER_TEMPLATE template<typename IMatchGuides, typename IChooseTurnGoal>
#define PNS_GUIDED_GOAL_TRY_CHOOSER          pns_guided_goal_try_chooser<IMatchGuides, IChooseTurnGoal>

PNS_GUIDED_GOAL_TRY_CHOOSER_TEMPLATE
PNS_GUIDED_GOAL_TRY_CHOOSER::pns_guided_goal_try_chooser(IMatchGuides& match_guides, const IChooseTurnGoal& choose_turn_goal)
    : match_guides_(match_guides)
    , choose_turn_goal_(choose_turn_goal) {}

PNS_GUIDED_GOAL_TRY_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_GUIDED_GOAL_TRY_CHOOSER::try_choose_goal() {
    if (!match_guides_.match_guides())
        return std::nullopt;
    return pns_goal_choice{.goal = choose_turn_goal_.choose_goal(), .unit = false};
}

#undef PNS_GUIDED_GOAL_TRY_CHOOSER
#undef PNS_GUIDED_GOAL_TRY_CHOOSER_TEMPLATE

#endif
