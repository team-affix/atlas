#ifndef PNS_QUERY_OPENER_HPP
#define PNS_QUERY_OPENER_HPP

#include <cstdint>
#include <vector>
#include "value_objects/expr.hpp"
#include "value_objects/lineage.hpp"
#include "value_objects/rule.hpp"
#include "value_objects/pns_tabling_ids.hpp"

// Makes the query the first task of a search. The root goal carries every variable of the query, and the query's task
// is a rule whose head is that goal and whose body is the query's goals, so solving the task binds the query's
// variables. The task is the root goal table's first answer. Returns the task.
template<typename IMakeFunctor, typename IMakeVar, typename IGetGoalCount, typename IGetGoalExpr,
         typename IPushRootGoal, typename IPushRule, typename IInsertTask, typename IInsertAnswer>
struct pns_query_opener {
    pns_query_opener(IMakeFunctor& make_functor,
                     IMakeVar& make_var,
                     const IGetGoalCount& get_goal_count,
                     const IGetGoalExpr& get_goal_expr,
                     IPushRootGoal& push_root_goal,
                     IPushRule& push_rule,
                     IInsertTask& insert_task,
                     IInsertAnswer& insert_answer);
    rule_id open_query(uint32_t var_count);

private:
    IMakeFunctor& make_functor_;
    IMakeVar& make_var_;
    const IGetGoalCount& get_goal_count_;
    const IGetGoalExpr& get_goal_expr_;
    IPushRootGoal& push_root_goal_;
    IPushRule& push_rule_;
    IInsertTask& insert_task_;
    IInsertAnswer& insert_answer_;
};

#define PNS_QUERY_OPENER_TEMPLATE \
    template<typename IMakeFunctor, typename IMakeVar, typename IGetGoalCount, typename IGetGoalExpr, \
             typename IPushRootGoal, typename IPushRule, typename IInsertTask, typename IInsertAnswer>
#define PNS_QUERY_OPENER \
    pns_query_opener<IMakeFunctor, IMakeVar, IGetGoalCount, IGetGoalExpr, IPushRootGoal, IPushRule, IInsertTask, \
                     IInsertAnswer>

PNS_QUERY_OPENER_TEMPLATE
PNS_QUERY_OPENER::pns_query_opener(IMakeFunctor& make_functor,
                                   IMakeVar& make_var,
                                   const IGetGoalCount& get_goal_count,
                                   const IGetGoalExpr& get_goal_expr,
                                   IPushRootGoal& push_root_goal,
                                   IPushRule& push_rule,
                                   IInsertTask& insert_task,
                                   IInsertAnswer& insert_answer)
    : make_functor_(make_functor)
    , make_var_(make_var)
    , get_goal_count_(get_goal_count)
    , get_goal_expr_(get_goal_expr)
    , push_root_goal_(push_root_goal)
    , push_rule_(push_rule)
    , insert_task_(insert_task)
    , insert_answer_(insert_answer) {}

PNS_QUERY_OPENER_TEMPLATE
rule_id PNS_QUERY_OPENER::open_query(uint32_t var_count) {
    std::vector<const expr*> vars;
    for (uint32_t index = 0; index < var_count; ++index)
        vars.push_back(make_var_.make_var(index));
    const expr* root_goal = make_functor_.make_functor(k_task_functor_id, vars);
    std::vector<const expr*> goals;
    for (size_t index = 0; index < get_goal_count_.count(); ++index)
        goals.push_back(get_goal_expr_.get(index));
    push_root_goal_.push(root_goal);
    const rule_id query = push_rule_.push_rule(rule{root_goal, goals, var_count});
    insert_task_.insert_task(root_goal, query);
    insert_answer_.insert_answer(root_goal, query);
    return query;
}

#undef PNS_QUERY_OPENER
#undef PNS_QUERY_OPENER_TEMPLATE

#endif
