#ifndef GUIDED_GOAL_LISTER_HPP
#define GUIDED_GOAL_LISTER_HPP

#include <set>
#include "value_objects/guide.hpp"
#include "value_objects/lineage.hpp"

// Finds the active goals the guides name: the ones matched by the first guide that matches any. match_guides() asks
// the guides and says whether any goal was matched; list_active_goals() then lists the goals of the last asking, and
// none if no guide matched.
template<typename IListActiveGoals, typename IListGuides, typename IMatchGuide>
struct guided_goal_lister {
    guided_goal_lister(const IListActiveGoals& list_active_goals, const IListGuides& list_guides,
                       IMatchGuide& match_guide);
    bool match_guides();
    const std::set<const goal_lineage*>& list_active_goals() const;

private:
    const IListActiveGoals& list_active_goals_;
    const IListGuides& list_guides_;
    IMatchGuide& match_guide_;
    std::set<const goal_lineage*> matching_;
};

#define GUIDED_GOAL_LISTER_TEMPLATE template<typename IListActiveGoals, typename IListGuides, typename IMatchGuide>
#define GUIDED_GOAL_LISTER          guided_goal_lister<IListActiveGoals, IListGuides, IMatchGuide>

GUIDED_GOAL_LISTER_TEMPLATE
GUIDED_GOAL_LISTER::guided_goal_lister(const IListActiveGoals& list_active_goals, const IListGuides& list_guides,
                                       IMatchGuide& match_guide)
    : list_active_goals_(list_active_goals)
    , list_guides_(list_guides)
    , match_guide_(match_guide)
    , matching_() {}

GUIDED_GOAL_LISTER_TEMPLATE
bool GUIDED_GOAL_LISTER::match_guides() {
    const std::set<const goal_lineage*>& goals = list_active_goals_.list_active_goals();
    matching_.clear();
    for (const guide& tried : list_guides_.list_guides()) {
        for (const goal_lineage* gl : goals) {
            if (match_guide_.matches(tried, gl))
                matching_.insert(gl);
        }
        if (!matching_.empty())
            return true;
    }
    return false;
}

GUIDED_GOAL_LISTER_TEMPLATE
const std::set<const goal_lineage*>& GUIDED_GOAL_LISTER::list_active_goals() const {
    return matching_;
}

#undef GUIDED_GOAL_LISTER
#undef GUIDED_GOAL_LISTER_TEMPLATE

#endif
