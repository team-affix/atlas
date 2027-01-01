#ifndef PNS_TABLED_GOAL_DETECTOR_HPP
#define PNS_TABLED_GOAL_DETECTOR_HPP

#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"

// Detects whether a goal is resolved through a table: the root goal always is, and a goal of a tabled functor is
// unless it is a goal of a task. A task's own goals are resolved through the program's rules, which is what fills its
// table.
template<typename IGetGoalExpr, typename IIsTabledFunctor>
struct pns_tabled_goal_detector {
    pns_tabled_goal_detector(const IGetGoalExpr& get_goal_expr, const IIsTabledFunctor& is_tabled_functor);
    bool is_tabled(const goal_lineage* gl) const;

private:
    const IGetGoalExpr& get_goal_expr_;
    const IIsTabledFunctor& is_tabled_functor_;
};

#define PNS_TABLED_GOAL_DETECTOR_TEMPLATE template<typename IGetGoalExpr, typename IIsTabledFunctor>
#define PNS_TABLED_GOAL_DETECTOR pns_tabled_goal_detector<IGetGoalExpr, IIsTabledFunctor>

PNS_TABLED_GOAL_DETECTOR_TEMPLATE
PNS_TABLED_GOAL_DETECTOR::pns_tabled_goal_detector(const IGetGoalExpr& get_goal_expr,
                                                   const IIsTabledFunctor& is_tabled_functor)
    : get_goal_expr_(get_goal_expr)
    , is_tabled_functor_(is_tabled_functor) {}

PNS_TABLED_GOAL_DETECTOR_TEMPLATE
bool PNS_TABLED_GOAL_DETECTOR::is_tabled(const goal_lineage* gl) const {
    const resolution_lineage* creator = gl->parent;
    if (creator == nullptr)
        return true;
    const bool goal_of_task = creator->parent->parent == nullptr;
    if (goal_of_task)
        return false;
    const expr::functor* functor = std::get_if<expr::functor>(&get_goal_expr_.get(gl).skeleton->content);
    return functor != nullptr && is_tabled_functor_.is_tabled_functor(functor->id);
}

#undef PNS_TABLED_GOAL_DETECTOR
#undef PNS_TABLED_GOAL_DETECTOR_TEMPLATE

#endif
