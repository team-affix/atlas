#ifndef PNS_GUIDED_GOAL_CHOOSER_HPP
#define PNS_GUIDED_GOAL_CHOOSER_HPP

#include <optional>
#include <set>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_goal_choice.hpp"

// Chooses the goal the guides name to take the next turn. The goals the guides name are put on the shortlist, and the
// injected turn chooser, which picks among the shortlist, picks one. Chooses nothing, and asks neither, when the
// guides name no goal.
template<typename IListGuidedGoals, typename IAssignShortlist, typename IChooseTurnGoal>
struct pns_guided_goal_chooser {
    pns_guided_goal_chooser(IListGuidedGoals& list_guided_goals, IAssignShortlist& assign_shortlist,
                            const IChooseTurnGoal& choose_turn_goal);
    std::optional<pns_goal_choice> choose_goal();

private:
    IListGuidedGoals& list_guided_goals_;
    IAssignShortlist& assign_shortlist_;
    const IChooseTurnGoal& choose_turn_goal_;
};

#define PNS_GUIDED_GOAL_CHOOSER_TEMPLATE \
    template<typename IListGuidedGoals, typename IAssignShortlist, typename IChooseTurnGoal>
#define PNS_GUIDED_GOAL_CHOOSER pns_guided_goal_chooser<IListGuidedGoals, IAssignShortlist, IChooseTurnGoal>

PNS_GUIDED_GOAL_CHOOSER_TEMPLATE
PNS_GUIDED_GOAL_CHOOSER::pns_guided_goal_chooser(IListGuidedGoals& list_guided_goals,
                                                 IAssignShortlist& assign_shortlist,
                                                 const IChooseTurnGoal& choose_turn_goal)
    : list_guided_goals_(list_guided_goals)
    , assign_shortlist_(assign_shortlist)
    , choose_turn_goal_(choose_turn_goal) {}

PNS_GUIDED_GOAL_CHOOSER_TEMPLATE
std::optional<pns_goal_choice> PNS_GUIDED_GOAL_CHOOSER::choose_goal() {
    const std::set<const goal_lineage*>& guided_goals = list_guided_goals_.list_guided_goals();
    if (guided_goals.empty())
        return std::nullopt;
    assign_shortlist_.assign_goals(guided_goals);
    return pns_goal_choice{.goal = choose_turn_goal_.choose_goal(), .unit = false};
}

#undef PNS_GUIDED_GOAL_CHOOSER
#undef PNS_GUIDED_GOAL_CHOOSER_TEMPLATE

#endif
