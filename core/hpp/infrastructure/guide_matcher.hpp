#ifndef GUIDE_MATCHER_HPP
#define GUIDE_MATCHER_HPP

#include <algorithm>
#include <optional>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "value_objects/guide.hpp"
#include "value_objects/lineage.hpp"

// Tells whether a guide matches a goal: the goal has the guide's shape, and each companion matches an active goal of
// its own, with the guide's variables standing for the same terms throughout.
template<typename IListActiveGoals, typename IGetGoalExpr, typename ITryMatch>
struct guide_matcher {
    guide_matcher(const IListActiveGoals& list_active_goals, const IGetGoalExpr& get_goal_expr,
                  const ITryMatch& try_match);
    bool matches(const guide& tried, const goal_lineage* gl) const;

private:
    using matched_t = std::vector<std::optional<framed_expr>>;
    using goals_t   = std::vector<const goal_lineage*>;

    bool match_companions(const guide& tried, const matched_t& matched, goals_t& taken) const;

    const IListActiveGoals& list_active_goals_;
    const IGetGoalExpr& get_goal_expr_;
    const ITryMatch& try_match_;
};

#define GUIDE_MATCHER_TEMPLATE template<typename IListActiveGoals, typename IGetGoalExpr, typename ITryMatch>
#define GUIDE_MATCHER          guide_matcher<IListActiveGoals, IGetGoalExpr, ITryMatch>

GUIDE_MATCHER_TEMPLATE
GUIDE_MATCHER::guide_matcher(const IListActiveGoals& list_active_goals, const IGetGoalExpr& get_goal_expr,
                             const ITryMatch& try_match)
    : list_active_goals_(list_active_goals)
    , get_goal_expr_(get_goal_expr)
    , try_match_(try_match) {}

GUIDE_MATCHER_TEMPLATE
bool GUIDE_MATCHER::matches(const guide& tried, const goal_lineage* gl) const {
    matched_t matched(tried.var_count);
    if (!try_match_.try_match(tried.goal, get_goal_expr_.get(gl), matched))
        return false;
    goals_t taken{gl};
    return match_companions(tried, matched, taken);
}

// taken holds the goal and the goals of the companions matched so far, so the next companion is known from its size.
GUIDE_MATCHER_TEMPLATE
bool GUIDE_MATCHER::match_companions(const guide& tried, const matched_t& matched, goals_t& taken) const {
    const size_t companion_index = taken.size() - 1;
    if (companion_index == tried.companions.size())
        return true;
    for (const goal_lineage* gl : list_active_goals_.list_active_goals()) {
        const bool already_taken = std::find(taken.begin(), taken.end(), gl) != taken.end();
        if (already_taken)
            continue;
        matched_t extended = matched;
        if (!try_match_.try_match(tried.companions[companion_index], get_goal_expr_.get(gl), extended))
            continue;
        taken.push_back(gl);
        const bool rest_matched = match_companions(tried, extended, taken);
        taken.pop_back();
        if (rest_matched)
            return true;
    }
    return false;
}

#undef GUIDE_MATCHER
#undef GUIDE_MATCHER_TEMPLATE

#endif
