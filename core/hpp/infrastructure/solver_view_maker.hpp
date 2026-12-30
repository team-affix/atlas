#ifndef SOLVER_VIEW_MAKER_HPP
#define SOLVER_VIEW_MAKER_HPP

#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"
#include "value_objects/solver_view.hpp"

// Makes the view a guide asks its questions through. The view's type has to stay the same for every solver, so it
// points to the static functions here, which turn its maker pointer back into this type and forward the question. The
// view is only valid while its maker lives.
template<typename IListActiveGoals, typename IGetGoalExpr, typename IWhnf, typename IGetGoalCandidateRuleIds,
         typename IGetRule, typename IGetFunctorName>
struct solver_view_maker {
    solver_view_maker(const IListActiveGoals& list_active_goals,
                      const IGetGoalExpr& get_goal_expr,
                      IWhnf& whnf,
                      const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                      const IGetRule& get_rule,
                      const IGetFunctorName& get_functor_name);
    solver_view make() const;

private:
    static const std::set<const goal_lineage*>& list_active_goals(const void* maker);
    static framed_expr get_goal_expr(const void* maker, const goal_lineage* gl);
    static framed_expr whnf(const void* maker, framed_expr term);
    static std::vector<rule_id> list_candidates(const void* maker, const goal_lineage* gl);
    static const rule* get_rule(const void* maker, rule_id id);
    static const std::string& get_functor_name(const void* maker, uint32_t functor_id);

    const IListActiveGoals& list_active_goals_;
    const IGetGoalExpr& get_goal_expr_;
    IWhnf& whnf_;
    const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids_;
    const IGetRule& get_rule_;
    const IGetFunctorName& get_functor_name_;
};

#define SOLVER_VIEW_MAKER_TEMPLATE \
    template<typename IListActiveGoals, typename IGetGoalExpr, typename IWhnf, typename IGetGoalCandidateRuleIds, \
             typename IGetRule, typename IGetFunctorName>
#define SOLVER_VIEW_MAKER \
    solver_view_maker<IListActiveGoals, IGetGoalExpr, IWhnf, IGetGoalCandidateRuleIds, IGetRule, IGetFunctorName>

SOLVER_VIEW_MAKER_TEMPLATE
SOLVER_VIEW_MAKER::solver_view_maker(const IListActiveGoals& list_active_goals,
                                     const IGetGoalExpr& get_goal_expr,
                                     IWhnf& whnf,
                                     const IGetGoalCandidateRuleIds& get_goal_candidate_rule_ids,
                                     const IGetRule& get_rule,
                                     const IGetFunctorName& get_functor_name)
    : list_active_goals_(list_active_goals)
    , get_goal_expr_(get_goal_expr)
    , whnf_(whnf)
    , get_goal_candidate_rule_ids_(get_goal_candidate_rule_ids)
    , get_rule_(get_rule)
    , get_functor_name_(get_functor_name) {}

SOLVER_VIEW_MAKER_TEMPLATE
solver_view SOLVER_VIEW_MAKER::make() const {
    return solver_view{
        .maker = this,
        .list_active_goals = &list_active_goals,
        .get_goal_expr = &get_goal_expr,
        .whnf = &whnf,
        .list_candidates = &list_candidates,
        .get_rule = &get_rule,
        .get_functor_name = &get_functor_name};
}

SOLVER_VIEW_MAKER_TEMPLATE
const std::set<const goal_lineage*>& SOLVER_VIEW_MAKER::list_active_goals(const void* maker) {
    return static_cast<const solver_view_maker*>(maker)->list_active_goals_.list_active_goals();
}

SOLVER_VIEW_MAKER_TEMPLATE
framed_expr SOLVER_VIEW_MAKER::get_goal_expr(const void* maker, const goal_lineage* gl) {
    return static_cast<const solver_view_maker*>(maker)->get_goal_expr_.get(gl);
}

SOLVER_VIEW_MAKER_TEMPLATE
framed_expr SOLVER_VIEW_MAKER::whnf(const void* maker, framed_expr term) {
    return static_cast<const solver_view_maker*>(maker)->whnf_.whnf(term);
}

SOLVER_VIEW_MAKER_TEMPLATE
std::vector<rule_id> SOLVER_VIEW_MAKER::list_candidates(const void* maker, const goal_lineage* gl) {
    std::vector<rule_id> candidates;
    auto candidate_it = static_cast<const solver_view_maker*>(maker)->get_goal_candidate_rule_ids_.get(gl).iterate();
    while (!candidate_it.done()) {
        candidate_it.resume();
        if (!candidate_it.has_yield())
            continue;
        candidates.push_back(candidate_it.consume_yield());
    }
    return candidates;
}

SOLVER_VIEW_MAKER_TEMPLATE
const rule* SOLVER_VIEW_MAKER::get_rule(const void* maker, rule_id id) {
    return static_cast<const solver_view_maker*>(maker)->get_rule_.get_rule(id);
}

SOLVER_VIEW_MAKER_TEMPLATE
const std::string& SOLVER_VIEW_MAKER::get_functor_name(const void* maker, uint32_t functor_id) {
    return static_cast<const solver_view_maker*>(maker)->get_functor_name_.name(functor_id);
}

#undef SOLVER_VIEW_MAKER
#undef SOLVER_VIEW_MAKER_TEMPLATE

#endif
