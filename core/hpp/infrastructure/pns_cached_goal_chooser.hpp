#ifndef PNS_CACHED_GOAL_CHOOSER_HPP
#define PNS_CACHED_GOAL_CHOOSER_HPP

#include "value_objects/pns_goal_choice.hpp"
#include "value_objects/pns_path.hpp"

// Chooses the goal to resolve next at the current path through a cache. A choice already stored for the path is
// returned as it is; otherwise the injected chooser makes it, and it is stored for the path before it is returned.
// So the goal resolved next at a path depends only on the path, however the choice was first made.
template<typename IGetCurrentPath, typename IFindGoalChoice, typename IChooseGoal, typename IStoreGoalChoice>
struct pns_cached_goal_chooser {
    pns_cached_goal_chooser(const IGetCurrentPath& get_current_path,
                            const IFindGoalChoice& find_goal_choice,
                            IChooseGoal& choose_goal,
                            IStoreGoalChoice& store_goal_choice);
    pns_goal_choice choose_goal();

private:
    const IGetCurrentPath& get_current_path_;
    const IFindGoalChoice& find_goal_choice_;
    IChooseGoal& choose_goal_;
    IStoreGoalChoice& store_goal_choice_;
};

#define PNS_CACHED_GOAL_CHOOSER_TEMPLATE \
    template<typename IGetCurrentPath, typename IFindGoalChoice, typename IChooseGoal, typename IStoreGoalChoice>
#define PNS_CACHED_GOAL_CHOOSER \
    pns_cached_goal_chooser<IGetCurrentPath, IFindGoalChoice, IChooseGoal, IStoreGoalChoice>

PNS_CACHED_GOAL_CHOOSER_TEMPLATE
PNS_CACHED_GOAL_CHOOSER::pns_cached_goal_chooser(const IGetCurrentPath& get_current_path,
                                                 const IFindGoalChoice& find_goal_choice,
                                                 IChooseGoal& choose_goal,
                                                 IStoreGoalChoice& store_goal_choice)
    : get_current_path_(get_current_path)
    , find_goal_choice_(find_goal_choice)
    , choose_goal_(choose_goal)
    , store_goal_choice_(store_goal_choice) {}

PNS_CACHED_GOAL_CHOOSER_TEMPLATE
pns_goal_choice PNS_CACHED_GOAL_CHOOSER::choose_goal() {
    const pns_path* path = get_current_path_.current();
    const pns_goal_choice* cached = find_goal_choice_.find_goal_choice(path);
    if (cached != nullptr)
        return *cached;
    const pns_goal_choice choice = choose_goal_.choose_goal();
    store_goal_choice_.store_goal_choice(path, choice);
    return choice;
}

#undef PNS_CACHED_GOAL_CHOOSER
#undef PNS_CACHED_GOAL_CHOOSER_TEMPLATE

#endif
