#ifndef GUIDE_MATCHER_HPP
#define GUIDE_MATCHER_HPP

#include <algorithm>
#include <optional>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "value_objects/guide.hpp"
#include "value_objects/lineage.hpp"

// Tells whether a guide matches a goal: the goal has the guide's shape, each companion matches an active goal of its
// own, with the guide's variables standing for the same exprs throughout, and the guard holds. A guard is evaluated in
// a frame of the guide's own, and what evaluating it bound and bumped is dropped before matches returns.
template<typename IListActiveGoals, typename IGetGoalExpr, typename ITryMatch, typename IBumpFrame,
         typename IBindPatternVariables, typename IHoldsAll, typename IClearBindings, typename IResetFrames>
struct guide_matcher {
    guide_matcher(const IListActiveGoals& list_active_goals, const IGetGoalExpr& get_goal_expr,
                  const ITryMatch& try_match, IBumpFrame& bump_frame,
                  IBindPatternVariables& bind_pattern_variables, IHoldsAll& holds_all,
                  IClearBindings& clear_bindings, IResetFrames& reset_frames);
    bool matches(const guide& tried, const goal_lineage* gl);

private:
    using matched_t = std::vector<std::optional<framed_expr>>;
    using goals_t   = std::vector<const goal_lineage*>;

    bool match_companions(const guide& tried, const matched_t& matched, goals_t& taken);

    const IListActiveGoals& list_active_goals_;
    const IGetGoalExpr& get_goal_expr_;
    const ITryMatch& try_match_;
    IBumpFrame& bump_frame_;
    IBindPatternVariables& bind_pattern_variables_;
    IHoldsAll& holds_all_;
    IClearBindings& clear_bindings_;
    IResetFrames& reset_frames_;
};

#define GUIDE_MATCHER_TEMPLATE \
    template<typename IListActiveGoals, typename IGetGoalExpr, typename ITryMatch, typename IBumpFrame, \
             typename IBindPatternVariables, typename IHoldsAll, typename IClearBindings, typename IResetFrames>
#define GUIDE_MATCHER \
    guide_matcher<IListActiveGoals, IGetGoalExpr, ITryMatch, IBumpFrame, IBindPatternVariables, IHoldsAll, \
                  IClearBindings, IResetFrames>

GUIDE_MATCHER_TEMPLATE
GUIDE_MATCHER::guide_matcher(const IListActiveGoals& list_active_goals, const IGetGoalExpr& get_goal_expr,
                             const ITryMatch& try_match, IBumpFrame& bump_frame,
                             IBindPatternVariables& bind_pattern_variables, IHoldsAll& holds_all,
                             IClearBindings& clear_bindings, IResetFrames& reset_frames)
    : list_active_goals_(list_active_goals)
    , get_goal_expr_(get_goal_expr)
    , try_match_(try_match)
    , bump_frame_(bump_frame)
    , bind_pattern_variables_(bind_pattern_variables)
    , holds_all_(holds_all)
    , clear_bindings_(clear_bindings)
    , reset_frames_(reset_frames) {}

GUIDE_MATCHER_TEMPLATE
bool GUIDE_MATCHER::matches(const guide& tried, const goal_lineage* gl) {
    matched_t matched(tried.var_count);
    if (!try_match_.try_match(tried.goal, get_goal_expr_.get(gl), matched))
        return false;
    goals_t taken{gl};
    const bool matched_and_held = match_companions(tried, matched, taken);
    clear_bindings_.clear_bindings();
    reset_frames_.reset();
    return matched_and_held;
}

// taken holds the goal and the goals of the companions matched so far, so the next companion is known from its size.
// Once every companion has its goal the guard decides, and if it does not hold, other goals are tried for the
// companions.
GUIDE_MATCHER_TEMPLATE
bool GUIDE_MATCHER::match_companions(const guide& tried, const matched_t& matched, goals_t& taken) {
    const size_t companion_index = taken.size() - 1;
    if (companion_index == tried.companions.size()) {
        if (tried.guard.empty())
            return true;
        const uint32_t frame_offset = bump_frame_.bump(tried.var_count);
        bind_pattern_variables_.bind_pattern_variables(frame_offset, matched);
        return holds_all_.holds_all(tried.guard, frame_offset);
    }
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
